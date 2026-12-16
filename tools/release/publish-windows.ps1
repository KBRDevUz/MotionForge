# Publish only the artifact from this verified source commit; never move a tag
# or replace an asset on an existing release.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Invoke-Gh {
    param([Parameter(Mandatory)][string[]] $GhArgs, [int] $Timeout = 120000)
    $process = [System.Diagnostics.Process]::new()
    try {
        $process.StartInfo.FileName = (Get-Command gh.exe -ErrorAction Stop).Source
        foreach ($arg in $GhArgs) { $process.StartInfo.ArgumentList.Add($arg) }
        $process.StartInfo.UseShellExecute = $false
        $process.StartInfo.CreateNoWindow = $true
        $process.StartInfo.RedirectStandardOutput = $true
        $process.StartInfo.RedirectStandardError = $true
        if (-not $process.Start()) { throw 'Could not start GitHub CLI' }
        $outTask = $process.StandardOutput.ReadToEndAsync()
        $errTask = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit($Timeout)) {
            $process.Kill($true)
            throw 'GitHub command timed out'
        }
        return [PSCustomObject]@{
            Code = $process.ExitCode
            Output = $outTask.GetAwaiter().GetResult().Trim()
            Error = $errTask.GetAwaiter().GetResult().Trim()
        }
    }
    finally { $process.Dispose() }
}

function Get-GithubJson {
    param([Parameter(Mandatory)][string] $Endpoint, [switch] $AllowMissing)
    $result = Invoke-Gh -GhArgs @('api', '-H', 'Accept: application/vnd.github+json', $Endpoint)
    if ($result.Code -ne 0) {
        if ($AllowMissing -and $result.Error -match '\(HTTP 404\)') { return $null }
        throw "GitHub API failed: $($result.Error)"
    }
    return $result.Output | ConvertFrom-Json
}

$repoDirectory = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$repo = $env:GITHUB_REPOSITORY
$sha = $env:GITHUB_SHA
$version = $env:RELEASE_VERSION
if ($repo -ne 'KBRDevUz/MotionForge' -or $sha -notmatch '^[0-9a-f]{40}$') {
    throw 'Unexpected release repository or source commit'
}
if ($version -notmatch '^\d+\.\d+\.\d+(?:-[0-9A-Za-z]+(?:\.[0-9A-Za-z]+)*)?$' -or
    $version -ne (Get-Content -LiteralPath (Join-Path $repoDirectory 'VERSION') -Raw).Trim()) {
    throw 'Release version differs from the verified source'
}
$tag = "v$version"
$branch = "release/motionforge-$tag"
if ($env:GITHUB_REF -ne "refs/heads/$branch") { throw 'Publishing requires the matching release branch' }
$sourceCommit = Get-GithubJson -Endpoint "repos/$repo/git/commits/$sha"
$subject = ($sourceCommit.message -split "`n", 2)[0].TrimEnd("`r")
if ($env:GITHUB_EVENT_NAME -eq 'push') {
    if ($subject -ne "Release MotionForge $tag") { throw 'This commit did not request release publication' }
} elseif ($env:GITHUB_EVENT_NAME -ne 'workflow_dispatch' -or $env:MANUAL_PUBLISH -ne 'true') {
    throw 'Release publication was not requested'
}
$branchRef = Get-GithubJson -Endpoint "repos/$repo/git/ref/heads/$branch"
if ($branchRef.object.type -ne 'commit' -or $branchRef.object.sha -ne $sha) {
    throw 'The branch advanced while this build ran; publish only its newest verified commit'
}

