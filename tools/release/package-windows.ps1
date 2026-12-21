# Build a portable bundle only after checking the actual executable and icon.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$repo = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$version = (Get-Content -LiteralPath (Join-Path $repo 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+(?:-[0-9A-Za-z]+(?:\.[0-9A-Za-z]+)*)?$') {
    throw 'VERSION is invalid'
}
$commit = $env:GITHUB_SHA
if (-not $commit) {
    $commit = (& git -C $repo rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Could not identify the source commit' }
}
if ($commit -notmatch '^[0-9a-f]{40}$') { throw 'Source commit must be a full SHA' }

$package = Join-Path $repo 'install\MotionForge'
$exe = Join-Path $package 'MotionForge.exe'
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'MotionForge.exe was not installed' }
if (Test-Path -LiteralPath (Join-Path $package 'MotionForgePluginHost.exe')) { throw 'Obsolete executable in portable bundle; clean staging directory' }
$metadata = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($exe)
if ($metadata.ProductName -ne 'MotionForge' -or $metadata.ProductVersion -ne $version -or $metadata.FileVersion -ne $version) {
    throw 'Executable version/product resources do not match VERSION'
}
$parts = ($version -split '-', 2)[0].Split('.')
if ($metadata.FileMajorPart -ne [int]$parts[0] -or $metadata.FileMinorPart -ne [int]$parts[1] -or $metadata.FileBuildPart -ne [int]$parts[2]) {
    throw 'Executable numeric version does not match VERSION'
}
$revision = 0
if ($version -match '-(?:.*\.)?(\d+)$') { $revision = [int]$Matches[1] }
if ($metadata.FilePrivatePart -ne $revision) { throw 'Executable numeric prerelease revision does not match VERSION' }

