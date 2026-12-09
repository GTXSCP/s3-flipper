<#
  publish.ps1 —— 把工程推到 GitHub，让 Actions 云端编译出 bin
  ------------------------------------------------------------------
  用法：
      .\tools\publish.ps1 -Repo https://github.com/你/s3-flipper.git
      .\tools\publish.ps1 -Repo https://github.com/你/s3-flipper.git -Message "1.2.0"
      .\tools\publish.ps1 -DryRun          # 只看看会执行什么

  之前先在你的 GitHub 网页上手动建一个空仓库（不要勾选 README / .gitignore），
  否则 push 会因为远端已有提交而冲突。
#>
[CmdletBinding()]
param(
  [string]$Repo = "",
  [string]$Message = "",
  [string]$Branch = "main",
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root = (Split-Path $PSScriptRoot -Parent)
Set-Location $root

function Write-Step($m) { Write-Host "[publish] $m" -ForegroundColor Cyan }
function Run([string[]]$cmd) {
  $line = ($cmd -join ' ')
  if ($DryRun) { Write-Host "  + $line" -ForegroundColor DarkGray; return }
  & $cmd[0] $cmd[1..($cmd.Count - 1)]
  if ($LASTEXITCODE -ne 0) { throw "命令失败: $line" }
}

$git = Get-Command git -ErrorAction SilentlyContinue
if (-not $git) { throw "没找到 git，先装 Git for Windows: https://git-scm.com/download/win" }

if (-not $Message) {
  $ver = (Select-String -Path 'src\config.h' -Pattern 'FW_VERSION\s+"([^"]+)"').Matches[0].Groups[1].Value
  if (-not $ver) { $ver = 'dev' }
  $Message = "S3-Flipper $ver"
}

Write-Step "项目目录: $root"

# 1. 初始化仓库
if (-not (Test-Path -LiteralPath '.git')) {
  Write-Step "git init -b $Branch"
  Run @('git', 'init', '-b', $Branch)
} else {
  Write-Step "已是 git 仓库"
}

# 2. 身份（只在没配过时提示，不改你的全局配置）
$name = (git config user.name) 2>$null
$mail = (git config user.email) 2>$null
if (-not $name -or -not $mail) {
  Write-Host ""
  Write-Host "先配一次提交身份（全局，只做一次）:" -ForegroundColor Yellow
  Write-Host '  git config --global user.name  "你的名字"'
  Write-Host '  git config --global user.email "你的邮箱"'
  Write-Host ""
  throw "缺少 git 用户身份"
}

# 3. 提交
Write-Step "git add -A"
Run @('git', 'add', '-A')
$staged = (git status --porcelain) 2>$null
if ($staged) {
  Write-Step "git commit -m `"$Message`""
  Run @('git', 'commit', '-m', $Message)
} else {
  Write-Step "没有改动需要提交"
}

# 4. 远端
$hasOrigin = $false
try { $null = git remote get-url origin 2>$null; $hasOrigin = $true } catch { $hasOrigin = $false }
if ($Repo) {
  if ($hasOrigin) { Run @('git', 'remote', 'set-url', 'origin', $Repo) }
  else { Run @('git', 'remote', 'add', 'origin', $Repo) }
  $hasOrigin = $true
}

if (-not $hasOrigin) {
  Write-Host ""
  Write-Host "还没有远端。在 GitHub 建好空仓库后执行：" -ForegroundColor Yellow
  Write-Host '  git remote add origin https://github.com/你/s3-flipper.git'
  Write-Host "  git push -u origin $Branch"
  Write-Host ""
  Write-Host "或者重新跑：" -ForegroundColor Yellow
  Write-Host '  .\tools\publish.ps1 -Repo https://github.com/你/s3-flipper.git'
  return
}

# 5. 推
Write-Step "git push -u origin $Branch"
Run @('git', 'push', '-u', 'origin', $Branch)

$url = (git remote get-url origin) -replace '\.git$', '' -replace 'git@github\.com:', 'https://github.com/'
Write-Host ""
Write-Host "推到: $url" -ForegroundColor Green
Write-Host "Actions: $url/actions" -ForegroundColor Green
Write-Host ""
Write-Host "等构建变绿后，进那次运行 → 页面底部 Artifacts → S3-Flipper-firmware.zip" -ForegroundColor Green
Write-Host "解压后烧录: esptool.py --chip esp32s3 -p COM5 -b 921600 write_flash -z 0x0 S3-Flipper-*-full.bin" -ForegroundColor Green
