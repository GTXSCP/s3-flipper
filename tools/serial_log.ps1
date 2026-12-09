<#
  serial_log.ps1 —— 复位开发板并抓串口启动日志
  ------------------------------------------------------------------
  用途：板子热点起来了但网页打不开、或怀疑启动时崩了，用它看真相。

  用法：
      .\tools\serial_log.ps1                 # 默认 COM6, 115200, 抓 10 秒
      .\tools\serial_log.ps1 -Port COM6 -Seconds 15
      .\tools\serial_log.ps1 -NoReset        # 不复位，只挂着听

  前提：Chrome 的 esptool 页面、Flash Download Tool、Arduino 串口监视器
        都必须先断开/关掉，否则会报"访问被拒绝"。
#>
[CmdletBinding()]
param(
  [string]$Port = "",
  [int]$Baud = 115200,
  [int]$Seconds = 10,
  [switch]$NoReset
)

$ErrorActionPreference = 'Continue'

function Say($m) { Write-Host "[serial] $m" -ForegroundColor Cyan }

# 自动选口：用户没指定就挑第一个 COM
if (-not $Port) {
  $ports = [System.IO.Ports.SerialPort]::GetPortNames()
  if (-not $ports -or $ports.Count -eq 0) {
    Write-Host "没有检测到任何串口。检查 USB 线（要能传数据的那种）和驱动。" -ForegroundColor Red
    return
  }
  $Port = $ports[0]
  Say ("自动选口: {0}（可用: {1}）" -f $Port, ($ports -join ', '))
}

$sp = $null
try {
  $sp = New-Object System.IO.Ports.SerialPort($Port, $Baud, 'None', 8, 'One')
  $sp.ReadTimeout = 300
  $sp.DtrEnable = $false
  $sp.RtsEnable = $false
  $sp.Open()
} catch {
  Write-Host "打不开 $Port : $($_.Exception.Message)" -ForegroundColor Red
  Write-Host "常见原因：串口被 Chrome 的 esptool 页面 / Flash Download Tool / 串口助手占用。" -ForegroundColor Yellow
  if ($sp) { $sp.Dispose() }
  return
}

try {
  if (-not $NoReset) {
    Say "复位板子 (RTS)..."
    $sp.DtrEnable = $false
    $sp.RtsEnable = $true
    Start-Sleep -Milliseconds 150
    $sp.RtsEnable = $false
    Start-Sleep -Milliseconds 100
  }

  Say ("开始抓 {0} 秒，波特率 {1} ..." -f $Seconds, $Baud)
  $sb = New-Object System.Text.StringBuilder
  $end = (Get-Date).AddSeconds($Seconds)
  while ((Get-Date) -lt $end) {
    try {
      $line = $sp.ReadLine()
      [void]$sb.AppendLine($line.TrimEnd())
    } catch { }
  }

  $text = $sb.ToString()
  Write-Host ""
  Write-Host "==================== 串口输出 ====================" -ForegroundColor Green
  if ([string]::IsNullOrWhiteSpace($text)) {
    Write-Host "（一个字都没收到）" -ForegroundColor Yellow
    Write-Host "可能出现的情况：" -ForegroundColor Yellow
    Write-Host "  1) 固件没跑起来 / 已经在 panic 重启循环，换 -Baud 74880 再试"
    Write-Host "  2) 板子用的是原生 USB，日志走 USB CDC，把 USB 拔插一次再跑"
    Write-Host "  3) 串口线只供电不传数据"
  } else {
    Write-Host $text
  }
  Write-Host "==================================================" -ForegroundColor Green

  $logDir = Split-Path $PSScriptRoot -Parent
  $file = Join-Path $logDir ("serial-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".log")
  $text | Set-Content -LiteralPath $file -Encoding UTF8
  Say "已保存: $file"
} finally {
  if ($sp -and $sp.IsOpen) { $sp.Close() }
  if ($sp) { $sp.Dispose() }
}
