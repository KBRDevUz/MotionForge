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
    $mesaFiles = @()
    $mesaTemp = $null
    $oldGallium = $env:GALLIUM_DRIVER
    $oldQtOpenGL = $env:QT_OPENGL
    $oldQtOpenGLDll = $env:QT_OPENGL_DLL
    $oldMesaVersionOverride = $env:MESA_GL_VERSION_OVERRIDE
    $oldLibglAlwaysSoftware = $env:LIBGL_ALWAYS_SOFTWARE
    $oldQtLoggingRules = $env:QT_LOGGING_RULES
    $useHostedMesa = $api -eq 'OpenGL' -and $env:GITHUB_ACTIONS -eq 'true'
    try {
        # Hosted CI has no hardware OpenGL ICD. Deploy a pinned Mesa runtime only
        # beside the internal QA executable, never into the shipping package.
        if ($useHostedMesa) {
            $mesaVersion = '23.3.5'
            $mesaTemp = Join-Path $env:RUNNER_TEMP ('mf-mesa-' + [Guid]::NewGuid().ToString('N'))
            New-Item -ItemType Directory -Path $mesaTemp | Out-Null
            $archive = Join-Path $mesaTemp 'mesa.7z'
            $url = "https://github.com/pal1000/mesa-dist-win/releases/download/$mesaVersion/mesa3d-$mesaVersion-release-msvc.7z"
            Invoke-WebRequest -Uri $url -OutFile $archive
            & "$env:ProgramFiles\7-Zip\7z.exe" x $archive "-o$mesaTemp" -y | Out-Null
            if ($LASTEXITCODE -ne 0) { throw 'Mesa extraction failed' }
            foreach ($dll in @('opengl32.dll','libglapi.dll','libgallium_wgl.dll')) {
                $source = Join-Path $mesaTemp "x64\$dll"
                $localName = if ($dll -eq 'opengl32.dll') { 'opengl32sw.dll' } else { $dll }
                $target = Join-Path (Split-Path -Parent $exe) $localName
                if (Test-Path -LiteralPath $target) { throw "Refusing to overwrite $target" }
                Copy-Item -LiteralPath $source -Destination $target
                $mesaFiles += $target
            }
            # By default Qt's WGL loader explicitly loads the system OpenGL DLL.
            # Set its explicit library override to the QA-local software driver.
            # The distinct basename also lets Qt use the driver's WGL pixel-format
            # entry points instead of the system opengl32/GDI fallback.
            $env:QT_OPENGL_DLL = Join-Path (Split-Path -Parent $exe) 'opengl32sw.dll'
            $env:GALLIUM_DRIVER = 'llvmpipe'
            $env:LIBGL_ALWAYS_SOFTWARE = '1'
            Remove-Item Env:MESA_GL_VERSION_OVERRIDE -ErrorAction SilentlyContinue
            $env:QT_OPENGL = 'desktop'
            $env:QT_LOGGING_RULES = 'qt.qpa.gl=true'
            Write-Host "OpenGL smoke uses Mesa $mesaVersion llvmpipe (software, not physical GPU); explicit Qt software DLL selected"
        }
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
        if ($useHostedMesa) {
            $nativeLogPath = Join-Path $build 'Data\log.txt'
            if (!(Test-Path -LiteralPath $nativeLogPath)) { throw 'OpenGL native diagnostic log absent' }
            if ((Get-Item -LiteralPath $nativeLogPath).LastWriteTimeUtc -lt $start) { throw 'OpenGL diagnostics are stale' }
            $nativeLogText = Get-Content -LiteralPath $nativeLogPath -Raw
            if ($nativeLogText -notmatch 'GL_RENDERER:\s*llvmpipe') {
                throw 'OpenGL context did not confirm the expected Mesa llvmpipe renderer'
            }
            if ($nativeLogText -notmatch 'OpenGL version:\s*(\d+)\.(\d+)' -or
                [version]::new([int]$Matches[1], [int]$Matches[2]) -lt [version]'4.3') {
                throw 'Hosted OpenGL context did not meet the requested 4.3 minimum'
            }
        }
        $status='passed'
    } catch {
        $reason=$_.Exception.Message
        Write-Warning "$api rendering smoke failed: $reason"
    } finally {
        foreach ($dll in $mesaFiles) { Remove-Item -LiteralPath $dll -Force }
        if ($mesaTemp) { Remove-Item -LiteralPath $mesaTemp -Recurse -Force }
        $env:GALLIUM_DRIVER = $oldGallium
        $env:QT_OPENGL = $oldQtOpenGL
        $env:QT_OPENGL_DLL = $oldQtOpenGLDll
        $env:MESA_GL_VERSION_OVERRIDE = $oldMesaVersionOverride
        $env:LIBGL_ALWAYS_SOFTWARE = $oldLibglAlwaysSoftware
        $env:QT_LOGGING_RULES = $oldQtLoggingRules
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
