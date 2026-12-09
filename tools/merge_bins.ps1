<#
  merge_bins.ps1 —— 把 PlatformIO 产出的几个 bin 拼成"一个文件直接烧"的镜像
  ------------------------------------------------------------------
  纯 PowerShell 实现（间隙用 0xFF 填充），不依赖 esptool / python。
  ESP32-S3 的内存布局：
      0x000000  bootloader.bin
      0x008000  partitions.bin
      0x00E000  boot_app0.bin
      0x010000  firmware.bin
      (spiffs)  littlefs.bin        <- 偏移从 partitions.csv 里读

  用法：
      .\tools\merge_bins.ps1 -BuildDir .pio\build\esp32-s3-devkitc-1
      .\tools\merge_bins.ps1 -BuildDir ... -NoFs      # 不带文件系统镜像
#>
[CmdletBinding()]
param(
  [Parameter(Mandatory = $true)][string]$BuildDir,
  [string]$Partitions = "",
  [string]$OutDir     = "release",
  [string]$Name       = "S3-Flipper",
  [switch]$NoFs
)

$ErrorActionPreference = 'Stop'

function Write-Step($m) { Write-Host "[merge] $m" -ForegroundColor Cyan }
function Write-Warn2($m) { Write-Host "[merge] $m" -ForegroundColor Yellow }

function To-Offset([string]$s) {
  $t = $s.Trim()
  if ($t -match '^0[xX]') { return [Convert]::ToInt64($t.Substring(2), 16) }
  return [int64]$t
}

function Read-PartCsv([string]$path) {
  $rows = New-Object System.Collections.ArrayList
  if (-not (Test-Path -LiteralPath $path)) { return $rows }
  foreach ($line in Get-Content -LiteralPath $path) {
    $l = $line.Trim()
    if (-not $l -or $l.StartsWith('#')) { continue }
    $f = $l.Split(',')
    if ($f.Count -lt 4) { continue }
    $null = $rows.Add([pscustomobject]@{
      Name   = $f[0].Trim()
      Type   = $f[1].Trim()
      Sub    = $f[2].Trim()
      Offset = $f[3].Trim()
    })
  }
  return $rows
}

function Find-PartCsv([string]$buildDir, [string]$explicit) {
  if ($explicit -and (Test-Path -LiteralPath $explicit)) { return (Resolve-Path -LiteralPath $explicit).Path }
  $candidates = @(
    (Join-Path $buildDir 'partitions.csv'),
    (Join-Path $buildDir '..\..\partitions.csv'),
    (Join-Path $PSScriptRoot '..\partitions.csv')
  )
  foreach ($c in $candidates) {
    if (Test-Path -LiteralPath $c) { return (Resolve-Path -LiteralPath $c).Path }
  }
  # 退回框架自带的 default_8MB.csv
  $fwRoot = Join-Path $env:USERPROFILE '.platformio\packages'
  if (Test-Path $fwRoot) {
    $hit = Get-ChildItem -Path $fwRoot -Recurse -Filter 'default_8MB.csv' -ErrorAction SilentlyContinue |
           Select-Object -First 1
    if ($hit) { return $hit.FullName }
  }
  return $null
}

function Merge-Image([string]$outPath, $items) {
  $fs = [System.IO.File]::Open($outPath, 'Create', 'Write')
  try {
    [int64]$cur = 0
    foreach ($it in ($items | Sort-Object Off)) {
      if ($it.Off -lt $cur) { throw "区间重叠: $($it.File) (offset 0x$('{0:X}' -f $it.Off))" }
      $padBuf = New-Object byte[] 4096
      for ($i = 0; $i -lt 4096; $i++) { $padBuf[$i] = 0xFF }
      while ($cur -lt $it.Off) {
        $n = [int][Math]::Min(4096, $it.Off - $cur)
        $fs.Write($padBuf, 0, $n)
        $cur += $n
      }
      $bytes = [System.IO.File]::ReadAllBytes($it.File)
      $fs.Write($bytes, 0, $bytes.Length)
      $cur += $bytes.Length
    }
  } finally { $fs.Close() }
}

# ---------------------------------------------------------------- main
if (-not (Test-Path -LiteralPath $BuildDir)) { throw "构建目录不存在: $BuildDir" }
$bd = (Resolve-Path -LiteralPath $BuildDir).Path
if (-not (Test-Path -LiteralPath $OutDir)) { $null = New-Item -ItemType Directory -Path $OutDir -Force }
$OutDir = (Resolve-Path -LiteralPath $OutDir).Path