$dist = Join-Path $repoDirectory 'dist'
$manifestPath = Join-Path $dist 'update-manifest.json'
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$asset = "MotionForge-$version-windows-x64.zip"
$channel = if ($version.Contains('-')) { 'beta' } else { 'stable' }
if ($manifest.schema -ne 1 -or $manifest.version -ne $version -or $manifest.tag -ne $tag -or
    $manifest.source_commit -ne $sha -or $manifest.channel -ne $channel -or $manifest.platform -ne 'windows-x64' -or
    $manifest.asset -ne $asset -or $manifest.archive_root -ne 'MotionForge') {
    throw 'The update manifest is not for this release/source/platform'
}
$archive = Get-Item -LiteralPath (Join-Path $dist $asset)
$hash = (Get-FileHash -LiteralPath $archive.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
if ($hash -ne $manifest.sha256 -or $archive.Length -ne $manifest.size) { throw 'Release ZIP checksum or size differs from its manifest' }
$setupAsset = "MotionForge-$version-windows-x64-Setup.exe"
$installer = Get-Content -LiteralPath (Join-Path $dist 'installer-verification.json') -Raw | ConvertFrom-Json
$setup = Get-Item -LiteralPath (Join-Path $dist $setupAsset)
$setupHash = (Get-FileHash -LiteralPath $setup.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
if ($installer.schema -ne 1 -or $installer.version -ne $version -or $installer.source_commit -ne $sha -or
    $installer.platform -ne 'windows-x64' -or $installer.asset -ne $setupAsset -or
    $installer.sha256 -ne $setupHash -or $installer.size -ne $setup.Length -or
    $installer.fixture_smoke_passed -cne $true) {
    throw 'The installer verification is not for this source/package or its fixture test did not pass'
}
$installed = $installer.installed_package
$associationExtensions = @('.miproject', '.mproj', '.miobject', '.mani', '.mimodel', '.bbmodel', '.obj', '.glb', '.prisma', '.proj', '.pobject', '.pclip')
if ($installed.schema -ne 1 -or $installed.version -ne $version -or $installed.passed -cne $true -or $installed.inplace_upgrade_verified -cne $true -or
    $installed.payload_files_verified -lt 1 -or $installed.occupied_destination_preserved -cne $true -or
    $installed.original_defaults_preserved -cne $true -or $installed.uninstall_launcher_verified -cne $true -or
    $installed.user_data_files_preserved -lt 8 -or
    @($installed.optional_extensions_verified).Count -ne $associationExtensions.Count -or
    @(Compare-Object $associationExtensions @($installed.optional_extensions_verified)).Count -ne 0) {
    throw 'The installer report does not verify installation, optional associations and safe uninstall'
}
$expectedNames = @($asset, 'update-manifest.json', 'package-verification.json', $setupAsset, 'installer-verification.json')
$checksums = @(Get-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') | Where-Object { $_.Trim() })
if ($checksums.Count -ne $expectedNames.Count) { throw 'Unexpected checksum manifest entries' }
$checked = @{}
foreach ($line in $checksums) {
    if ($line -notmatch '^([0-9a-f]{64})  ([A-Za-z0-9._-]+)$') { throw 'Invalid checksum record' }
    $expectedHash = $Matches[1]
    $name = $Matches[2]
    if ($name -notin $expectedNames -or $checked.ContainsKey($name)) { throw 'Unexpected or duplicate checksum filename' }
    if ((Get-FileHash -LiteralPath (Join-Path $dist $name) -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expectedHash) {
        throw "Checksum verification failed for $name"
    }
    $checked[$name] = $expectedHash
}
$notes = Join-Path $repoDirectory "docs\releases\$version.md"
if (-not (Test-Path -LiteralPath $notes -PathType Leaf)) { throw 'Release notes are missing' }

$tagRef = Get-GithubJson -Endpoint "repos/$repo/git/ref/tags/$tag" -AllowMissing
if ($null -ne $tagRef) {
    $object = $tagRef.object
    for ($depth = 0; $object.type -eq 'tag' -and $depth -lt 5; $depth++) {
        $object = (Get-GithubJson -Endpoint "repos/$repo/git/tags/$($object.sha)").object
    }
    if ($object.type -ne 'commit' -or $object.sha -ne $sha) { throw 'The tag already identifies a different commit; it will not be moved' }
}
$existing = Get-GithubJson -Endpoint "repos/$repo/releases/tags/$tag" -AllowMissing
$publishNames = @($expectedNames) + 'SHA256SUMS.txt'
if ($null -ne $existing) {
    if ($existing.draft -or $existing.prerelease -ne $version.Contains('-')) { throw 'Existing release state differs from this publication' }
    foreach ($name in $publishNames) {
        $remote = @($existing.assets | Where-Object { $_.name -eq $name })
        $localHash = (Get-FileHash -LiteralPath (Join-Path $dist $name) -Algorithm SHA256).Hash.ToLowerInvariant()
        if ($remote.Count -ne 1 -or $remote[0].digest -ne "sha256:$localHash") {
            throw "Existing release asset $name is missing or differs; published assets will not be replaced"
        }
    }
    Write-Host "Verified existing release: $($existing.html_url)"
    exit 0
}
if ($null -eq $tagRef) {
    $created = Invoke-Gh -GhArgs @('api', '--method', 'POST', "repos/$repo/git/refs", '-f', "ref=refs/tags/$tag", '-f', "sha=$sha")
    if ($created.Code -ne 0) { throw "Could not create immutable tag: $($created.Error)" }
}
$arguments = @('release', 'create', $tag, '--repo', $repo, '--verify-tag', '--target', $sha,
    '--title', "MotionForge $version - Windows x64", '--notes-file', $notes)
if ($version.Contains('-')) { $arguments += '--prerelease' }
foreach ($name in $publishNames) { $arguments += Join-Path $dist $name }
$release = Invoke-Gh -GhArgs $arguments -Timeout 600000
if ($release.Code -ne 0) { throw "Release creation/upload failed: $($release.Error)" }
Write-Host $release.Output
"Published $tag from $sha`n$($release.Output)" >> $env:GITHUB_STEP_SUMMARY