# Validate the real installed character/clip payload and required export branding.
# Checking source alone is not enough: setup previously shipped metadata without ZIPs.
$sourcePresets = Join-Path $repo 'GmProject\datafiles\Data\CharacterPresets'
$installedPresets = Join-Path $package 'Data\CharacterPresets'
$sourceManifest = Join-Path $sourcePresets 'manifest.json'
$installedManifest = Join-Path $installedPresets 'manifest.json'
if (!(Test-Path -LiteralPath $installedManifest -PathType Leaf)) { throw 'Built-in asset manifest missing from installation' }
if ((Get-FileHash -LiteralPath $sourceManifest -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $installedManifest -Algorithm SHA256).Hash) {
    throw 'Installed asset manifest differs from source'
}
$assetPacks = @(Get-Content -LiteralPath $sourceManifest -Raw | ConvertFrom-Json)
if ($assetPacks.Count -ne 7) { throw 'Expected seven verified character/animation packs' }
foreach ($pack in $assetPacks) {
    if ($pack.file -notmatch '^MF_[a-z]+\.zip
$process.StartInfo.FileName = $exe
$process.StartInfo.Arguments = '--version'
$process.StartInfo.WorkingDirectory = $package
$process.StartInfo.UseShellExecute = $false
$process.StartInfo.CreateNoWindow = $true
$process.StartInfo.RedirectStandardOutput = $true
$process.StartInfo.RedirectStandardError = $true
if (-not $process.Start()) { throw 'Could not launch MotionForge version smoke test' }
$stdoutTask = $process.StandardOutput.ReadToEndAsync()
$stderrTask = $process.StandardError.ReadToEndAsync()
if (-not $process.WaitForExit(15000)) {
    $process.Kill($true)
    throw 'MotionForge --version did not exit within 15 seconds'
}
$stdout = $stdoutTask.GetAwaiter().GetResult().Trim()
$stderr = $stderrTask.GetAwaiter().GetResult().Trim()
if ($process.ExitCode -ne 0 -or $stdout -ne "MotionForge $version" -or $stderr) {
    throw "Version smoke test failed: exit=$($process.ExitCode), stdout=$stdout, stderr=$stderr"
}
$process.Dispose()

foreach ($name in @('README.md', 'ABOUT.md', 'FEATURES.md', 'ARCHITECTURE.md', 'LICENSE_AUDIT.md',
        'THIRD_PARTY_NOTICES.md', 'ATTRIBUTION.md', 'ROADMAP.md', 'BUILD.md', 'RENDER.md', 'AGENTS.md', 'VERSION')) {
    Copy-Item -LiteralPath (Join-Path $repo $name) -Destination $package -Force
}
Get-ChildItem -LiteralPath $repo -File | Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE)(\.|$)' } |
    Copy-Item -Destination $package -Force
Copy-Item -LiteralPath (Join-Path $repo 'docs') -Destination $package -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repo 'skills') -Destination $package -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repo 'LICENSES') -Destination $package -Recurse -Force
$licenseRoots = [ordered]@{
    Qt = 'Qt\5.15.19\qt5\qtbase'
    OpenSSL = 'OpenSSL\openssl-3.0.21'
    FFmpeg = 'FFmpeg\ffmpeg-5.1.10'
    x264 = 'x264\x264-master'
    Libzip = 'Libzip\libzip-1.11.4'
    OpenAL = 'OpenAL\openal-soft-1.24.3'
    Zstd = 'Zstd\zstd-1.5.7'
}
foreach ($entry in $licenseRoots.GetEnumerator()) {
    $source = Join-Path $env:DEV_DIR $entry.Value
    $texts = @(Get-ChildItem -LiteralPath $source -File | Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE)(\.|$)' })
    if ($texts.Count -eq 0) { throw "Dependency license texts are missing for $($entry.Key)" }
    $destination = Join-Path $package "LICENSES\$($entry.Key)"
    New-Item -ItemType Directory -Path $destination -Force | Out-Null
    $texts | Copy-Item -Destination $destination -Force
    if ($entry.Key -eq 'Qt') {
        $thirdParty = Join-Path $source 'src\3rdparty'
        if (Test-Path -LiteralPath $thirdParty -PathType Container) {
            $qtNotices = @(Get-ChildItem -LiteralPath $thirdParty -Recurse -File |
                Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE|COPYRIGHT)([._-]|$)' -or $_.Name -eq 'qt_attribution.json' })
            foreach ($notice in $qtNotices) {
                $relative = [IO.Path]::GetRelativePath($source, $notice.FullName)
                $out = Join-Path $destination $relative
                New-Item -ItemType Directory -Path (Split-Path -Parent $out) -Force | Out-Null
                Copy-Item -LiteralPath $notice.FullName -Destination $out -Force
            }
            Write-Host "Collected $($qtNotices.Count) available Qt third-party notice files; completeness remains unaudited."
        }
        # The build cache can contain Qt headers without the full source tree;
        # the audit deliberately remains open until exact notice/source delivery is verified.
        if (!(Test-Path -LiteralPath (Join-Path $source 'src\corelib') -PathType Container)) {
            Write-Warning 'Full Qt source is unavailable in this build cache. See LICENSE_AUDIT.md for remaining notice/source obligations.'
        }
    }
}
$buildInfo = [ordered]@{
    version = $version
    source_commit = $commit
    platform = 'windows-x64'
    configuration = 'Release'
    built_at_utc = [DateTime]::UtcNow.ToString('o')
    startup_check = $stdout
    numeric_file_version = "$($metadata.FileMajorPart).$($metadata.FileMinorPart).$($metadata.FileBuildPart).$($metadata.FilePrivatePart)"
    render_validation = 'not performed by the packaging smoke test'
}
$buildInfo | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $package 'build-info.json') -Encoding utf8NoBOM

