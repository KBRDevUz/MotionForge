# Run the packaged Windows editor in a disposable copy. Observe real HWNDs,
# not just source strings. No user project, tokens, or private assets are used.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$source = Join-Path $repo 'install\MotionForge'
$copy = Join-Path $env:RUNNER_TEMP ('mf-startup-' + [Guid]::NewGuid().ToString('N'))
$out = Join-Path $repo 'startup-smoke'
New-Item -ItemType Directory -Path $out -Force | Out-Null
Copy-Item -LiteralPath $source -Destination $copy -Recurse
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class MotionForgeWindows {
  private delegate bool EnumProc(IntPtr hwnd, IntPtr lParam);
  [DllImport("user32.dll")] private static extern bool EnumWindows(EnumProc callback, IntPtr lParam);
  [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr hwnd);
  [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] private static extern int GetWindowText(IntPtr hwnd, StringBuilder text, int count);
  [DllImport("user32.dll")] private static extern bool GetWindowRect(IntPtr hwnd, out Rect rect);
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
  public sealed class Snapshot {
    public long Handle { get; set; }
    public string Caption { get; set; }
    public int Width { get; set; }
    public int Height { get; set; }
  }
  public static Snapshot[] VisibleWindows(uint processId) {
    var result = new List<Snapshot>();
    EnumWindows(delegate(IntPtr hwnd, IntPtr lParam) {
      uint pid; GetWindowThreadProcessId(hwnd, out pid);
      if (pid != processId || !IsWindowVisible(hwnd)) return true;
      Rect r; if (!GetWindowRect(hwnd, out r) || r.Right<=r.Left || r.Bottom<=r.Top) return true;
      var text = new StringBuilder(512); GetWindowText(hwnd,text,text.Capacity);
      result.Add(new Snapshot { Handle=hwnd.ToInt64(), Caption=text.ToString(), Width=r.Right-r.Left, Height=r.Bottom-r.Top });
      return true;
    },IntPtr.Zero);
    return result.ToArray();
  }
}
'@
$process = $null
$observations = [Collections.Generic.List[object]]::new()
$seen = [Collections.Generic.HashSet[long]]::new()
$started = [DateTime]::UtcNow
$readyAt = $null
$stdout = Join-Path $out 'startup.stdout.txt'
$stderr = Join-Path $out 'startup.stderr.txt'
try {
    $process = Start-Process -FilePath (Join-Path $copy 'MotionForge.exe') -WorkingDirectory $copy -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
    while (([DateTime]::UtcNow - $started).TotalSeconds -lt 300) {
        if ($process.HasExited) { throw "Editor exited before startup verification: $($process.ExitCode)" }
        $windows = @([MotionForgeWindows]::VisibleWindows([uint32]$process.Id))
        foreach ($window in $windows) { [void]$seen.Add($window.Handle) }
        $observations.Add(@{ elapsedMs=[int]([DateTime]::UtcNow-$started).TotalMilliseconds; windows=$windows })
        if ($windows.Count -gt 1 -or $seen.Count -gt 1) { throw 'More than one visible top-level window observed during startup' }
        $log = Join-Path $copy 'Data\log.txt'
        if (!$readyAt -and (Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -SimpleMatch 'MotionForge startup UI ready' -Quiet)) {
            $readyAt = [DateTime]::UtcNow
        }
        if ($readyAt -and ([DateTime]::UtcNow - $readyAt).TotalSeconds -ge 5) {
            if ($windows.Count -ne 1 -or $seen.Count -ne 1) { throw 'Ready editor does not have exactly one visible window' }
            Write-Host "Startup verified: a single stable HWND, $($windows[0].Width)x$($windows[0].Height)"
            break
        }
        Start-Sleep -Milliseconds 100
    }
    if (!$readyAt -or ([DateTime]::UtcNow - $readyAt).TotalSeconds -lt 5) { throw 'Startup ready marker was not observed in time' }
    if (!$process.CloseMainWindow()) { throw 'Editor did not accept the normal close request' }
    if (!$process.WaitForExit(30000)) { throw 'Editor did not exit after a normal close request' }
    if ($process.ExitCode -ne 0) { throw "Editor shutdown returned $($process.ExitCode)" }
} finally {
    $observations | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $out 'windows.json') -Encoding utf8
    $log = Join-Path $copy 'Data\log.txt'
    if (Test-Path -LiteralPath $log) { Copy-Item -LiteralPath $log -Destination (Join-Path $out 'editor.log.txt') -Force }
    if ($process -and !$process.HasExited) { Stop-Process -Id $process.Id -Force -ErrorAction SilentlyContinue }
    Remove-Item -LiteralPath $copy -Recurse -Force -ErrorAction SilentlyContinue
}
