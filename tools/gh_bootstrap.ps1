<#
  gh_bootstrap.ps1 —— 不装 git、不开网页，一条命令把仓库建好并拿到 bin
  ------------------------------------------------------------------
  做的事（全部走 GitHub REST API）：
      1. 校验 token，拿到用户名
      2. 建仓库（已存在就跳过）
      3. 把整个工程一次性提交（Git Data API：blob → tree → commit → ref，只产生 1 个提交 / 1 次构建）
      4. 轮询 Actions，直到 build-firmware 结束
      5. 下载 Artifacts，解压到 release\，打印烧录命令

  Token 要求（Settings → Developer settings → Personal access tokens → Tokens (classic)）：
      勾 repo + workflow（workflow 是必须的，否则推 .github/workflows 会被拒）

  用法：
      .\tools\gh_bootstrap.ps1 -Token ghp_xxxxxxxx
      .\tools\gh_bootstrap.ps1 -Token ghp_xxxx -Repo s3-flipper -Private
      .\tools\gh_bootstrap.ps1 -Token ghp_xxxx -NoWait        # 不等构建
      $env:GITHUB_TOKEN="ghp_xxx"; .\tools\gh_bootstrap.ps1
#>
[CmdletBinding()]
param(
  [string]$Token = $env:GITHUB_TOKEN,
  [string]$Repo  = "s3-flipper",
  [string]$Owner = "",
  [string]$Desc  = "ESP32-S3 Wi-Fi / BLE 工具箱",
  [switch]$Private,
  [switch]$NoWait,
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Root = (Split-Path $PSScriptRoot -Parent)
function Say($m) { Write-Host "[gh] $m" -ForegroundColor Cyan }
function Warn($m) { Write-Host "[gh] $m" -ForegroundColor Yellow }

if (-not $Token) { throw "缺 token：-Token ghp_xxx  或  `$env:GITHUB_TOKEN" }

$Api = "https://api.github.com"
$Hdr = @{
  Authorization          = "Bearer $Token"
  Accept                 = "application/vnd.github+json"
  "X-GitHub-Api-Version" = "2022-11-28"
  "User-Agent"           = "s3-flipper-bootstrap"
}

function Invoke-Gh {
  param(
    [string]$Method = 'GET',
    [string]$Path,
    $Body = $null,
    [string]$Accept = ""
  )
  $h = @{} + $Hdr
  if ($Accept) { $h['Accept'] = $Accept }
  $req = @{
    Method      = $Method
    Uri         = "$Api$Path"
    Headers     = $h
    TimeoutSec  = 60
    ErrorAction = 'Stop'
  }
  if ($null -ne $Body) {
    $json = $Body | ConvertTo-Json -Depth 8 -Compress
    $req['Body']        = [System.Text.Encoding]::UTF8.GetBytes($json)
    $req['ContentType'] = 'application/json; charset=utf-8'
  }
  if ($DryRun -and $Method -ne 'GET') { Warn "DRY: $Method $Path"; return $null }
  try {
    return Invoke-RestMethod @req
  } catch {
    $resp = $_.Exception.Response
    $code = 0
    if ($resp -and $resp.StatusCode) { $code = [int]$resp.StatusCode }
    throw "GitHub API $Method $Path 失败 ($code): $($_.Exception.Message)"
  }
}

# ---------------------------------------------------------------- 1. 身份
$login = "<login>"
if ($DryRun) {
  Warn "DRY 模式：不联网、不校验 token，只做本地部分"
} else {
  Say "校验 token ..."
  $me = Invoke-Gh -Path "/user"
  $login = $me.login
  Say "登录身份: $login"
}
if (-not $Owner) { $Owner = $login }
if ($Owner -ne $login) { Say "目标归属: $Owner（组织/他人账号，需要有建仓权限）" }

# ---------------------------------------------------------------- 2. 仓库
$repoFull = "$Owner/$Repo"
$exists = $true
if (-not $DryRun) {
  try {
    $null = Invoke-Gh -Path "/repos/$repoFull"
    Warn "仓库已存在: $repoFull（继续往里提交）"
  } catch {
    $exists = $false
  }
}

if (-not $exists -and -not $DryRun) {
  Say "创建仓库 $repoFull (private=$($Private.IsPresent)) ..."
  $createPath = "/user/repos"
  if ($Owner -ne $login) { $createPath = "/orgs/$Owner/repos" }
  $null = Invoke-Gh -Method POST -Path $createPath -Body @{
    name        = $Repo
    description = $Desc
    private     = $Private.IsPresent
    auto_init   = $false
    has_issues  = $true
    has_wiki    = $false
  }
  # 给 API 一点时间让仓库就绪
  Start-Sleep -Seconds 2
}

# ---------------------------------------------------------------- 3. 一次性提交
Say "收集文件 ..."
$skipDirs = @('.git', '.pio', 'release', 'node_modules', '.vscode', 'testbuild', 'testout', 'tmpchk')
$files = @()
foreach ($f in Get-ChildItem -LiteralPath $Root -Recurse -File -Force) {
  $rel = $f.FullName.Substring($Root.Length + 1) -replace '\\', '/'
  $parts = $rel.Split('/')
  if ($parts | Where-Object { $skipDirs -contains $_ }) { continue }
  if ($f.Length -gt 4MB) { continue }
  $files += [pscustomobject]@{ Rel = $rel; Full = $f.FullName; Size = $f.Length }
}
Say ("待提交 {0} 个文件, {1:N0} KB" -f $files.Count, (($files | Measure-Object Size -Sum).Sum / 1KB))
if ($files.Count -eq 0) { throw "没收集到文件，检查脚本是不是放在 tools\ 下" }

if ($DryRun) {
  Warn "DRY 模式：只列清单，不发请求"
  $files | ForEach-Object { Write-Host "   $($_.Rel)  ($($_.Size) B)" }
  return
}

# 版本号（提交信息和产物名都要用）
$ver = "dev"
$cfg = Join-Path $Root 'src\config.h'
if (Test-Path -LiteralPath $cfg) {
  $m = Select-String -LiteralPath $cfg -Pattern 'FW_VERSION\s+"([^"]+)"'
  if ($m) { $ver = $m.Matches[0].Groups[1].Value }
}

# ---- 判断是否空仓库：/branches 返回空数组 = 0 个提交 ----
# 注意：空仓库的 default_branch 也可能已经有值，不能拿它判断；
#       GitHub 对零提交仓库的所有 /git/* 接口都会回 409。
$branches = @()
try {
  $b = Invoke-Gh -Path "/repos/$repoFull/branches"
  if ($null -ne $b) { $branches = @($b) }
} catch { }
$isEmpty = ($branches.Count -eq 0)
$branch = "main"
$parent = $null

if ($isEmpty) {
  Say "空仓库：先播种一个初始提交（Git Data API 在空仓上会 409）..."
  $seedB64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes("# seed`n"))
  try {
    $null = Invoke-Gh -Method PUT -Path "/repos/$repoFull/contents/.gitignore" -Body @{
      message = "init"
      content = $seedB64
    }
  } catch {
    Warn "播种失败: $($_.Exception.Message)"
  }
  Start-Sleep -Seconds 3
  $branches = @()
  try {
    $b = Invoke-Gh -Path "/repos/$repoFull/branches"
    if ($null -ne $b) { $branches = @($b) }
  } catch { }
}

