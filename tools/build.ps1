<#
  build.ps1 —— 一条命令出可烧录镜像
  ------------------------------------------------------------------
  做的事：
      1. 没装 PlatformIO 就装（pip install platformio）
      2. pio run          编译固件
      3. pio run -t buildfs  打包 LittleFS（有 data 目录才做）
      4. 调 merge_bins.ps1 拼出 release\S3-Flipper-full.bin / -app.bin
      5. 报告大小 + SHA256，并给出烧录命令

  用法：
      .\tools\build.ps1
      .\tools\build.ps1 -Upload            # 编完直接烧
      .\tools\build.ps1 -Port COM5 -Upload
      .\tools\build.ps1 -NoFs              # 不带文件系统镜像
#>
[CmdletBinding()]
param(
  [string]$ProjectDir = "",
  [string]$Env        = "esp32-s3-devkitc-1",
  [string]$Port       = "",
  [switch]$Upload,
  [switch]$NoFs
)

$ErrorActionPreference = 'Stop'
if (-not $ProjectDir) { $ProjectDir = (Split-Path $PSScriptRoot -Parent) }
$ProjectDir = (Resolve-Path -LiteralPath $ProjectDir).Path

function Write-Step($m) { Write-Host "[build] $m" -ForegroundColor Cyan }
function Write-Warn2($m) { Write-Host "[build] $m" -ForegroundColor Yellow }

# ---------------------------------------------------------------- 1. PlatformIO
function Find-Pio {
  $c = Get-Command pio -ErrorAction SilentlyContinue
  if ($c) { return $c.Source }
  $p = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
  if (Test-Path -LiteralPath $p) { return $p }
  return $null
}

$pio = Find-Pio
if (-not $pio) {
  Write-Step "没找到 PlatformIO，开始安装 ..."
  $py = (Get-Command python -ErrorAction SilentlyContinue)
  if (-not $py) { throw "先装 Python 3.8+ 再跑本脚本（或者直接 pip install platformio）" }
  & $py.Source -m pip install --upgrade platformio
  if ($LASTEXITCODE -ne 0) { throw "pip install platformio 失败（检查网络/代理）" }
  $pio = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
  if (-not (Test-Path -LiteralPath $pio)) { $pio = (Get-Command pio).Source }
}
Write-Step "PlatformIO: $pio"

# ---------------------------------------------------------------- 2. 编译
Write-Step "编译固件（首次会下载 esp32 平台和工具链，几百 MB，耐心等）..."
& $pio run -d $ProjectDir -e $Env
if ($LASTEXITCODE -ne 0) { throw "编译失败，看上面第一条 error" }

# ---------------------------------------------------------------- 3. 文件系统
if (-not $NoFs) {
  $dataDir = Join-Path $ProjectDir 'data'
  if (Test-Path -LiteralPath $dataDir) {
    Write-Step "打包 LittleFS ..."
    & $pio run -d $ProjectDir -e $Env -t buildfs
    if ($LASTEXITCODE -ne 0) { Write-Warn2 "buildfs 失败，跳过文件系统镜像" }
  } else {
    Write-Warn2 "没有 data 目录，跳过文件系统"
  }
}

# ---------------------------------------------------------------- 4. 合并
$buildDir = Join-Path $ProjectDir ".pio\build\$Env"
if (-not (Test-Path -LiteralPath $buildDir)) { throw "构建目录不存在: $buildDir" }

$releaseDir = Join-Path $ProjectDir 'release'
$mergeArgs = @('-BuildDir', $buildDir, '-OutDir', $releaseDir, '-Name', 'S3-Flipper')
if ($NoFs) { $mergeArgs += '-NoFs' }
& (Join-Path $PSScriptRoot 'merge_bins.ps1') @mergeArgs

# ---------------------------------------------------------------- 5. 汇总
Write-Host ""
Write-Step "产物:"
Get-ChildItem -LiteralPath $releaseDir -Filter '*.bin' | ForEach-Object {
  Write-Host ("   {0,-26} {1,10:N0} B" -f $_.Name, $_.Length)
}
$sums = Join-Path $releaseDir 'SHA256SUMS.txt'
if (Test-Path -LiteralPath $sums) {
  Write-Host ""
  Get-Content -LiteralPath $sums | ForEach-Object { Write-Host "   $_" -ForegroundColor DarkGray }
}

if ($Upload) {
  Write-Host ""
  $flashArgs = @('-Bin', (Join-Path $releaseDir 'S3-Flipper-full.bin'))
  if ($Port) { $flashArgs += @('-Port', $Port) }
  & (Join-Path $PSScriptRoot 'flash.ps1') @flashArgs
} else {
  Write-Host ""
  Write-Host "下一步烧录:" -ForegroundColor Green
  Write-Host "  .\tools\flash.ps1 -Port COM3"
}
