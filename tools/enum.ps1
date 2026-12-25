Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class WinEnum {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lp);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  public delegate bool EnumProc(IntPtr h, IntPtr lp);
  public static string Dump(uint target) {
    var sb2 = new StringBuilder();
    EnumWindows(delegate(IntPtr h, IntPtr lp) {
      uint pid; GetWindowThreadProcessId(h, out pid);
      if (pid == target) {
        var sb = new StringBuilder(256); GetWindowText(h, sb, 256);
        RECT r; GetWindowRect(h, out r);
        sb2.AppendLine("hwnd="+h+" vis="+IsWindowVisible(h)+" rect="+r.Left+","+r.Top+","+r.Right+","+r.Bottom+" title="+sb.ToString());
      }
      return true;
    }, IntPtr.Zero);
    return sb2.ToString();
  }
}
"@
$p = Get-Process sort_visual -ErrorAction Stop | Select-Object -First 1
[WinEnum]::Dump([uint32]$p.Id)
