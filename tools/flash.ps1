<#
  flash.ps1 —— 一条命令把镜像写进 ESP32-S3
  ------------------------------------------------------------------
  自动找 PlatformIO 自带的 esptool；找不到就退到 python -m esptool。

  用法：
      .\tools\flash.ps1                              # 烧 release\S3-Flipper-app.bin
      .\tools\flash.ps1 -Port COM5
      .\tools\flash.ps1 -Bin release\S3-Flipper-full.bin -Erase
      .\tools\flash.ps1 -DryRun                      # 只打印命令，不动硬件

  说明：
      * 合并镜像（app/full）都从 0x0 开始烧，esptool 自己按镜像里的偏移解析；
        单烧固件才用 -Address 0x10000。
      * 波特率烧不动就换 -Baud 460800 或 115200。
#>
[CmdletBinding()]
param(
  [string]$Bin  = "",
  [string]$Port = "",
  [int]$Baud    = 921600,
  [int64]$Address = 0x0,
  [switch]$Erase,
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent

function Write-Step($m) { Write-Host "[flash] $m" -ForegroundColor Cyan }

function Find-Pio {
  $c = Get-Command pio -ErrorAction SilentlyContinue
  if ($c) { return $c.Source }
  $p = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
  if (Test-Path -LiteralPath $p) { return $p }
  return $null
}

function Find-Python {
  $c = Get-Command python -ErrorAction SilentlyContinue
  if ($c) { return $c.Source }
  $p = "C:\Users\$env:USERNAME\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
  if (Test-Path -LiteralPath $p) { return $p }
  return $null
}

# ---------------------------------------------------------------- 选镜像
if (-not $Bin) {
  $cands = @(
    (Join-Path $root 'release\S3-Flipper-full.bin'),
    (Join-Path $root 'release\S3-Flipper-app.bin'),
    (Join-Path $root '.pio\build\esp32-s3-devkitc-1\firmware.bin')
  )
  foreach ($c in $cands) { if (Test-Path -LiteralPath $c) { $Bin = $c; break } }
  if (-not $Bin) { throw "找不到镜像，先跑 .\tools\build.ps1" }
}

if (-not (Test-Path -LiteralPath $Bin)) { throw "镜像不存在: $Bin" }
$Bin = (Resolve-Path -LiteralPath $Bin).Path
$size = (Get-Item -LiteralPath $Bin).Length
Write-Step ("镜像: {0}  ({1:N0} B)" -f $Bin, $size)

# ---------------------------------------------------------------- 拼命令
$pio = Find-Pio
$runner = @()
if ($pio) {
  $runner = @($pio, 'pkg', 'exec', '-p', 'tool-esptoolpy', '--', 'esptool.py')
} else {
  $py = Find-Python
  if ($py) {
    $runner = @($py, '-m', 'esptool')
  } elseif ($DryRun) {
    $runner = @('esptool.py')          # 预览模式：没有工具链也把命令打出来
  } else {
    throw "既没有 pio 也没有 python，装一个 PlatformIO 再来"
  }
}

$common = @('--chip', 'esp32s3')
if ($Port) { $common += @('-p', $Port) }
$common += @('-b', "$Baud")

if ($Erase) {
  $eraseCmd = $runner + $common + @('erase_flash')
  Write-Step ('擦除: ' + ($eraseCmd -join ' '))
  if (-not $DryRun) { & $eraseCmd[0] $eraseCmd[1..($eraseCmd.Count - 1)] ; if ($LASTEXITCODE -ne 0) { throw "erase_flash 失败" } }
}

$writeCmd = $runner + $common + @('write_flash', '-z', ('0x{0:X}' -f $Address), $Bin)
Write-Step ('写入: ' + ($writeCmd -join ' '))

if ($DryRun) {
  Write-Host ""
  Write-Host "（-DryRun 模式，未连接硬件）" -ForegroundColor Yellow
  return
}

& $writeCmd[0] $writeCmd[1..($writeCmd.Count - 1)]
if ($LASTEXITCODE -ne 0) { throw "write_flash 失败（换 -Baud 115200 再试，或检查 COM 口/驱动）" }

Write-Host ""
Write-Host "烧录完成。按 RESET 键，手机连 S3-Flipper / flipper1234，打开 http://192.168.4.1" -ForegroundColor Green
