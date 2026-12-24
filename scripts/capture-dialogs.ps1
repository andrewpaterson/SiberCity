# Saves a picture of each window Aseprite has open, to read plugin errors that Lua can't see:
# powershell -ExecutionPolicy Bypass -File capture-dialogs.ps1 <folder>. The Windows version of
# capture-dialogs.sh. The main window is included, because some boxes are drawn inside it.
param([Parameter(Mandatory = $true)][string]$Out)
Add-Type -ReferencedAssemblies System.Drawing @'
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Text;
public static class AseWindows {
	public delegate bool Each(IntPtr h, IntPtr p);
	[StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
	[DllImport("user32.dll")] static extern bool EnumWindows(Each f, IntPtr p);
	[DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
	[DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
	[DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
	[DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
	[DllImport("user32.dll")] static extern bool SetProcessDPIAware();
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
	public static List<string> Save(uint[] pids, string folder) {
		SetProcessDPIAware();
		List<string> lines = new List<string>();
		EnumWindows(delegate(IntPtr h, IntPtr p) {
			uint pid; GetWindowThreadProcessId(h, out pid);
			if (Array.IndexOf(pids, pid) < 0 || !IsWindowVisible(h)) return true;
			RECT r; GetWindowRect(h, out r);
			int w = r.R - r.L, t = r.B - r.T;
			StringBuilder s = new StringBuilder(256); GetWindowText(h, s, 256);
			if (w < 8 || t < 8) return true;
			string path = System.IO.Path.Combine(folder, "dialog-" + h.ToInt64().ToString("x") + ".png");
			using (Bitmap b = new Bitmap(w, t)) {
				using (Graphics g = Graphics.FromImage(b)) {
					IntPtr dc = g.GetHdc(); PrintWindow(h, dc, 2); g.ReleaseHdc(dc);
				}
				b.Save(path, System.Drawing.Imaging.ImageFormat.Png);
			}
			lines.Add(path + "  " + w + "x" + t + "  " + s);
			return true;
		}, IntPtr.Zero);
		return lines;
	}
}
'@
$folder = (New-Item -ItemType Directory -Force -Path $Out).FullName
$pids = @(Get-Process -Name aseprite -ErrorAction SilentlyContinue | ForEach-Object { [uint32]$_.Id })
if ($pids.Count -eq 0) { "Aseprite isn't running"; exit 1 }
[AseWindows]::Save($pids, $folder)
