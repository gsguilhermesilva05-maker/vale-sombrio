$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$reportPath = Join-Path $projectRoot 'Saved\Logs\ShippingLaunch.json'
$report = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
$deadline = (Get-Date).AddSeconds(45)
do {
    $game = Get-Process -Name 'VilaSombria-Win64-Shipping' -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $report.runtime } | Select-Object -First 1
    if ($game -and $game.MainWindowHandle -ne 0) { break }
    Start-Sleep -Seconds 1
} while ((Get-Date) -lt $deadline)
if (-not $game -or $game.HasExited -or $game.MainWindowHandle -eq 0) { throw 'Janela do jogo ainda nao esta pronta.' }
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class VilaWindow {
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out Rect r);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
}
'@
$rect = New-Object VilaWindow+Rect
[VilaWindow]::GetWindowRect($game.MainWindowHandle,[ref]$rect) | Out-Null
$bitmap = New-Object Drawing.Bitmap(($rect.Right-$rect.Left),($rect.Bottom-$rect.Top))
$graphics = [Drawing.Graphics]::FromImage($bitmap)
$dc = $graphics.GetHdc()
try { $captured = [VilaWindow]::PrintWindow($game.MainWindowHandle,$dc,2) }
finally { $graphics.ReleaseHdc($dc) }
# Aguarda conteudo renderizado; uma janela preta de inicializacao nao valida o mapa.
$sceneReady = $false
for ($attempt = 0; $attempt -lt 12; $attempt++) {
    $litSamples = 0
    for ($sampleY = 80; $sampleY -lt $bitmap.Height-40; $sampleY += 32) {
        for ($sampleX = 40; $sampleX -lt $bitmap.Width-40; $sampleX += 32) {
            $pixel = $bitmap.GetPixel($sampleX,$sampleY)
            if (($pixel.R + $pixel.G + $pixel.B) -gt 65) { $litSamples++ }
        }
    }
    if ($litSamples -gt 20) { $sceneReady = $true; break }
    if ($game.HasExited) { break }
    [VilaWindow]::ShowWindow($game.MainWindowHandle,9) | Out-Null
    [VilaWindow]::SetForegroundWindow($game.MainWindowHandle) | Out-Null
    Start-Sleep -Milliseconds 1000
    $graphics.CopyFromScreen($rect.Left,$rect.Top,0,0,$bitmap.Size)
}
$screenshot = Join-Path $projectRoot 'Saved\Logs\ShippingSmoke.png'
$bitmap.Save($screenshot,[Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose(); $bitmap.Dispose()
if (-not $sceneReady) { throw 'A janela abriu, mas o conteudo do mapa ainda nao foi confirmado na captura.' }
$report | Add-Member -NotePropertyName rendered_scene -NotePropertyValue $sceneReady -Force
$report | Add-Member -NotePropertyName process_id -NotePropertyValue $game.Id -Force
$report | Add-Member -NotePropertyName window_title -NotePropertyValue $game.MainWindowTitle -Force
$report | Add-Member -NotePropertyName screenshot -NotePropertyValue $screenshot -Force
$report | ConvertTo-Json | Set-Content -LiteralPath $reportPath -Encoding UTF8
$report | ConvertTo-Json
