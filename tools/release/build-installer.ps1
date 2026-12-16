param(
    [string] $CompilerPath = '',
    [switch] $FixtureOnly
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (-not $IsWindows) { throw 'The Windows installer build requires PowerShell 7 on Windows' }

$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$package = Join-Path $repo 'install\MotionForge'
$dist = Join-Path $repo 'dist'
$build = Join-Path $repo 'build-installer'
$icon = Join-Path $repo 'CppProject\Asset\Icons\appicon.ico'

if (-not $CompilerPath) {
    foreach ($candidate in @(
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:ProgramFiles 'Inno Setup 7\ISCC.exe'),
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 7\ISCC.exe'))) {
        if (-not $CompilerPath -and (Test-Path -LiteralPath $candidate -PathType Leaf)) { $CompilerPath = $candidate }
    }
    if (-not $CompilerPath) {
        $command = Get-Command ISCC.exe -CommandType Application -ErrorAction SilentlyContinue
        if ($null -ne $command) { $CompilerPath = $command.Source }
    }
}
if (-not $CompilerPath -or -not (Test-Path -LiteralPath $CompilerPath -PathType Leaf)) {
    throw 'Install official Inno Setup 6.3+ or supply -CompilerPath. GitHub windows-2022 runners normally include it.'
}
$CompilerPath = [IO.Path]::GetFullPath($CompilerPath)
New-Item -ItemType Directory -Path $build -Force | Out-Null
# ISCC's executable resource (or a PATH shim) is not the compiler engine version.
# Inno 6 lacks --version; a real output-disabled compile reports its loaded engine.
$compilerProbe = Join-Path $build 'compiler-check.iss'
@'
[Setup]
AppName=MotionForge compiler compatibility check
AppVersion=0
CreateAppDir=no
Uninstallable=no
Output=no
'@ | Set-Content -LiteralPath $compilerProbe -Encoding utf8NoBOM
Write-Host "Inno Setup compiler: $CompilerPath"
$compilerOutput = @(& $CompilerPath $compilerProbe 2>&1)
$compilerExitCode = $LASTEXITCODE
$compilerOutput | Set-Content -LiteralPath (Join-Path $build 'compiler-check.log') -Encoding utf8NoBOM
$compilerOutput | Out-Host
if ($compilerExitCode -ne 0) { throw 'Inno Setup compiler probe failed; see build-installer/compiler-check.log' }
$engineMatch = [regex]::Match(($compilerOutput -join "`n"), '(?m)^Compiler engine version:\s+.*?\b(\d+\.\d+\.\d+(?:\.\d+)?)\b')
if (-not $engineMatch.Success) { throw 'Inno Setup did not report its compiler engine version' }
$compilerVersion = $engineMatch.Groups[1].Value
if ([version]$compilerVersion -lt [version]'6.3.0') { throw "Inno Setup 6.3 or newer is required; found $compilerVersion" }

. (Join-Path $repo 'WinUtils.ps1')
Import-VisualStudioEnvironment -TargetArchitecture x64

$resource = Join-Path $build 'uninstall.rc'
$compiledResource = Join-Path $build 'uninstall.res'
$escapedIcon = $icon.Replace('\', '\\').Replace('"', '\"')
@('#pragma code_page(65001)', "1 ICON `"$escapedIcon`"") | Set-Content -LiteralPath $resource -Encoding utf8NoBOM
& rc.exe /nologo /fo $compiledResource $resource
if ($LASTEXITCODE -ne 0) { throw 'Uninstall launcher resource compilation failed' }
$helper = Join-Path $build 'Uninstall.exe'
$compilerArguments = @('/nologo', '/std:c++17', '/EHsc', '/W4', '/WX', '/O2', '/MT', '/DUNICODE', '/D_UNICODE',
    (Join-Path $PSScriptRoot 'uninstall-launcher.cpp'), $compiledResource, "/Fo$(Join-Path $build 'uninstall.obj')", "/Fe$helper", '/link',
    '/SUBSYSTEM:WINDOWS', '/MANIFEST:EMBED', "/MANIFESTUAC:level='asInvoker' uiAccess='false'", 'user32.lib')
& cl.exe @compilerArguments
if ($LASTEXITCODE -ne 0) { throw 'Uninstall.exe launcher compilation failed' }

# Brand the Setup and generated Uninstall wizard using the existing application
# icon. BMPs work on the supported Inno 6.3+ baseline without new dependencies.
Add-Type -AssemblyName System.Drawing
function New-WizardArtwork {
    param([string] $Path, [int] $Width, [int] $Height, [bool] $Banner)
    $bitmap = [System.Drawing.Bitmap]::new($Width, $Height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $background = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
        [System.Drawing.Rectangle]::new(0, 0, $Width, $Height),
        [System.Drawing.Color]::FromArgb(25, 27, 38),
        [System.Drawing.Color]::FromArgb(53, 42, 77), [single]90)
    $brandIcon = [System.Drawing.Icon]::new($icon, 48, 48)
    $brandBitmap = $brandIcon.ToBitmap()
    $accent = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(181, 147, 250))
    $ink = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(238, 239, 246))
    $font = [System.Drawing.Font]::new('Segoe UI', [single]15, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
    try {
        $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $graphics.FillRectangle($background, 0, 0, $Width, $Height)
        if ($Banner) {
            $graphics.FillRectangle($accent, 16, 26, 4, 50)
            $graphics.DrawImage($brandBitmap, [System.Drawing.Rectangle]::new(42, 88, 80, 80))
            $graphics.DrawString('MotionForge', $font, $ink, [single]25, [single]190)
        } else {
            $graphics.DrawImage($brandBitmap, [System.Drawing.Rectangle]::new(8, 8, $Width - 16, $Height - 16))
        }
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Bmp)
    } finally {
        $font.Dispose(); $ink.Dispose(); $accent.Dispose(); $brandBitmap.Dispose(); $brandIcon.Dispose()
        $background.Dispose(); $graphics.Dispose(); $bitmap.Dispose()
    }
}
New-WizardArtwork -Path (Join-Path $build 'wizard-panel.bmp') -Width 164 -Height 314 -Banner $true
New-WizardArtwork -Path (Join-Path $build 'wizard-brand.bmp') -Width 55 -Height 55 -Banner $false

function Build-Setup {
    param([string] $Payload, [string] $Output, [string] $AppVersion, [string] $NumericVersion)
    New-Item -ItemType Directory -Path $Output -Force | Out-Null
    $arguments = @('/Qp', "/DAppVersion=$AppVersion", "/DAppNumericVersion=$NumericVersion", "/DVersionKey=$($AppVersion.Replace('-', '.'))",
        "/DPackageDir=$Payload", "/DHelperDir=$build", "/DOutputDir=$Output", "/DIconFile=$icon", (Join-Path $PSScriptRoot 'motionforge-installer.iss'))
    & $CompilerPath @arguments | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'Inno Setup compilation failed' }
    $outputFile = Join-Path $Output "MotionForge-$AppVersion-windows-x64-Setup.exe"
    if (-not (Test-Path -LiteralPath $outputFile -PathType Leaf)) { throw 'Compiled Setup.exe is missing' }
    return $outputFile
}

# Exercise installation behavior with a small isolated payload before compressing the full application
$fixture = Join-Path $build ('fixture-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixture | Out-Null
Copy-Item -LiteralPath $helper -Destination (Join-Path $fixture 'MotionForge.exe')
foreach ($folder in @('Data', 'Projects', 'Skins', 'Packs', 'Particles', 'Schematics', 'docs')) {
    New-Item -ItemType Directory -Path (Join-Path $fixture $folder) | Out-Null
    Set-Content -LiteralPath (Join-Path $fixture "$folder\fixture.txt") -Value "Installer test payload: $folder" -Encoding utf8NoBOM
}
# Include representative application-owned Data files, separately from user Data.
New-Item -ItemType Directory -Path (Join-Path $fixture 'Data\Languages'), (Join-Path $fixture 'Data\Libraries') | Out-Null
Set-Content -LiteralPath (Join-Path $fixture 'Data\Languages\english.milanguage') -Value 'Fixture language' -Encoding utf8NoBOM
Set-Content -LiteralPath (Join-Path $fixture 'Data\Libraries\fixture.dll') -Value 'Fixture native-library payload' -Encoding utf8NoBOM
$fixtureVersion = '0.0.0-installertest.' + [Guid]::NewGuid().ToString('N')
$fixtureSetup = Build-Setup $fixture (Join-Path $build 'fixture-output') $fixtureVersion '0.0.0.0'
$fixtureReport = Join-Path $build 'fixture-verification.json'
& (Join-Path $PSScriptRoot 'verify-installer.ps1') -Installer $fixtureSetup -Payload $fixture -Version $fixtureVersion -Report $fixtureReport

if ($FixtureOnly) {
    Write-Host "Verified installer fixture with Inno Setup ${compilerVersion}: $fixtureReport"
    return
}

# The full installer still requires the verified portable package and its exact release identity
$version = (Get-Content -LiteralPath (Join-Path $repo 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+(?:-[0-9A-Za-z]+(?:\.[0-9A-Za-z]+)*)?$') { throw 'VERSION is invalid' }
$exe = Join-Path $package 'MotionForge.exe'
foreach ($path in @($exe, (Join-Path $package 'installation-manifest.json'), (Join-Path $dist 'SHA256SUMS.txt'))) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw 'Build and verify the portable package before the installer' }
}
$metadata = [Diagnostics.FileVersionInfo]::GetVersionInfo($exe)
if ($metadata.ProductName -ne 'MotionForge' -or $metadata.ProductVersion -ne $version) { throw 'Payload version does not match VERSION' }
$buildInfo = Get-Content -LiteralPath (Join-Path $package 'build-info.json') -Raw | ConvertFrom-Json
if ($buildInfo.version -ne $version -or $buildInfo.source_commit -notmatch '^[0-9a-f]{40}$') { throw 'Payload build identity is invalid' }
$verification = & python (Join-Path $PSScriptRoot 'verify-windows-package.py') --folder $package --icon $icon
if ($LASTEXITCODE -ne 0) { throw 'Installer payload verification failed' }
if ((Test-Path -LiteralPath (Join-Path $package 'Uninstall.exe')) -or
    @(Get-ChildItem -LiteralPath $package -Filter 'unins*.exe' -File).Count -ne 0) {
    throw 'The portable payload must not contain an uninstaller from an existing installation'
}
New-Item -ItemType Directory -Path $dist -Force | Out-Null

$numeric = "$($metadata.FileMajorPart).$($metadata.FileMinorPart).$($metadata.FileBuildPart).$($metadata.FilePrivatePart)"
$installer = Build-Setup $package $dist $version $numeric
$installedReport = Join-Path $build 'installed-verification.json'
& (Join-Path $PSScriptRoot 'verify-installer.ps1') -Installer $installer -Payload $package -Version $version -Report $installedReport
$installed = Get-Content -LiteralPath $installedReport -Raw | ConvertFrom-Json
$installerName = [IO.Path]::GetFileName($installer)
$reportName = 'installer-verification.json'
[ordered]@{
    schema = 1
    version = $version
    source_commit = $buildInfo.source_commit
    platform = 'windows-x64'
    asset = $installerName
    sha256 = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash.ToLowerInvariant()
    size = (Get-Item -LiteralPath $installer).Length
    inno_setup_version = $compilerVersion
    fixture_smoke_passed = (Get-Content -LiteralPath $fixtureReport -Raw | ConvertFrom-Json).passed
    installed_package = $installed
    uninstaller = 'Uninstall.exe launches the generated unins000.exe from the same installation'
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $dist $reportName) -Encoding utf8NoBOM

$newNames = @($installerName, $reportName)
$lines = @(Get-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') | Where-Object {
    $_.Trim() -and (($_ -split '  ', 2)[-1] -notin $newNames)
})
foreach ($name in $newNames) {
    $hash = (Get-FileHash -LiteralPath (Join-Path $dist $name) -Algorithm SHA256).Hash.ToLowerInvariant()
    $lines += "$hash  $name"
}
$lines | Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
Write-Host "Verified installer: $installerName"
