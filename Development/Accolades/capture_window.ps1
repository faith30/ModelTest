param([Parameter(Mandatory=$true)][int]$ProcessId,[string]$Output='Saved/Accolades/window.png')
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class AccoladeWindowCapture {
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hwnd,out Rect rect);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hwnd,IntPtr hdc,uint flags);
}
'@
$handle=(Get-Process -Id $ProcessId).MainWindowHandle
if ($handle -eq 0) { throw 'Target application has no window' }
$rect=New-Object AccoladeWindowCapture+Rect
[AccoladeWindowCapture]::GetWindowRect($handle,[ref]$rect) | Out-Null
$bitmap=New-Object System.Drawing.Bitmap(($rect.Right-$rect.Left),($rect.Bottom-$rect.Top))
$graphics=[System.Drawing.Graphics]::FromImage($bitmap)
$hdc=$graphics.GetHdc()
try { [AccoladeWindowCapture]::PrintWindow($handle,$hdc,2) | Out-Null } finally { $graphics.ReleaseHdc($hdc) }
$bitmap.Save((Join-Path (Get-Location) $Output),[System.Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose(); $bitmap.Dispose()