if ($branches.Count -gt 0) {
  $branch = $branches[0].name
  try {
    $ref = Invoke-Gh -Path "/repos/$repoFull/git/ref/heads/$branch"
    if ($ref) { $parent = $ref.object.sha }
  } catch {
    Warn "读分支指针失败: $($_.Exception.Message)"
  }
  if ($isEmpty) {
    if ($parent) { Say "播种完成: $branch @ $($parent.Substring(0,7))" }
    else { Warn "播种后仍读不到指针，直接走逐文件上传" }
  } else {
    Warn "仓库已有提交，将在 $branch 上追加一次提交"
  }
}

# ---- 批量提交（Git Data API）：21 个文件 -> 1 个 commit -> 1 次构建 ----
$done = $false
try {
  $tree = @()
  $i = 0
  foreach ($f in $files) {
    $i++
    Write-Progress -Activity "上传 blob" -Status $f.Rel -PercentComplete (($i / $files.Count) * 100)
    $b64 = [Convert]::ToBase64String([System.IO.File]::ReadAllBytes($f.Full))
    $blob = Invoke-Gh -Method POST -Path "/repos/$repoFull/git/blobs" -Body @{
      content  = $b64
      encoding = "base64"
    }
    if ($blob) { $tree += @{ path = $f.Rel; mode = "100644"; type = "blob"; sha = $blob.sha } }
  }
  Write-Progress -Activity "上传 blob" -Completed

  Say "创建 tree ..."
  $tr = Invoke-Gh -Method POST -Path "/repos/$repoFull/git/trees" -Body @{ tree = @($tree) }

  Say "创建 commit ..."
  $commitBody = @{ message = "S3-Flipper $ver"; tree = $tr.sha }
  if ($parent) { $commitBody['parents'] = @($parent) } else { $commitBody['parents'] = @() }
  $cm = Invoke-Gh -Method POST -Path "/repos/$repoFull/git/commits" -Body $commitBody

  if ($parent) {
    Say "更新分支 $branch -> $($cm.sha.Substring(0,7)) ..."
    $null = Invoke-Gh -Method PATCH -Path "/repos/$repoFull/git/refs/heads/$branch" -Body @{
      sha   = $cm.sha
      force = $true
    }
  } else {
    Say "创建分支 $branch -> $($cm.sha.Substring(0,7)) ..."
    $null = Invoke-Gh -Method POST -Path "/repos/$repoFull/git/refs" -Body @{
      ref = "refs/heads/$branch"
      sha = $cm.sha
    }
  }
  $done = $true
} catch {
  Warn "批量提交失败: $($_.Exception.Message)"
}

