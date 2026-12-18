# Real optimized internal native renderer on the hosted Windows worker, not a physical GPU
# qualification or private Prisma sample comparison. Fail if graphics context
# or rendered files are unavailable.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$build = Join-Path $repo 'build-release'
$exe = Join-Path $build 'RelWithDebInfo\MotionForge.exe'
$fixture = Join-Path $repo 'rendering\test_project\test_project.miproject'
$out = Join-Path $repo 'render-smoke'
New-Item -ItemType Directory -Path $out -Force | Out-Null
if (!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath $fixture)) { throw 'Optimized internal native executable or versioned render project is missing' }
Add-Type -AssemblyName System.Drawing
$results = @()
foreach ($api in @('DirectX','OpenGL')) {
    $stdout = Join-Path $out "$api.stdout.txt"
    $stderr = Join-Path $out "$api.stderr.txt"
    $renderArgs = @('--test', ('"' + $fixture + '"'), '--start','0','--end','0','--no_skip_blocks','--agent','Codex','--set','samples=4')
    if ($api -eq 'OpenGL') { $renderArgs += @('--gfx','OpenGL') }
    $start = [DateTime]::UtcNow
    $proc = $null
    $status = 'failed'
    $reason = ''
    $evidence = @()
    try {
        $proc = Start-Process -FilePath $exe -WorkingDirectory $build -ArgumentList $renderArgs -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
        if (!$proc.WaitForExit(600000)) {
            Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
            throw 'Render subprocess timed out after 600 seconds'
        }
        if ($proc.ExitCode -ne 0) { throw "MotionForge exit code $($proc.ExitCode)" }
        $runs = Join-Path (Split-Path -Parent $fixture) 'runs'
        $pngs = @(Get-ChildItem -LiteralPath $runs -Filter '*.png' -Recurse -File -ErrorAction SilentlyContinue | Where-Object LastWriteTimeUtc -ge $start)
        foreach ($renderer in @('quick','standard','realistic')) {
            if (!@($pngs | Where-Object Name -match "^0_${renderer}([_.]|$)").Count) { throw "Missing frame 0 output from $renderer; found $($pngs.Count) total PNGs" }
        }
        $logs = @(Get-ChildItem -LiteralPath $runs -Recurse -File -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTimeUtc -ge $start -and ($_.Extension -eq '.csv' -or $_.Name -eq 'log.txt') })
        foreach ($log in $logs) { Copy-Item -LiteralPath $log.FullName -Destination (Join-Path $out "$api-$($log.Name)") }
        if (!@($logs | Where-Object Name -eq 'log.txt').Count) { throw 'Renderer completion log absent' }
        $completion = @($logs | Where-Object Name -eq 'log.txt' | ForEach-Object { Get-Content -LiteralPath $_.FullName -Raw })
        if (!($completion -match 'Tests complete')) { throw 'Native renderer did not report completed tests' }
        $idx = 0
        foreach ($png in $pngs) {
            $bmp = [Drawing.Bitmap]::FromFile($png.FullName)
            try {
                if ($bmp.Width -le 1 -or $bmp.Height -le 1) { throw "Invalid render dimensions in $($png.Name)" }
                $visible = 0
                $strideX = [Math]::Max(1,[Math]::Floor($bmp.Width/64))
                $strideY = [Math]::Max(1,[Math]::Floor($bmp.Height/64))
                for ($y=0; $y -lt $bmp.Height; $y+=$strideY) {
                    for ($x=0; $x -lt $bmp.Width; $x+=$strideX) {
                        $px=$bmp.GetPixel($x,$y)
                        if ($px.A -gt 8 -and [Math]::Max($px.R,[Math]::Max($px.G,$px.B)) -gt 12) { $visible++ }
                    }
                }
                if ($visible -eq 0) { throw "Black or transparent render: $($png.Name)" }
                $copied = "$api-$idx-$($png.Name)"
                Copy-Item -LiteralPath $png.FullName -Destination (Join-Path $out $copied)
                $evidence += @{ file=$copied; width=$bmp.Width; height=$bmp.Height; nonBlackSamples=$visible; sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath $png.FullName).Hash }
                $idx++
            } finally { $bmp.Dispose() }
        }
        $status='passed'
    } catch {
        $reason=$_.Exception.Message
        Write-Warning "$api rendering smoke failed: $reason"
    } finally {
        # Collect failure logs even if no PNGs were created. This is an
        # isolated GitHub runner; never include user projects or credentials.
        foreach ($logPath in @((Join-Path $build 'Data\log.txt'),(Join-Path $build 'Data\log.previous.txt'))) {
            if (Test-Path -LiteralPath $logPath) {
                Copy-Item -LiteralPath $logPath -Destination (Join-Path $out "$api-native-$([IO.Path]::GetFileName($logPath))") -Force
            }
        }
    }
    $results += @{ api=$api; status=$status; reason=$reason; frame=0; elapsedSeconds=([DateTime]::UtcNow-$start).TotalSeconds; pngs=$evidence }
}
@{ scope='Hosted Windows optimized RelWithDebInfo native renderer smoke using repository fixture; not the shipping Release binary or a physical GPU qualification'; commit=$env:GITHUB_SHA; results=$results } | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $out 'render-smoke.json') -Encoding UTF8
if (@($results | Where-Object { $_.status -ne 'passed' }).Count -ne 0) { throw 'Hosted Windows render smoke failed; release remains blocked' }
