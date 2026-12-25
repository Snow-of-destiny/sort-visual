param([string]$OutFile = "shot.png", [string]$ProcName = "sort_visual")
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class Win32Cap {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lp);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int cx, int cy, uint flags);
    public delegate bool EnumProc(IntPtr h, IntPtr lp);
    public static IntPtr FindByPid(uint target) {
        IntPtr found = IntPtr.Zero;
        EnumWindows(delegate(IntPtr h, IntPtr lp) {
            uint pid; GetWindowThreadProcessId(h, out pid);
            if (pid == target && IsWindowVisible(h)) {
                var sb = new StringBuilder(256); GetWindowText(h, sb, 256);
                if (sb.Length > 0) { found = h; return false; }
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }
}
"@
[void][Win32Cap]::SetProcessDPIAware()
$p = Get-Process $ProcName -ErrorAction Stop | Select-Object -First 1
$h = [Win32Cap]::FindByPid([uint32]$p.Id)
if ($h -eq [IntPtr]::Zero) { throw "window not found" }
[void][Win32Cap]::ShowWindow($h, 9)
[void][Win32Cap]::SetWindowPos($h, [IntPtr]::Zero, 60, 60, 0, 0, 0x0001 -bor 0x0004)
[void][Win32Cap]::SetForegroundWindow($h)
Start-Sleep -Milliseconds 400

$wr = New-Object Win32Cap+RECT
$cr = New-Object Win32Cap+RECT
[void][Win32Cap]::GetWindowRect($h, [ref]$wr)
[void][Win32Cap]::GetClientRect($h, [ref]$cr)
$pt = New-Object Win32Cap+POINT
$pt.X = 0; $pt.Y = 0
[void][Win32Cap]::ClientToScreen($h, [ref]$pt)
$offsetX = $pt.X - $wr.Left
$offsetY = $pt.Y - $wr.Top
$winW = $wr.Right - $wr.Left
$winH = $wr.Bottom - $wr.Top
$cw = $cr.Right - $cr.Left
$ch = $cr.Bottom - $cr.Top

$full = New-Object System.Drawing.Bitmap($winW, $winH)
$g = [System.Drawing.Graphics]::FromImage($full)
$hdc = $g.GetHdc()
[void][Win32Cap]::PrintWindow($h, $hdc, 2)
$g.ReleaseHdc($hdc)
$g.Dispose()

$rect = New-Object System.Drawing.Rectangle($offsetX, $offsetY, $cw, $ch)
$client = $full.Clone($rect, $full.PixelFormat)
$full.Dispose()
$client.Save((Join-Path (Get-Location) $OutFile), [System.Drawing.Imaging.ImageFormat]::Png)
$client.Dispose()
Write-Output "$OutFile client=${cw}x${ch}"
