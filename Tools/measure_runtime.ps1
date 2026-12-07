param([string]$Distribution,[string]$Label,[switch]$Controls)
$ErrorActionPreference='Stop'
$runtime=Join-Path $Distribution 'VilaSombria\Binaries\Win64\VilaSombria-Win64-Shipping.exe'
$started=Get-Date
$game=Start-Process -FilePath $runtime -WorkingDirectory $Distribution -WindowStyle Hidden -ArgumentList '-windowed','-ResX=1280','-ResY=720','-nosplash' -PassThru
$samples=@(); $tcp=@(); $udp=@()
if($Controls) {
 Add-Type -AssemblyName System.Drawing
 Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class ValeSmokeInput {
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
 [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out Rect r);
 [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref Point p);
 [StructLayout(LayoutKind.Sequential)] public struct Rect {public int L,T,R,B;}
 [StructLayout(LayoutKind.Sequential)] public struct Point {public int X,Y;}
}
'@
}
try {
 for($i=0;$i -lt 12;$i++) {
  Start-Sleep -Seconds 1
  $game.Refresh()
  if($game.HasExited){throw 'Jogo encerrou durante a medicao'}
  if($game.MainWindowHandle -ne 0 -and -not $game.Responding){throw 'Janela sem resposta; teste interrompido'}
  if($Controls -and $game.MainWindowHandle -ne 0) {
   $hwnd=$game.MainWindowHandle
   if($i -eq 3){[ValeSmokeInput]::SetForegroundWindow($hwnd) | Out-Null}
   if($i -eq 4){[ValeSmokeInput]::PostMessage($hwnd,0x100,[IntPtr]0x44,[IntPtr]0) | Out-Null}
   if($i -eq 5){[ValeSmokeInput]::PostMessage($hwnd,0x101,[IntPtr]0x44,[IntPtr]0) | Out-Null; [ValeSmokeInput]::PostMessage($hwnd,0x201,[IntPtr]1,[IntPtr]0) | Out-Null}
   if($i -eq 6){[ValeSmokeInput]::PostMessage($hwnd,0x202,[IntPtr]0,[IntPtr]0) | Out-Null; [ValeSmokeInput]::PostMessage($hwnd,0x204,[IntPtr]2,[IntPtr]0) | Out-Null}
   if($i -eq 7){[ValeSmokeInput]::PostMessage($hwnd,0x205,[IntPtr]0,[IntPtr]0) | Out-Null; [ValeSmokeInput]::PostMessage($hwnd,0x100,[IntPtr]0x78,[IntPtr]0) | Out-Null; [ValeSmokeInput]::PostMessage($hwnd,0x101,[IntPtr]0x78,[IntPtr]0) | Out-Null}
   if($i -eq 8 -and [ValeSmokeInput]::GetForegroundWindow() -eq $hwnd){
    $rect=New-Object ValeSmokeInput+Rect; $point=New-Object ValeSmokeInput+Point
    [ValeSmokeInput]::GetClientRect($hwnd,[ref]$rect) | Out-Null
    [ValeSmokeInput]::ClientToScreen($hwnd,[ref]$point) | Out-Null
    $bmp=New-Object Drawing.Bitmap($rect.R,$rect.B); $graphics=[Drawing.Graphics]::FromImage($bmp)
    try {$graphics.CopyFromScreen($point.X,$point.Y,0,0,$bmp.Size); $bmp.Save((Join-Path $PSScriptRoot '..\Saved\Logs\OptimizationSmoke.png'))} finally {$graphics.Dispose();$bmp.Dispose()}
   }
   if($i -eq 9){[ValeSmokeInput]::PostMessage($hwnd,0x100,[IntPtr]0x78,[IntPtr]0) | Out-Null; [ValeSmokeInput]::PostMessage($hwnd,0x101,[IntPtr]0x78,[IntPtr]0) | Out-Null}
  }
  $gpu=& nvidia-smi --query-gpu=utilization.gpu,memory.used,power.draw --format=csv,noheader,nounits
  $samples+=@{seconds=((Get-Date)-$started).TotalSeconds;cpu_seconds=$game.TotalProcessorTime.TotalSeconds;working_mb=[math]::Round($game.WorkingSet64/1MB,1);gpu_global=$gpu}
 }
 $tcp=@(Get-NetTCPConnection -OwningProcess $game.Id -ErrorAction SilentlyContinue | Select-Object State,LocalAddress,LocalPort,RemoteAddress,RemotePort)
 $udp=@(Get-NetUDPEndpoint -OwningProcess $game.Id -ErrorAction SilentlyContinue | Select-Object LocalAddress,LocalPort)
} finally {
 @{label=$Label;samples=$samples;tcp=$tcp;udp=$udp;pid=$game.Id;note='GPU e VRAM globais; nao isolam outros aplicativos. FPS nao disponivel na Shipping anterior.'} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $PSScriptRoot "..\Saved\Logs\Performance_$Label.json") -Encoding UTF8
 if(-not $game.HasExited){$game.CloseMainWindow() | Out-Null; if(-not $game.WaitForExit(3000)){$game.Kill()}}
}
