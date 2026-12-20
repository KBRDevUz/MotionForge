param(
    [Parameter(Mandatory)][string] $Installer,
    [Parameter(Mandatory)][string] $Payload,
    [Parameter(Mandatory)][string] $Version,
    [Parameter(Mandatory)][string] $Report
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (-not $IsWindows) { throw 'Installer smoke tests require Windows PowerShell 7' }
if ($Version -notmatch '^\d+\.\d+\.\d+(?:-[0-9A-Za-z]+(?:\.[0-9A-Za-z]+)*)?$') { throw 'Invalid test version' }
$Installer = [IO.Path]::GetFullPath($Installer)
$Payload = [IO.Path]::GetFullPath($Payload)
$Report = [IO.Path]::GetFullPath($Report)
$versionKey = $Version.Replace('-', '.')
$installId = "MotionForge"
$progId = "MotionForge.File"
$uninstallKey = "Software\Microsoft\Windows\CurrentVersion\Uninstall\${installId}_is1"
$classes = 'Software\Classes'
$extensions = @('.miproject', '.mproj', '.miobject', '.mani', '.mimodel', '.bbmodel', '.obj', '.glb', '.prisma', '.proj', '.pobject', '.pclip')

function Invoke-Program {
    param([string] $File, [string[]] $Arguments, [int] $Timeout = 120000)
    $process = [Diagnostics.Process]::new()
    try {
        $process.StartInfo.FileName = $File
        $process.StartInfo.UseShellExecute = $false
        $process.StartInfo.WorkingDirectory = [IO.Path]::GetDirectoryName($File)
        foreach ($argument in $Arguments) { $process.StartInfo.ArgumentList.Add($argument) }
        if (-not $process.Start()) { throw "Could not start $File" }
        if (-not $process.WaitForExit($Timeout)) {
            $process.Kill($true)
            throw "Timed out: $File"
        }
        return $process.ExitCode
    }
    finally { $process.Dispose() }
}

function Registry-State {
    param([string] $Subkey)
    $key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($Subkey)
    if ($null -eq $key) { return '{}' }
    try {
        $values = [ordered]@{}
        foreach ($name in ($key.GetValueNames() | Sort-Object)) {
            $values[$name] = [ordered]@{ kind = $key.GetValueKind($name).ToString(); value = $key.GetValue($name) }
        }
        return $values | ConvertTo-Json -Depth 10 -Compress
    }
    finally { $key.Dispose() }
}

function Registry-Exists {
    param([string] $Subkey)
    $key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($Subkey)
    if ($null -eq $key) { return $false }
    $key.Dispose()
    return $true
}

foreach ($key in @($uninstallKey, "$classes\$progId", "Software\MotionForge\Installations\Current")) {
    if (Registry-Exists $key) { throw "Test refuses to alter an existing installation or registration: $key" }
}
$before = @{}
foreach ($extension in $extensions + @('.zip', '.json', '.mfplugin', '.mfsettings', '.mfrequest')) {
    $before[$extension] = Registry-State "$classes\$extension"
    $before["$extension/openwith"] = Registry-State "$classes\$extension\OpenWithProgids"
}

$testId = [Guid]::NewGuid().ToString('N')
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ("motionforge-installer-test-" + $testId)
New-Item -ItemType Directory -Path $testRoot | Out-Null
# Inno's clone may still be finishing its log after the original uninstaller EXE disappears
$logDirectory = [IO.Path]::GetDirectoryName($Report)
New-Item -ItemType Directory -Path $logDirectory -Force | Out-Null
$occupiedLog = Join-Path $logDirectory "installer-$testId-occupied.log"
$installLog = Join-Path $logDirectory "installer-$testId-install.log"
$uninstallLog = Join-Path $logDirectory "installer-$testId-uninstall.log"
$target = Join-Path $testRoot 'installed'
$occupied = Join-Path $testRoot 'occupied'
New-Item -ItemType Directory -Path $occupied | Out-Null
Set-Content -LiteralPath (Join-Path $occupied 'keep.txt') -Value 'Original data must remain' -Encoding utf8NoBOM
$occupiedHash = (Get-FileHash -LiteralPath (Join-Path $occupied 'keep.txt')).Hash
$validated = $false

try {
    $code = Invoke-Program $Installer @('/SP-', '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/DIR=$occupied", '/TASKS=', "/LOG=$occupiedLog")
    if ($code -eq 0 -or (Get-FileHash -LiteralPath (Join-Path $occupied 'keep.txt')).Hash -ne $occupiedHash -or
        (Test-Path -LiteralPath (Join-Path $occupied 'MotionForge.exe'))) {
        throw 'Setup did not safely refuse the occupied destination'
    }
    $code = Invoke-Program $Installer @('/SP-', '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/DIR=$target", '/TASKS=nativefiles,prismafiles,blockbenchfiles,meshfiles', "/LOG=$installLog")
    if ($code -ne 0) { throw "Installer returned exit code $code" }
    $payloadPrefix = $Payload.TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar
    $verifiedFiles = 0
    foreach ($file in (Get-ChildItem -LiteralPath $Payload -Recurse -File)) {
        $relative = $file.FullName.Substring($payloadPrefix.Length)
        $installed = Join-Path $target $relative
        if (-not (Test-Path -LiteralPath $installed -PathType Leaf) -or
            (Get-FileHash -LiteralPath $installed).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash) {
            throw "Installed payload differs: $relative"
        }
        $verifiedFiles++
    }
    foreach ($file in @('MotionForge.exe', 'Uninstall.exe', 'unins000.exe', 'unins000.dat')) {
        if (-not (Test-Path -LiteralPath (Join-Path $target $file) -PathType Leaf)) { throw "Missing installed file: $file" }
    }
    $commandKey = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey("$classes\$progId\shell\open\command")
    try {
        $expectedCommand = '"' + (Join-Path $target 'MotionForge.exe') + '" --open "%1"'
        if ($null -eq $commandKey -or $commandKey.GetValue('') -ne $expectedCommand) { throw 'Shell-open command quoting is incorrect' }
    }
    finally { if ($null -ne $commandKey) { $commandKey.Dispose() } }
    foreach ($extension in $extensions) {
        $key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey("$classes\$extension\OpenWithProgids")
        try {
            if ($null -eq $key -or $progId -notin $key.GetValueNames()) { throw "Missing opt-in Open with entry: $extension" }
        }
        finally { if ($null -ne $key) { $key.Dispose() } }
    }
    foreach ($extension in $extensions + @('.zip', '.json', '.mfplugin', '.mfsettings', '.mfrequest')) {
        if ((Registry-State "$classes\$extension") -ne $before[$extension]) { throw "Setup changed an existing extension default: $extension" }
    }
    foreach ($extension in @('.zip', '.json', '.mfplugin', '.mfsettings', '.mfrequest')) {
        if ((Registry-State "$classes\$extension\OpenWithProgids") -ne $before["$extension/openwith"]) { throw "Setup registered an unrelated format: $extension" }
    }
    $preserved = @{}
    foreach ($folder in @('Data', 'Projects', 'Skins', 'Packs', 'Particles', 'Schematics')) {
        $sentinel = Join-Path $target "$folder\installer-test-user-data.txt"
        New-Item -ItemType Directory -Path ([IO.Path]::GetDirectoryName($sentinel)) -Force | Out-Null
        Set-Content -LiteralPath $sentinel -Value "User data in $folder" -Encoding utf8NoBOM
        $preserved[$sentinel] = (Get-FileHash -LiteralPath $sentinel).Hash
    }
    $external = Join-Path $testRoot 'external-recovery.miproject'
    Set-Content -LiteralPath $external -Value 'Recovery outside the installation' -Encoding utf8NoBOM
    $preserved[$external] = (Get-FileHash -LiteralPath $external).Hash
    # A modified bundled Data file must also survive, not only files created after installation
    # Do not confuse application-owned language and library files with user Data.
    $bundled = Get-ChildItem -LiteralPath (Join-Path $Payload 'Data') -Recurse -File |
        Where-Object { $_.FullName.Substring($payloadPrefix.Length) -notmatch '^Data\\(?:Languages\\english\.milanguage|Libraries\\[^\\]+\.dll)$' } |
        Select-Object -First 1
    if ($null -eq $bundled) { throw 'The payload has no user-preserved Data file to test' }
    $modified = Join-Path $target ($bundled.FullName.Substring($payloadPrefix.Length))
    Add-Content -LiteralPath $modified -Value 'User modification retained by uninstall' -Encoding utf8NoBOM
    $preserved[$modified] = (Get-FileHash -LiteralPath $modified).Hash

    # A repeated install must update runtime in place without overwriting modified data.
    $runtime = Join-Path $target 'MotionForge.exe'
    Add-Content -LiteralPath $runtime -Value 'Runtime must be replaced'
    $ownedHashes = @{}
    foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $Payload 'Data') -Recurse -File |
        Where-Object { $_.FullName.Substring($payloadPrefix.Length) -match '^Data\\(?:Languages\\english\.milanguage|Libraries\\[^\\]+\.dll)$' })) {
        $installed = Join-Path $target ($file.FullName.Substring($payloadPrefix.Length))
        $ownedHashes[$installed] = (Get-FileHash -LiteralPath $file.FullName).Hash
        Add-Content -LiteralPath $installed -Value 'Runtime-owned payload must be replaced'
    }
    # Simulate the retired application-owned file installed by an older release.
    Set-Content -LiteralPath (Join-Path $target 'MotionForgePluginHost.exe') -Value 'retired fixture' -Encoding utf8NoBOM
    $code = Invoke-Program $Installer @('/SP-', '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/DIR=$target", '/TASKS=nativefiles,prismafiles,blockbenchfiles,meshfiles', "/LOG=$installLog")
    if (Test-Path -LiteralPath (Join-Path $target 'MotionForgePluginHost.exe')) { throw 'Upgrade retained retired plugin host' }
    if ($code -ne 0 -or (Get-FileHash -LiteralPath $runtime).Hash -ne (Get-FileHash -LiteralPath (Join-Path $Payload 'MotionForge.exe')).Hash) { throw 'In-place upgrade did not replace runtime' }
    foreach ($path in $ownedHashes.Keys) {
        if ((Get-FileHash -LiteralPath $path).Hash -ne $ownedHashes[$path]) { throw "Upgrade did not refresh runtime-owned Data: $path" }
    }
    foreach ($path in $preserved.Keys) {
        if ((Get-FileHash -LiteralPath $path).Hash -ne $preserved[$path]) { throw "Upgrade overwrote user data: $path" }
    }
    $code = Invoke-Program (Join-Path $target 'Uninstall.exe') @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/LOG=$uninstallLog") 15000
    if ($code -ne 0) { throw "Uninstall.exe launcher returned exit code $code" }
    $deadline = [DateTime]::UtcNow.AddSeconds(90)
    do {
        $remaining = @('MotionForge.exe', 'Uninstall.exe', 'unins000.exe', 'unins000.dat') |
            Where-Object { Test-Path -LiteralPath (Join-Path $target $_) }
        if (@($remaining).Count -eq 0 -and -not (Registry-Exists $uninstallKey)) { break }
        Start-Sleep -Milliseconds 250
    } while ([DateTime]::UtcNow -lt $deadline)
    if (@($remaining).Count -ne 0 -or (Registry-Exists $uninstallKey)) { throw 'Generated uninstaller did not finish removing this version' }
    foreach ($path in $preserved.Keys) {
        if (-not (Test-Path -LiteralPath $path) -or (Get-FileHash -LiteralPath $path).Hash -ne $preserved[$path]) {
            throw "Uninstall changed user data: $path"
        }
    }
    foreach ($extension in $extensions + @('.zip', '.json', '.mfplugin', '.mfsettings', '.mfrequest')) {
        if ((Registry-State "$classes\$extension") -ne $before[$extension] -or
            (Registry-State "$classes\$extension\OpenWithProgids") -ne $before["$extension/openwith"]) {
            throw "Uninstall changed another association for $extension"
        }
    }
    if ((Registry-Exists "$classes\$progId") -or (Registry-Exists "Software\MotionForge\Installations\Current")) {
        throw 'Version-owned association entries were not removed'
    }
    [ordered]@{
        schema = 1
        version = $Version
        passed = $true
        payload_files_verified = $verifiedFiles
        occupied_destination_preserved = $true
        inplace_upgrade_verified = $true
        original_defaults_preserved = $true
        optional_extensions_verified = $extensions
        uninstall_launcher_verified = $true
        user_data_files_preserved = $preserved.Count
        validation_scope = 'Windows installation, registry and uninstall file-preservation smoke test; editor rendering and live import UI are separate tests'
    } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $Report -Encoding utf8NoBOM
    $validated = $true
    Write-Host "Installer/uninstaller smoke passed for $Version; verified $verifiedFiles payload files"
}
finally {
    # Keep failed cases for diagnosis; cleanup is restricted to this test's fresh GUID directory
    if ($validated) {
        Remove-Item -LiteralPath $testRoot -Recurse -Force
    } else {
        Write-Warning "Installer test failed; retained its isolated folder for diagnosis: $testRoot"
    }
}