$items = New-Object System.Collections.ArrayList
function Add-Part([string]$file, [int64]$off, [string]$label, [string]$absPath = "") {
  if ($absPath) { $p = $absPath } else { $p = Join-Path $bd $file }
  if (-not (Test-Path -LiteralPath $p)) { Write-Warn2 "缺少 $file（$label），跳过"; return $false }
  $len = (Get-Item -LiteralPath $p).Length
  Write-Step ("{0,-16} 0x{1:X6}  {2,9:N0} B" -f $file, $off, $len)
  $null = $items.Add([pscustomobject]@{ File = $p; Off = $off })
  return $true
}

# PlatformIO 不一定把 boot_app0.bin 拷进 build 目录，去框架包里找
$app0Path = ""
$cand = Join-Path $bd 'boot_app0.bin'
if (Test-Path -LiteralPath $cand) {
  $app0Path = $cand
} else {
  $pkgRoot = Join-Path $env:USERPROFILE '.platformio\packages'
  if (Test-Path $pkgRoot) {
    $hit = Get-ChildItem -Path $pkgRoot -Recurse -Filter 'boot_app0.bin' -ErrorAction SilentlyContinue |
           Select-Object -First 1
    if ($hit) { $app0Path = $hit.FullName }
  }
}

Write-Step "构建目录: $bd"
$okBoot  = Add-Part 'bootloader.bin' 0x0      '二级引导'
$okPart  = Add-Part 'partitions.bin' 0x8000   '分区表'
$okApp0  = Add-Part 'boot_app0.bin'  0xE000   'OTA 选择器' $app0Path
$okFw    = Add-Part 'firmware.bin'   0x10000  '应用固件'

if (-not $okFw) { throw "没有 firmware.bin，先跑 pio run" }

# 文件系统镜像
if (-not $NoFs) {
  $fsBin = Join-Path $bd 'littlefs.bin'
  if (Test-Path -LiteralPath $fsBin) {
    $csv = Find-PartCsv $bd $Partitions
    $off = $null
    if ($csv) {
      foreach ($r in (Read-PartCsv $csv)) {
        if ($r.Type -eq 'data' -and $r.Sub -eq 'spiffs') { $off = To-Offset $r.Offset; break }
      }
    }
    if ($off -ne $null) {
      $null = Add-Part 'littlefs.bin' $off '文件系统'
    } else {
      Write-Warn2 "找不到 spiffs 分区偏移（partitions.csv 缺失），文件系统镜像跳过"
    }
  } else {
    Write-Warn2 "没有 littlefs.bin（门户页走内嵌默认页，不影响使用）"
  }
}

$appOnly = New-Object System.Collections.ArrayList
foreach ($it in $items) { if (-not $it.File.EndsWith('littlefs.bin')) { $null = $appOnly.Add($it) } }

$appPath  = Join-Path $OutDir "$Name-app.bin"
$fullPath = Join-Path $OutDir "$Name-full.bin"

Merge-Image $appPath $appOnly
Write-Step ("生成 {0}  {1:N0} B" -f (Split-Path $appPath -Leaf), (Get-Item $appPath).Length)

if (-not $NoFs -and $items.Count -gt $appOnly.Count) {
  Merge-Image $fullPath $items
  Write-Step ("生成 {0}  {1:N0} B" -f (Split-Path $fullPath -Leaf), (Get-Item $fullPath).Length)
}

# 校验和
$sums = @()
foreach ($f in @($appPath, $fullPath)) {
  if (Test-Path -LiteralPath $f) {
    $h = (Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash
    $sums += ("{0}  {1}" -f $h.ToLower(), (Split-Path $f -Leaf))
  }
}
$sumFile = Join-Path $OutDir 'SHA256SUMS.txt'
$sums | Set-Content -LiteralPath $sumFile -Encoding ascii
Write-Step "校验和: $sumFile"

Write-Host ""
Write-Host "烧录（二选一）:" -ForegroundColor Green
Write-Host ('  esptool --chip esp32s3 -p COM3 -b 921600 write_flash -z 0x0 "' + $appPath + '"')
Write-Host ('  .\tools\flash.ps1 -Bin "' + $appPath + '"')