# Record shipped defaults so a later updater can preserve custom/modified files
# without mistaking older application resources for user data.
$packagePrefix = $package.TrimEnd('\') + '\'
$shippedFiles = [ordered]@{}
foreach ($file in (Get-ChildItem -LiteralPath $package -Recurse -File | Sort-Object FullName)) {
    $relative = $file.FullName.Substring($packagePrefix.Length).Replace('\', '/')
    if ($relative -eq 'installation-manifest.json') { continue }
    $shippedFiles[$relative] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
}
[ordered]@{ schema = 1; version = $version; files = $shippedFiles } |
    ConvertTo-Json -Depth 4 |
    Set-Content -LiteralPath (Join-Path $package 'installation-manifest.json') -Encoding utf8NoBOM

$dist = Join-Path $repo 'dist'
New-Item -ItemType Directory -Path $dist -Force | Out-Null
$asset = "MotionForge-$version-windows-x64.zip"
$archive = Join-Path $dist $asset
Compress-Archive -LiteralPath $package -DestinationPath $archive -CompressionLevel Optimal -Force
$verification = & python (Join-Path $PSScriptRoot 'verify-windows-package.py') --folder $package --icon (Join-Path $repo 'CppProject\Asset\Icons\appicon.ico') --archive $archive
if ($LASTEXITCODE -ne 0) { throw 'Portable package verification failed' }
($verification -join "`n") | Set-Content -LiteralPath (Join-Path $dist 'package-verification.json') -Encoding utf8NoBOM
$report = ($verification -join "`n") | ConvertFrom-Json
$manifest = [ordered]@{
    schema = 1
    version = $version
    tag = "v$version"
    channel = $(if ($version.Contains('-')) { 'beta' } else { 'stable' })
    platform = 'windows-x64'
    asset = $asset
    sha256 = $report.archive_sha256
    size = $report.archive_bytes
    archive_root = 'MotionForge'
    source_commit = $commit
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $dist 'update-manifest.json') -Encoding utf8NoBOM
$checksums = foreach ($name in @($asset, 'update-manifest.json', 'package-verification.json')) {
    $digest = (Get-FileHash -LiteralPath (Join-Path $dist $name) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$digest  $name"
}
$checksums | Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
Write-Host "Verified $asset ($($report.archive_bytes) bytes)"
Write-Host "SHA256: $($report.archive_sha256)"
Write-Host $stdout

) { throw 'Invalid bundled pack filename' }
    $installedPack = Join-Path $installedPresets $pack.file
    if (!(Test-Path -LiteralPath $installedPack -PathType Leaf)) { throw "Bundled asset pack missing: $($pack.file)" }
    if ((Get-FileHash -LiteralPath $installedPack -Algorithm SHA256).Hash.ToLowerInvariant() -ne $pack.sha256 -or
        (Get-Item -LiteralPath $installedPack).Length -ne $pack.bytes) { throw "Bundled asset pack corrupt: $($pack.file)" }
}
foreach ($i in 0..2) {
    $name = "Brand$i.png"
    $source = Join-Path $repo "GmProject\datafiles\Data\Render\$name"
    $installed = Join-Path $package "Data\Render\$name"
    if (!(Test-Path -LiteralPath $installed -PathType Leaf) -or
        (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $installed -Algorithm SHA256).Hash) {
        throw "Required export branding missing or corrupt: $name"
    }
}
Write-Host 'Verified seven installed asset packs and all three required export brand textures.'

$process = [System.Diagnostics.Process]::new()
$process.StartInfo.FileName = $exe
$process.StartInfo.Arguments = '--version'
$process.StartInfo.WorkingDirectory = $package
$process.StartInfo.UseShellExecute = $false
$process.StartInfo.CreateNoWindow = $true
$process.StartInfo.RedirectStandardOutput = $true
$process.StartInfo.RedirectStandardError = $true
if (-not $process.Start()) { throw 'Could not launch MotionForge version smoke test' }
$stdoutTask = $process.StandardOutput.ReadToEndAsync()
$stderrTask = $process.StandardError.ReadToEndAsync()
if (-not $process.WaitForExit(15000)) {
    $process.Kill($true)
    throw 'MotionForge --version did not exit within 15 seconds'
}
$stdout = $stdoutTask.GetAwaiter().GetResult().Trim()
$stderr = $stderrTask.GetAwaiter().GetResult().Trim()
if ($process.ExitCode -ne 0 -or $stdout -ne "MotionForge $version" -or $stderr) {
    throw "Version smoke test failed: exit=$($process.ExitCode), stdout=$stdout, stderr=$stderr"
}
$process.Dispose()

foreach ($name in @('README.md', 'ABOUT.md', 'FEATURES.md', 'ARCHITECTURE.md', 'LICENSE_AUDIT.md',
        'THIRD_PARTY_NOTICES.md', 'ATTRIBUTION.md', 'ROADMAP.md', 'BUILD.md', 'RENDER.md', 'AGENTS.md', 'VERSION')) {
    Copy-Item -LiteralPath (Join-Path $repo $name) -Destination $package -Force
}
Get-ChildItem -LiteralPath $repo -File | Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE)(\.|$)' } |
    Copy-Item -Destination $package -Force