# ---- 兜底：逐文件走 Contents API，build.yml 放最后一个（只触发一次构建）----
if (-not $done) {
  Warn "改用逐文件上传模式 ..."
  $ordered = @($files | Where-Object { $_.Rel -ne '.github/workflows/build.yml' }) +
             @($files | Where-Object { $_.Rel -eq '.github/workflows/build.yml' })
  $n = 0
  $okCount = 0
  foreach ($f in $ordered) {
    $n++
    Write-Progress -Activity "上传文件" -Status $f.Rel -PercentComplete (($n / $ordered.Count) * 100)
    $b64 = [Convert]::ToBase64String([System.IO.File]::ReadAllBytes($f.Full))
    try {
      $body = @{ message = "add $($f.Rel)"; content = $b64 }
      if ($parent) { $body['branch'] = $branch }   # 空仓首次上传不能带 branch
      $null = Invoke-Gh -Method PUT -Path "/repos/$repoFull/contents/$($f.Rel)" -Body $body
      $okCount++
    } catch {
      Warn "跳过 $($f.Rel): $($_.Exception.Message)"
    }
  }
  Write-Progress -Activity "上传文件" -Completed
  if ($okCount -eq 0) {
    throw "一个文件都没传上去。多半是 token 对 $repoFull 没有 git 写权限（组织仓库要额外授权），改走浏览器上传"
  }
  Say "逐文件上传完成: $okCount / $($ordered.Count)"
}

if ($DryRun) { Warn "DRY 模式，到此为止"; return }

Say "仓库地址: https://github.com/$repoFull"
Say "Actions  : https://github.com/$repoFull/actions"

if ($NoWait) { return }

# ---------------------------------------------------------------- 4. 等构建
Say "等待 build-firmware 跑起来（最多 6 分钟）..."
$run = $null
$deadline = (Get-Date).AddMinutes(6)
while ((Get-Date) -lt $deadline) {
  Start-Sleep -Seconds 6
  $runs = Invoke-Gh -Path "/repos/$repoFull/actions/runs?per_page=5"
  if ($runs.workflow_runs.Count -gt 0) {
    $run = $runs.workflow_runs | Where-Object { $_.name -eq 'build-firmware' } | Select-Object -First 1
    if (-not $run) { $run = $runs.workflow_runs[0] }
    if ($run) { break }
  }
}
if (-not $run) { Warn "没等到运行记录，去 Actions 页面看看"; return }
Say "运行 #$($run.run_number) 已排队: $($run.html_url)"

Say "等编译（最多 25 分钟，首次要下工具链）..."
$deadline = (Get-Date).AddMinutes(25)
while ((Get-Date) -lt $deadline) {
  Start-Sleep -Seconds 10
  $run = Invoke-Gh -Path "/repos/$repoFull/actions/runs/$($run.id)"
  Write-Host "`r   状态: $($run.status) / $($run.conclusion)            " -NoNewline
  if ($run.status -eq 'completed') { Write-Host ""; break }
}
if ($run.status -ne 'completed') { Warn "超时，去 Actions 页面看"; return }
if ($run.conclusion -ne 'success') {
  Warn "构建结论: $($run.conclusion) —— 打开 $($run.html_url) 看日志"
  return
}
Say "构建成功，取产物 ..."

# ---------------------------------------------------------------- 5. 下载产物
$arts = Invoke-Gh -Path "/repos/$repoFull/actions/runs/$($run.id)/artifacts"
$art = $arts.artifacts | Where-Object { $_.name -like 'S3-Flipper*' } | Select-Object -First 1
if (-not $art) { Warn "这次运行没上传产物"; return }

$outDir = Join-Path $Root 'release'
if (-not (Test-Path -LiteralPath $outDir)) { $null = New-Item -ItemType Directory -Path $outDir }
$zip = Join-Path $outDir 'firmware.zip'

Say "下载 $($art.name) ($([math]::Round($art.size_in_bytes/1MB,2)) MB) ..."
Invoke-WebRequest -Uri $art.archive_download_url -Headers $Hdr -OutFile $zip -MaximumRedirection 10
Expand-Archive -LiteralPath $zip -DestinationPath $outDir -Force
Remove-Item -LiteralPath $zip -Force

# 有的 artifact 会多套一层 release\，拍平
$nested = Join-Path $outDir 'release'
if (Test-Path -LiteralPath $nested) {
  Get-ChildItem -LiteralPath $nested -File | ForEach-Object {
    Move-Item -LiteralPath $_.FullName -Destination (Join-Path $outDir $_.Name) -Force
  }
  Remove-Item -LiteralPath $nested -Recurse -Force
}

Write-Host ""
Say "产物:"
Get-ChildItem -LiteralPath $outDir -Recurse -Filter '*.bin' | ForEach-Object {
  Write-Host ("   {0,-34} {1,10:N0} B" -f $_.Name, $_.Length)
}
$full = Get-ChildItem -LiteralPath $outDir -Recurse -Filter '*-full.bin' | Select-Object -First 1
if (-not $full) { $full = Get-ChildItem -LiteralPath $outDir -Recurse -Filter '*.bin' | Select-Object -First 1 }

Write-Host ""
Write-Host "烧录:" -ForegroundColor Green
Write-Host ('  esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash -z 0x0 "' + $full.FullName + '"')
Write-Host '  或直接：.\tools\flash.ps1'
