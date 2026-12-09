<#
  flash.ps1 —— 一条命令把镜像写进 ESP32-S3
  ------------------------------------------------------------------
  自动找 esptool：PlatformIO 自带 -> 系统 Python -> DSH 自带 Python；
  都没有 esptool 就 pip 装一次。

  用法：
      .\tools\flash.ps1                       # 自动挑 release 里最新的 *-full.bin，自动找 COM 口
      .\tools\flash.ps1 -Port COM7
      .\tools\flash.ps1 -Bin .\release\S3-Flipper-1.2.1-full.bin -Erase
      .\tools\flash.ps1 -DryRun               # 只打印命令，不动硬件
      .\tools\flash.ps1 -Address 0x10000      # 单烧固件（app.bin 用 0x0）
#>
[CmdletBinding()]
param(
  [string]$Bin   = "",
  [string]$Port  = "",
  [int]$Baud     = 921600,
  [int64]$Address = 0x0,
  [switch]$Erase,
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent

function Write-Step($m) { Write-Host "[flash] $m" -ForegroundColor Cyan }
function Write-Warn2($m) { Write-Host "[flash] $m" -ForegroundColor Yellow }

function Find-Pio {
  $c = Get-Command pio -ErrorAction SilentlyContinue
  if ($c) { return $c.Source }
  $p = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
  if (Test-Path -LiteralPath $p) { return $p }
  return $null
}

function Find-Python {
  foreach ($n in @('python', 'python3', 'py')) {
    $c = Get-Command $n -ErrorAction SilentlyContinue
    if ($c) { return $c.Source }
  }
  $p = "C:\Users\$env:USERNAME\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
  if (Test-Path -LiteralPath $p) { return $p }
  return $null
}

# 用 Start-Process 探测，避免 native stderr 被 $ErrorActionPreference='Stop' 变成终止错误
function Test-PyEsptool([string]$py) {
  try {
    $p = Start-Process -FilePath $py -ArgumentList @('-c', 'import esptool') -PassThru -Wait -WindowStyle Hidden
    return ($p.ExitCode -eq 0)
  } catch { return $false }
}

function Invoke-Native([string[]]$cmd) {
  $prev = $ErrorActionPreference
  $ErrorActionPreference = 'Continue'
  & $cmd[0] $cmd[1..($cmd.Count - 1)]
  $code = $LASTEXITCODE
  $ErrorActionPreference = $prev
  return $code
}

function Resolve-Flasher([string]$py, [bool]$dry) {
  if ($py) {
    if (-not (Test-PyEsptool $py)) {
      if ($dry) {
        Write-Warn2 "esptool 未安装（预览模式不安装）"
        return @($py, '-m', 'esptool')
      }
      Write-Step "没装 esptool，正在装（一次性）..."
      $code = Invoke-Native @($py, '-m', 'pip', 'install', '--upgrade', '--disable-pip-version-check', 'esptool')
      if ($code -ne 0) { throw "pip install esptool 失败（退出码 $code）：检查网络或代理" }
      if (-not (Test-PyEsptool $py)) { throw "esptool 装完仍导不进来，换个 Python 3 再试" }
    }
    return @($py, '-m', 'esptool')
  }
  if ($dry) { return @('esptool.py') }
  throw "既没有 pio 也没有 python：装 Python 3（安装时勾 Add to PATH）或 pip install platformio"
}

# ---------------------------------------------------------------- 选镜像
if (-not $Bin) {
  $rel = Join-Path $root 'release'
  $cands = @()
  if (Test-Path -LiteralPath $rel) {
    $cands += (Get-ChildItem -LiteralPath $rel -Recurse -File -Filter '*-full.bin' -ErrorAction SilentlyContinue |
               Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName)
    $cands += (Get-ChildItem -LiteralPath $rel -Recurse -File -Filter '*-app.bin' -ErrorAction SilentlyContinue |
               Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName)
  }
  $cands += (Join-Path $root '.pio\build\esp32-s3-devkitc-1\firmware.bin')
  foreach ($c in $cands) { if ($c -and (Test-Path -LiteralPath $c)) { $Bin = $c; break } }
  if (-not $Bin) { throw "找不到镜像：先跑 .\tools\build.ps1 或 .\tools\gh_bootstrap.ps1" }
}

if (-not (Test-Path -LiteralPath $Bin)) { throw "镜像不存在: $Bin" }
$Bin = (Resolve-Path -LiteralPath $Bin).Path
Write-Step ("镜像: {0}  ({1:N0} B)" -f $Bin, (Get-Item -LiteralPath $Bin).Length)

# ---------------------------------------------------------------- 工具链
$pio = Find-Pio
if ($pio) {
  $runner = @($pio, 'pkg', 'exec', '-p', 'tool-esptoolpy', '--', 'esptool.py')
} else {
  $py = Find-Python
  $runner = Resolve-Flasher -py $py -dry $DryRun.IsPresent
}

$common = @('--chip', 'esp32s3')
if ($Port) { $common += @('-p', $Port) }
$common += @('-b', "$Baud")

# ---------------------------------------------------------------- 擦除
if ($Erase) {
  $eraseCmd = $runner + $common + @('erase_flash')
  Write-Step ('擦除: ' + ($eraseCmd -join ' '))
  if (-not $DryRun) {
    $code = Invoke-Native $eraseCmd
    if ($code -ne 0) { throw "erase_flash 失败（退出码 $code）" }
  }
}

# ---------------------------------------------------------------- 写入
$writeCmd = $runner + $common + @('write_flash', '-z', ('0x{0:X}' -f $Address), $Bin)
Write-Step ('写入: ' + ($writeCmd -join ' '))

if ($DryRun) {
  Write-Host ""
  Write-Host "（-DryRun 预览，未连接硬件）" -ForegroundColor Yellow
  return
}

$code = Invoke-Native $writeCmd
if ($code -ne 0) {
  throw "write_flash 失败（退出码 $code）：确认设备管理器里出现了 COM 口，或改 -Baud 115200 再试"
}

Write-Host ""
Write-Host "烧录完成。按 RESET 键 -> 手机连 S3-Flipper / flipper1234 -> 打开 http://192.168.4.1" -ForegroundColor Green
