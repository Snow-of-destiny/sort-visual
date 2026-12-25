param([int]$X, [int]$Y, [string]$ProcName = "sort_visual")
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WPost {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern IntPtr SendMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lp);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, System.Text.StringBuilder s, int n);
  public delegate bool EnumProc(IntPtr h, IntPtr lp);
  public static IntPtr Find(uint target) {
    IntPtr found = IntPtr.Zero;
    EnumWindows(delegate(IntPtr h, IntPtr lp) {
      uint pid; GetWindowThreadProcessId(h, out pid);
      if (pid == target && IsWindowVisible(h)) { found = h; return false; }
      return true;
    }, IntPtr.Zero);
    return found;
  }
}
"@
[void][WPost]::SetProcessDPIAware()
$p = Get-Process $ProcName -ErrorAction Stop | Select-Object -First 1
$h = [WPost]::Find([uint32]$p.Id)
if ($h -eq [IntPtr]::Zero) { throw "window not found" }
$lp = [IntPtr](($Y -shl 16) -bor $X)
[void][WPost]::SendMessage($h, 0x0200, [IntPtr]0, $lp)
[void][WPost]::SendMessage($h, 0x0201, [IntPtr]1, $lp)
[void][WPost]::SendMessage($h, 0x0202, [IntPtr]0, $lp)
Start-Sleep -Milliseconds 300
$sb = New-Object System.Text.StringBuilder 256
[void][WPost]::GetClassName($h, $sb, 256)
Write-Output ("sent client=({0},{1}) class={2} hwnd={3}" -f $X, $Y, $sb.ToString(), $h)