Copy-Item -LiteralPath (Join-Path $repo 'docs') -Destination $package -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repo 'skills') -Destination $package -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repo 'LICENSES') -Destination $package -Recurse -Force
$licenseRoots = [ordered]@{
    Qt = 'Qt\5.15.19\qt5\qtbase'
    OpenSSL = 'OpenSSL\openssl-3.0.21'
    FFmpeg = 'FFmpeg\ffmpeg-5.1.10'
    x264 = 'x264\x264-master'
    Libzip = 'Libzip\libzip-1.11.4'
    OpenAL = 'OpenAL\openal-soft-1.24.3'
    Zstd = 'Zstd\zstd-1.5.7'
}
foreach ($entry in $licenseRoots.GetEnumerator()) {
    $source = Join-Path $env:DEV_DIR $entry.Value
    $texts = @(Get-ChildItem -LiteralPath $source -File | Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE)(\.|$)' })
    if ($texts.Count -eq 0) { throw "Dependency license texts are missing for $($entry.Key)" }
    $destination = Join-Path $package "LICENSES\$($entry.Key)"
    New-Item -ItemType Directory -Path $destination -Force | Out-Null
    $texts | Copy-Item -Destination $destination -Force
    if ($entry.Key -eq 'Qt') {
        $thirdParty = Join-Path $source 'src\3rdparty'
        if (Test-Path -LiteralPath $thirdParty -PathType Container) {
            $qtNotices = @(Get-ChildItem -LiteralPath $thirdParty -Recurse -File |
                Where-Object { $_.Name -match '^(LICENSE|COPYING|NOTICE|COPYRIGHT)([._-]|$)' -or $_.Name -eq 'qt_attribution.json' })
            foreach ($notice in $qtNotices) {
                $relative = [IO.Path]::GetRelativePath($source, $notice.FullName)
                $out = Join-Path $destination $relative
                New-Item -ItemType Directory -Path (Split-Path -Parent $out) -Force | Out-Null
                Copy-Item -LiteralPath $notice.FullName -Destination $out -Force
            }
            Write-Host "Collected $($qtNotices.Count) available Qt third-party notice files; completeness remains unaudited."
        }
        # The build cache can contain Qt headers without the full source tree;
        # the audit deliberately remains open until exact notice/source delivery is verified.
        if (!(Test-Path -LiteralPath (Join-Path $source 'src\corelib') -PathType Container)) {
            Write-Warning 'Full Qt source is unavailable in this build cache. See LICENSE_AUDIT.md for remaining notice/source obligations.'
        }
    }
}
$buildInfo = [ordered]@{
    version = $version
    source_commit = $commit
    platform = 'windows-x64'
    configuration = 'Release'
    built_at_utc = [DateTime]::UtcNow.ToString('o')
    startup_check = $stdout
    numeric_file_version = "$($metadata.FileMajorPart).$($metadata.FileMinorPart).$($metadata.FileBuildPart).$($metadata.FilePrivatePart)"
    render_validation = 'not performed by the packaging smoke test'
}
$buildInfo | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $package 'build-info.json') -Encoding utf8NoBOM

# Record shipped defaults so a later updater can preserve custom/modified files
# without mistaking older application resources for user data.
$packagePrefix = $package.TrimEnd('\') + '\'
$shippedFiles = [ordered]@{}
foreach ($file in (Get-ChildItem -LiteralPath $package -Recurse -File | Sort-Object FullName)) {
    $relative = $file.FullName.Substring($packagePrefix.Length).Replace('\', '/')
    if ($relative -eq 'installation-manifest.json') { continue }
    $shippedFiles[$relative] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
}
[ordered]@{ schema = 1; version = $version; files = $shippedFiles } |
    ConvertTo-Json -Depth 4 |
    Set-Content -LiteralPath (Join-Path $package 'installation-manifest.json') -Encoding utf8NoBOM

$dist = Join-Path $repo 'dist'
New-Item -ItemType Directory -Path $dist -Force | Out-Null
$asset = "MotionForge-$version-windows-x64.zip"
$archive = Join-Path $dist $asset
Compress-Archive -LiteralPath $package -DestinationPath $archive -CompressionLevel Optimal -Force
$verification = & python (Join-Path $PSScriptRoot 'verify-windows-package.py') --folder $package --icon (Join-Path $repo 'CppProject\Asset\Icons\appicon.ico') --archive $archive
if ($LASTEXITCODE -ne 0) { throw 'Portable package verification failed' }
($verification -join "`n") | Set-Content -LiteralPath (Join-Path $dist 'package-verification.json') -Encoding utf8NoBOM
$report = ($verification -join "`n") | ConvertFrom-Json
$manifest = [ordered]@{
    schema = 1
    version = $version
    tag = "v$version"
    channel = $(if ($version.Contains('-')) { 'beta' } else { 'stable' })
    platform = 'windows-x64'
    asset = $asset
    sha256 = $report.archive_sha256
    size = $report.archive_bytes
    archive_root = 'MotionForge'
    source_commit = $commit
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $dist 'update-manifest.json') -Encoding utf8NoBOM
$checksums = foreach ($name in @($asset, 'update-manifest.json', 'package-verification.json')) {
    $digest = (Get-FileHash -LiteralPath (Join-Path $dist $name) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$digest  $name"
}
$checksums | Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
Write-Host "Verified $asset ($($report.archive_bytes) bytes)"
Write-Host "SHA256: $($report.archive_sha256)"
Write-Host $stdout

