# Opt-in 72-hour repeated native rendering soak. Not a single-process leak
# certification or physical-GPU qualification; retains per-process metrics.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Executable,
    [Parameter(Mandatory)][ValidatePattern('^[0-9a-fA-F]{64}$')][string]$ExpectedSha256,
    [Parameter(Mandatory)][string]$Fixture,
    [string]$WorkingDirectory = "",
    [ValidateRange(0,120)][int]$EndFrame = 30,
    [ValidateRange(1,64)][int]$MemoryLimitGiB = 8,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$exe = (Resolve-Path -LiteralPath $Executable).Path
$source = (Resolve-Path -LiteralPath $Fixture).Path
$work = if ($WorkingDirectory) { (Resolve-Path -LiteralPath $WorkingDirectory).Path } else { Split-Path -Parent $exe }
if (!$WorkingDirectory -and (Test-Path -LiteralPath (Join-Path (Split-Path -Parent $work) "Data"))) { $work = Split-Path -Parent $work }
if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $ExpectedSha256) { throw 'Executable hash mismatch' }
if ($env:OS -ne 'Windows_NT' -or ![Environment]::Is64BitOperatingSystem) { throw 'Windows x64 is required' }
if (Test-Path -LiteralPath $OutputDirectory) { throw 'Use a fresh output directory' }
$out = (New-Item -ItemType Directory -Path $OutputDirectory).FullName
$scratch = Join-Path ([IO.Path]::GetTempPath()) ("MotionForgeSoak-" + [guid]::NewGuid().ToString('N'))
$case = Join-Path $scratch 'project'
$null = New-Item -ItemType Directory -Path $scratch
$reportPath = Join-Path $out 'soak.json'
$csv = Join-Path $out 'process-metrics.csv'
$runCsv = Join-Path $out 'iterations.csv'
$start = [DateTime]::UtcNow
$timer = [Diagnostics.Stopwatch]::StartNew()
$duration = [TimeSpan]::FromHours(72)
$iterations = 0
$failure = ''
$proc = $null
Add-Type -AssemblyName System.Drawing
function Write-Report {
    param([string]$Status)
    [ordered]@{
        status = $Status; scope = '72-hour repeated native rendering; not a continuous single-process soak or GPU certification'
        commit = $env:GITHUB_SHA; exeSha256 = $ExpectedSha256; startUtc = $start.ToString('o')
        elapsedHours = $timer.Elapsed.TotalHours; requiredHours = 72; completedIterations = $iterations
        framesPerRenderer = $EndFrame + 1; memoryLimitGiB = $MemoryLimitGiB; failure = $failure
    } | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $reportPath -Encoding UTF8
}
function Assert-Render {
    param([string]$File)
    $bmp = [Drawing.Bitmap]::FromFile($File)
    try {
        if ($bmp.Width -lt 2 -or $bmp.Height -lt 2) { throw "Invalid PNG dimensions: $File" }
        $lit = $false
        $dx = [Math]::Max(1,[Math]::Floor($bmp.Width/24))
        $dy = [Math]::Max(1,[Math]::Floor($bmp.Height/24))
        for ($y=0; $y -lt $bmp.Height -and !$lit; $y+=$dy) {
            for ($x=0; $x -lt $bmp.Width -and !$lit; $x+=$dx) {
                $p = $bmp.GetPixel($x,$y)
                if ($p.A -gt 8 -and [Math]::Max($p.R,[Math]::Max($p.G,$p.B)) -gt 12) { $lit=$true }
            }
        }
        if (!$lit) { throw "Black/transparent representative render: $File" }
    } finally { $bmp.Dispose() }
}
try {
    # Use a temporary project copy; never modify the user's original fixture.
    Copy-Item -LiteralPath (Split-Path -Parent $source) -Destination $case -Recurse
    $project = Join-Path $case ([IO.Path]::GetFileName($source))
    if (!(Test-Path -LiteralPath $project)) { throw 'Could not copy the project fixture' }
    $runs = Join-Path $case 'runs'
    Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,VideoProcessor |
        ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $out 'video-controllers.json') -Encoding UTF8
    Write-Report 'running'
    while ($timer.Elapsed -lt $duration) {
        $api = if (($iterations % 2) -eq 0) {'DirectX'} else {'OpenGL'}
        if (Test-Path -LiteralPath $runs) { Remove-Item -LiteralPath $runs -Recurse -Force }
        $stdout = Join-Path $scratch 'stdout.txt'
        $stderr = Join-Path $scratch 'stderr.txt'
        $renderArgs = @('--test', ('"' + $project + '"'), '--start','0','--end',"$EndFrame",'--no_skip_blocks','--agent','Soak','--set','samples=4')
        if ($api -eq 'OpenGL') { $renderArgs += @('--gfx','OpenGL') }
        $cycle = [Diagnostics.Stopwatch]::StartNew()
        $peak = 0L
        $proc = Start-Process -FilePath $exe -WorkingDirectory $work -ArgumentList $renderArgs -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
        while (!$proc.WaitForExit(10000)) {
            $proc.Refresh()
            $private = $proc.PrivateMemorySize64
            $peak = [Math]::Max($peak,$private)
            [pscustomobject]@{ utc=[DateTime]::UtcNow.ToString('o'); iteration=$iterations+1; api=$api; elapsedSeconds=[Math]::Round($cycle.Elapsed.TotalSeconds,2); privateBytes=$private; workingSetBytes=$proc.WorkingSet64; handles=$proc.HandleCount; cpuSeconds=$proc.TotalProcessorTime.TotalSeconds } |
                Export-Csv -LiteralPath $csv -NoTypeInformation -Append
            if ($private -gt ($MemoryLimitGiB * 1GB)) { throw "$api exceeded configured per-process memory budget" }
            if ($cycle.Elapsed.TotalMinutes -gt 45) { throw "$api exceeded 45-minute iteration timeout" }
        }
        if ($proc.ExitCode -ne 0) { throw "$api exit code $($proc.ExitCode)" }
        $proc.Dispose(); $proc=$null
        if (!(Test-Path -LiteralPath $runs)) { throw "$api produced no test output" }
        $pngs = @(Get-ChildItem -LiteralPath $runs -Filter '*.png' -Recurse -File)
        $logs = @(Get-ChildItem -LiteralPath $runs -Filter 'log.txt' -Recurse -File)
        if (!($logs | ForEach-Object { Get-Content -LiteralPath $_.FullName -Raw } | Where-Object { $_ -match 'Tests complete' })) { throw "$api did not report Tests complete" }
        foreach ($renderer in @('quick','standard','realistic')) {
            for ($frame=0;$frame -le $EndFrame;$frame++) {
                $match = @($pngs | Where-Object Name -match ("^" + $frame + "_" + $renderer + "([_.]|$)"))
                if (!$match.Count) { throw "$api missing frame $frame / $renderer" }
                if ($frame -eq 0 -or $frame -eq $EndFrame) {
                    Assert-Render $match[0].FullName
                    Copy-Item -LiteralPath $match[0].FullName -Destination (Join-Path $out "$api-$frame-$renderer.png") -Force
                }
            }
        }
        $iterations++
        [pscustomobject]@{ iteration=$iterations; api=$api; seconds=[Math]::Round($cycle.Elapsed.TotalSeconds,2); peakPrivateBytes=$peak; pngCount=$pngs.Count; complete=$true } | Export-Csv -LiteralPath $runCsv -NoTypeInformation -Append
        Write-Report 'running'
        Write-Host "Completed iteration $iterations ($api); $([Math]::Round($timer.Elapsed.TotalHours,3)) / 72 hours"
    }
    if ($timer.Elapsed -lt $duration -or $iterations -lt 2) { throw 'Required duration or both rendering APIs not completed' }
    if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $ExpectedSha256) { throw 'Executable changed during soak' }
    Write-Report 'completed'
} catch {
    $failure = $_.Exception.Message
    Write-Report 'failed'
    foreach ($name in @('stdout.txt','stderr.txt')) {
        $file=Join-Path $scratch $name
        if (Test-Path -LiteralPath $file) { Copy-Item -LiteralPath $file -Destination $out -Force }
    }
    throw
} finally {
    if ($proc -and !$proc.HasExited) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue }
    if (Test-Path -LiteralPath $scratch) { Remove-Item -LiteralPath $scratch -Recurse -Force }
}
