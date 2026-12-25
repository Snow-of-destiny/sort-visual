param([string]$Text = "", [string]$ProcName = "sort_visual")
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class WText {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr SendMessage(IntPtr h, uint msg, IntPtr w, string l);
}
"@
[void][WText]::SetProcessDPIAware()
$p = Get-Process $ProcName -ErrorAction Stop | Select-Object -First 1
$h = $p.MainWindowHandle
$edit = [WText]::GetDlgItem($h, 150)
if ($edit -eq [IntPtr]::Zero) { throw "edit not found" }
[void][WText]::SendMessage($edit, 0x000C, [IntPtr]::Zero, $Text)
Write-Output "text set: $Text"
