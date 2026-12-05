# input: An extracted Windows portable package and explicit current-user program/shortcut directories.
# output: Versioned verified files, managed current.json/MyPaste.lnk and install-result.json.
# pos: Current-user installation, entry rollback and ownership-limited uninstallation.
# update: When changing this script, update tools/windows/README.md and verify-install.ps1 contracts.
#requires -Version 7.0
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Rollback', 'Uninstall')][string]$Action = 'Install',
    [string]$PackageDirectory,
    [string]$InstallRoot = (Join-Path $env:LOCALAPPDATA 'Programs\MyPaste'),
    [string]$ShortcutDirectory = [Environment]::GetFolderPath('Desktop')
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$tool = 'MyPaste.Install'
$utf8 = [Text.UTF8Encoding]::new($false)

function Get-NormalPath([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { throw 'Paths cannot be empty.' }
    $windowsPath = $Path.Replace('/', '\')
    foreach ($prefix in @('\\?\', '\\.\', '\??\', '\\??\')) {
        if ($windowsPath.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) {
            throw 'Windows device and extended path namespaces are not supported.'
        }
    }
    return [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($Path))
}
$repoRoot = Get-NormalPath (Join-Path $PSScriptRoot '..\..')

function Test-SamePath([string]$Left, [string]$Right) {
    return [string]::Equals($Left, $Right, [StringComparison]::OrdinalIgnoreCase)
}

function Test-UnderPath([string]$Path, [string]$Parent) {
    return $Path.StartsWith($Parent + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)
}

function Get-Entry([string]$Path) {
    return Get-Item -LiteralPath $Path -Force -ErrorAction SilentlyContinue
}

function Assert-NoLinks([string]$Path) {
    $normalized = Get-NormalPath $Path
    for ($ancestor = $normalized; $ancestor; $ancestor = [IO.Path]::GetDirectoryName($ancestor)) {
        $entry = Get-Entry $ancestor
        if ($entry -and ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Linked paths are not allowed: $ancestor"
        }
        if ($entry -and -not (Test-SamePath $ancestor $normalized) -and -not $entry.PSIsContainer) {
            throw "A path ancestor is not a directory: $ancestor"
        }
    }
}

function Assert-DirectoryPath([string]$Path) {
    Assert-NoLinks $Path
    $entry = Get-Entry $Path
    if ($entry -and -not $entry.PSIsContainer) { throw "Expected a directory: $Path" }
}

function Assert-WritePath([string]$Path) {
    $normalized = Get-NormalPath $Path
    $shortcutTemporary = (Test-SamePath ([IO.Path]::GetDirectoryName($normalized)) $ShortcutDirectory) -and
        ([IO.Path]::GetFileName($normalized) -match '^\.mypaste-[0-9a-f]{32}\.tmp$')
    if (-not (Test-UnderPath $normalized $InstallRoot) -and
        -not (Test-SamePath $normalized $shortcutPath) -and -not $shortcutTemporary) {
        throw "Refusing an operation outside the configured management paths: $normalized"
    }
    Assert-NoLinks $normalized
    return $normalized
}

function Remove-SafeFile([string]$Path) {
    $target = Assert-WritePath $Path
    $entry = Get-Entry $target
    if (-not $entry) { return }
    if ($entry.PSIsContainer) { throw "Refusing to remove a directory as a file: $target" }
    [IO.File]::Delete($target)
}

function Write-AtomicBytes([string]$Path, [byte[]]$Bytes) {
    $target = Assert-WritePath $Path
    $directory = [IO.Path]::GetDirectoryName($target)
    Assert-DirectoryPath $directory
    if (-not [IO.Directory]::Exists($directory)) { throw "Missing destination directory: $directory" }
    $temporary = Join-Path $directory ('.mypaste-' + [Guid]::NewGuid().ToString('N') + '.tmp')
    try {
        $null = Assert-WritePath $temporary
        $stream = [IO.File]::Open($temporary, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try { $stream.Write($Bytes, 0, $Bytes.Length); $stream.Flush($true) } finally { $stream.Dispose() }
        $null = Assert-WritePath $target
        [IO.File]::Move($temporary, $target, $true)
    } finally {
        if (Get-Entry $temporary) { Remove-SafeFile $temporary }
    }
}

function Get-BytesHash([byte[]]$Bytes) {
    return [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Bytes))
}

function Get-PathHash([string]$Path) {
    Assert-NoLinks $Path
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}

function ConvertTo-Bytes($Value) {
    return ,$utf8.GetBytes(($Value | ConvertTo-Json -Depth 40))
}

function Write-Json([string]$Path, $Value) {
    Write-AtomicBytes $Path (ConvertTo-Bytes $Value)
}

function Get-Snapshot([string]$Path) {
    Assert-NoLinks $Path
    $entry = Get-Entry $Path
    if (-not $entry) { return @{ Exists = $false; Base64 = ''; Sha256 = $null } }
    if ($entry.PSIsContainer) { throw "Expected an entry file: $Path" }
    $bytes = [IO.File]::ReadAllBytes($Path)
    return @{ Exists = $true; Base64 = [Convert]::ToBase64String($bytes); Sha256 = Get-BytesHash $bytes }
}

function New-Snapshot([byte[]]$Bytes) {
    return @{ Exists = $true; Base64 = [Convert]::ToBase64String($Bytes); Sha256 = Get-BytesHash $Bytes }
}

function Get-SnapshotBytes($Snapshot) {
    if (-not $Snapshot.Contains('Exists') -or -not $Snapshot.Contains('Base64') -or -not $Snapshot.Contains('Sha256')) {
        throw 'Invalid entry snapshot.'
    }
    $bytes = [Convert]::FromBase64String([string]$Snapshot.Base64)
    if ($Snapshot.Exists) {
        if ((Get-BytesHash $bytes) -ne $Snapshot.Sha256) { throw 'Entry snapshot digest mismatch.' }
    } elseif ($bytes.Length -ne 0 -or $Snapshot.Sha256) { throw 'Invalid missing-entry snapshot.' }
    return ,$bytes
}

function Test-SnapshotEqual($Left, $Right) {
    return ($Left.Exists -eq $Right.Exists) -and ($Left.Sha256 -eq $Right.Sha256)
}

function Set-Snapshot([string]$Path, $Snapshot) {
    $bytes = Get-SnapshotBytes $Snapshot
    $actual = Get-Snapshot $Path
    if (Test-SnapshotEqual $actual $Snapshot) { return }
    if ($Snapshot.Exists) { Write-AtomicBytes $Path $bytes } else { Remove-SafeFile $Path }
}

function Get-RelativeTarget([string]$Parent, [string]$RelativePath) {
    if ([IO.Path]::IsPathRooted($RelativePath) -or $RelativePath.Contains(':')) { throw 'Invalid manifest path.' }
    $parts = $RelativePath -split '[\\/]'
    foreach ($part in $parts) {
        if (-not $part -or $part -in @('.', '..') -or $part.EndsWith('.') -or $part.EndsWith(' ')) {
            throw 'Invalid manifest path segment.'
        }
    }
    $target = Get-NormalPath (Join-Path $Parent $RelativePath)
    if (-not (Test-UnderPath $target $Parent)) { throw 'Manifest path escapes its version directory.' }
    return $target
}

function Get-Tree([string]$Root, [switch]$AllowLinks) {
    Assert-DirectoryPath $Root
    $pending = [Collections.Generic.Stack[string]]::new()
    $files = [Collections.Generic.List[object]]::new()
    $directories = [Collections.Generic.List[string]]::new()
    $links = [Collections.Generic.List[string]]::new()
    $pending.Push($Root)
    while ($pending.Count) {
        $directory = $pending.Pop()
        Assert-NoLinks $directory
        $directories.Add($directory)
        foreach ($entry in @(Get-ChildItem -LiteralPath $directory -Force)) {
            if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
                if (-not $AllowLinks) { throw "Package contains a linked path: $($entry.FullName)" }
                $links.Add($entry.FullName)
            } elseif ($entry.PSIsContainer) { $pending.Push($entry.FullName) }
            else { $files.Add($entry) }
        }
    }
    return @{ Files = $files.ToArray(); Directories = $directories.ToArray(); Links = $links.ToArray() }
}

function Assert-State($State) {
    if (-not $State.Current.Exists) { throw 'There is no previous installed entry to restore.' }
    $pointer = $utf8.GetString((Get-SnapshotBytes $State.Current)) | ConvertFrom-Json -AsHashtable
    $directory = Get-NormalPath ([string]$pointer.InstalledDirectory)
    $binary = Get-NormalPath ([string]$pointer.Binary)
    if (-not (Test-SamePath ([IO.Path]::GetDirectoryName($directory)) $versionsPath) -or
        -not (Test-SamePath $binary (Join-Path $directory 'MPaste.exe'))) {
        throw 'Current entry must refer to MPaste.exe in a direct versions subdirectory.'
    }
    Assert-DirectoryPath $directory
    if (-not [IO.File]::Exists($binary) -or (Get-PathHash $binary) -ne $pointer.BinarySha256) {
        throw 'Installed application digest does not match the saved entry.'
    }
    $null = Get-SnapshotBytes $State.Shortcut
    return $pointer
}

function Assert-Manager($Manager) {
    if ($Manager.SchemaVersion -ne 1 -or $Manager.Tool -ne $tool -or
        $Manager.InstallationId -notmatch '^[0-9a-f]{32}$' -or
        -not (Test-SamePath ([string]$Manager.InstallRoot) $InstallRoot) -or
        -not (Test-SamePath ([string]$Manager.ShortcutDirectory) $ShortcutDirectory)) {
        throw 'The installation management identity does not match these directories.'
    }
    foreach ($version in @($Manager.Versions)) {
        if ($version.Id -notmatch '^[0-9a-f]{32}$' -or
            -not (Test-SamePath ([IO.Path]::GetDirectoryName((Get-NormalPath $version.Directory))) $versionsPath)) {
            throw 'Invalid owned version directory.'
        }
    }
    foreach ($state in @($Manager.States)) {
        $null = Get-SnapshotBytes $state.Current
        $null = Get-SnapshotBytes $state.Shortcut
    }
    $null = Get-SnapshotBytes $Manager.Original.Current
    $null = Get-SnapshotBytes $Manager.Original.Shortcut
}

function Read-Manager {
    $snapshot = Get-Snapshot $managerPath
    if (-not $snapshot.Exists) { return $null }
    $manager = $utf8.GetString((Get-SnapshotBytes $snapshot)) | ConvertFrom-Json -AsHashtable
    Assert-Manager $manager
    return $manager
}

function Assert-Journal($Journal) {
    if ($Journal.SchemaVersion -ne 1 -or $Journal.Tool -ne $tool -or
        $Journal.InstallationId -notmatch '^[0-9a-f]{32}$' -or $Journal.Phase -notin @('Prepared', 'Committed') -or
        -not (Test-SamePath ([string]$Journal.InstallRoot) $InstallRoot) -or
        -not (Test-SamePath ([string]$Journal.ShortcutDirectory) $ShortcutDirectory)) { throw 'Invalid installation transaction.' }
    foreach ($side in @($Journal.Before, $Journal.After)) {
        foreach ($name in @('Current', 'Shortcut', 'Manager')) { $null = Get-SnapshotBytes $side[$name] }
        if ($side.Manager.Exists) {
            $savedManager = $utf8.GetString((Get-SnapshotBytes $side.Manager)) | ConvertFrom-Json -AsHashtable
            Assert-Manager $savedManager
            if ($savedManager.InstallationId -ne $Journal.InstallationId) { throw 'Transaction owner mismatch.' }
        }
    }
}

function Restore-Journal($Journal) {
    Assert-Journal $Journal
    $desired = $Journal.Before
    if ($Journal.Phase -eq 'Committed') { $desired = $Journal.After }
    $paths = @{ Current = $currentPath; Shortcut = $shortcutPath; Manager = $managerPath }
    # Never overwrite an entry changed independently after a transaction was interrupted.
    foreach ($name in @('Current', 'Shortcut', 'Manager')) {
        $actual = Get-Snapshot $paths[$name]
        if (-not (Test-SnapshotEqual $actual $Journal.Before[$name]) -and
            -not (Test-SnapshotEqual $actual $Journal.After[$name])) {
            throw "Transaction recovery found an independently modified $name entry."
        }
    }
    foreach ($name in @('Current', 'Shortcut', 'Manager')) { Set-Snapshot $paths[$name] $desired[$name] }
    Remove-SafeFile $transactionPath
}

function Invoke-EntryTransaction($Manager, $Current, $Shortcut) {
    $journal = @{
        SchemaVersion = 1; Tool = $tool; InstallationId = $Manager.InstallationId
        InstallRoot = $InstallRoot; ShortcutDirectory = $ShortcutDirectory; Phase = 'Prepared'
        Before = @{ Current = Get-Snapshot $currentPath; Shortcut = Get-Snapshot $shortcutPath; Manager = Get-Snapshot $managerPath }
        After = @{ Current = $Current; Shortcut = $Shortcut; Manager = New-Snapshot (ConvertTo-Bytes $Manager) }
    }
    Write-Json $transactionPath $journal
    try {
        Set-Snapshot $currentPath $journal.After.Current
        Set-Snapshot $shortcutPath $journal.After.Shortcut
        Set-Snapshot $managerPath $journal.After.Manager
        $journal.Phase = 'Committed'
        Write-Json $transactionPath $journal
    } catch {
        $failure = $_
        try {
            $journal.Phase = 'Prepared'
            Restore-Journal $journal
        } catch {
            throw "Entry switch failed: $($failure.Exception.Message) Recovery remains pending: $($_.Exception.Message)"
        }
        throw $failure
    }
    # A committed journal is safe to recover if interruption occurs before its removal.
    Remove-SafeFile $transactionPath
}

function Assert-OwnedEntries($Manager) {
    $state = @($Manager.States | Where-Object { $_.Id -eq $Manager.CurrentStateId })
    if ($state.Count -ne 1) { throw 'The managed current state is missing or ambiguous.' }
    if (-not (Test-SnapshotEqual (Get-Snapshot $currentPath) $state[0].Current) -or
        -not (Test-SnapshotEqual (Get-Snapshot $shortcutPath) $state[0].Shortcut)) {
        throw 'A managed entry was modified externally. Preserve it or use Uninstall before installing again.'
    }
    return $state[0]
}

function Get-PackageManifest {
    Assert-DirectoryPath $PackageDirectory
    if (-not [IO.Directory]::Exists($PackageDirectory)) { throw 'PackageDirectory does not exist.' }
    $tree = Get-Tree $PackageDirectory
    foreach ($relative in @('MPaste.exe', 'MPasteMcpBridge.exe', 'Qt6Core.dll', 'Qt6Gui.dll',
        'Qt6Widgets.dll', 'Qt6Network.dll', 'Qt6Qml.dll', 'Qt6Quick.dll', 'Qt6QuickControls2.dll',
        'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll', 'platforms\qwindows.dll',
        'platforms\qoffscreen.dll', 'translations\MPaste_zh_CN.qm', 'qt.conf', 'LICENSE', 'README.md', 'README.txt')) {
        $required = Get-RelativeTarget $PackageDirectory $relative
        if (-not [IO.File]::Exists($required) -or (Get-Item -LiteralPath $required).Length -eq 0) {
            throw "Missing or empty packaged file: $relative"
        }
    }
    foreach ($relative in @('imageformats', 'qml\QtQuick\Controls\Basic', 'qml\QtQuick\Layouts', 'qml\QtQuick\Effects')) {
        if (-not [IO.Directory]::Exists((Join-Path $PackageDirectory $relative))) { throw "Missing packaged directory: $relative" }
    }
    if (-not @($tree.Files | Where-Object { $_.Name -eq 'qmldir' -and (Test-UnderPath $_.FullName (Join-Path $PackageDirectory 'qml')) }).Count) {
        throw 'The package has no QML module descriptions.'
    }
    $manifest = [Collections.Generic.List[object]]::new()
    foreach ($file in @($tree.Files | Sort-Object FullName)) {
        $relative = [IO.Path]::GetRelativePath($PackageDirectory, $file.FullName)
        if ($relative -eq '.mypaste-version.json') { throw 'The package contains a reserved ownership marker.' }
        $null = Get-RelativeTarget $PackageDirectory $relative
        $manifest.Add(@{ RelativePath = $relative; Length = $file.Length; Sha256 = Get-PathHash $file.FullName })
    }
    return $manifest.ToArray()
}

function New-Version($Manager, [object[]]$Manifest) {
    $application = @($Manifest | Where-Object { $_.RelativePath -eq 'MPaste.exe' })[0]
    $packageDirectories = @((Get-Tree $PackageDirectory).Directories |
        Where-Object { -not (Test-SamePath $_ $PackageDirectory) } |
        ForEach-Object { [IO.Path]::GetRelativePath($PackageDirectory, $_) })
    $versionId = [Guid]::NewGuid().ToString('N')
    $name = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss') + '-' + $application.Sha256.Substring(0, 12).ToLowerInvariant() + '-' + $versionId
    $destination = Get-NormalPath (Join-Path $versionsPath $name)
    $null = Assert-WritePath $destination
    if (Get-Entry $destination) { throw 'A new version directory already exists.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $version = @{ Id = $versionId; Directory = $destination; MarkerSha256 = $null; Files = @($Manifest); Directories = $packageDirectories }
    # Persist ownership before copying. An interrupted copy remains recoverable by Uninstall.
    $marker = @{
        SchemaVersion = 1; Tool = $tool; InstallationId = $Manager.InstallationId
        VersionId = $versionId; Files = @($Manifest); Directories = $packageDirectories
    }
    $markerBytes = ConvertTo-Bytes $marker
    $version.MarkerSha256 = Get-BytesHash $markerBytes
    Write-AtomicBytes (Join-Path $destination '.mypaste-version.json') $markerBytes
    $Manager.Versions = @($Manager.Versions) + @($version)
    Write-Json $managerPath $Manager
    foreach ($relative in $packageDirectories) {
        $targetDirectory = Get-RelativeTarget $destination $relative
        $null = Assert-WritePath $targetDirectory
        $null = [IO.Directory]::CreateDirectory($targetDirectory)
    }
    foreach ($file in $Manifest) {
        $source = Get-RelativeTarget $PackageDirectory $file.RelativePath
        $target = Get-RelativeTarget $destination $file.RelativePath
        Assert-NoLinks $source
        $null = Assert-WritePath $target
        $parent = [IO.Path]::GetDirectoryName($target)
        Assert-DirectoryPath $parent
        $null = [IO.Directory]::CreateDirectory($parent)
        [IO.File]::Copy($source, $target, $false)
        Assert-NoLinks $target
        if ((Get-Item -LiteralPath $target).Length -ne $file.Length -or (Get-PathHash $target) -ne $file.Sha256) {
            throw "Copied package file failed verification: $($file.RelativePath)"
        }
    }
    $copied = Get-Tree $destination
    if ($copied.Files.Count -ne ($Manifest.Count + 1)) { throw 'The copied version contains unexpected files.' }
    return $version
}

function New-ShortcutSnapshot([string]$Binary, [string]$Directory) {
    $temporary = Join-Path $InstallRoot ('.mypaste-shortcut-' + [Guid]::NewGuid().ToString('N') + '.lnk')
    $shell = $null
    $shortcut = $null
    try {
        $null = Assert-WritePath $temporary
        $shell = New-Object -ComObject WScript.Shell
        $shortcut = $shell.CreateShortcut($temporary)
        $shortcut.TargetPath = $Binary
        $shortcut.Arguments = '--ui=quick --show'
        $shortcut.WorkingDirectory = $Directory
        $shortcut.IconLocation = $Binary + ',0'
        $shortcut.Save()
        return Get-Snapshot $temporary
    } finally {
        if ($shortcut) { $null = [Runtime.InteropServices.Marshal]::FinalReleaseComObject($shortcut) }
        if ($shell) { $null = [Runtime.InteropServices.Marshal]::FinalReleaseComObject($shell) }
        if (Get-Entry $temporary) { Remove-SafeFile $temporary }
    }
}

function Assert-VersionsNotInUse($Manager) {
    $directories = @($Manager.Versions | ForEach-Object { Get-NormalPath $_.Directory })
    foreach ($process in @(Get-Process)) {
        try { $executable = $process.Path } catch { continue }
        if (-not $executable) { continue }
        foreach ($directory in $directories) {
            if (Test-UnderPath $executable $directory) { throw "An owned version is running (PID $($process.Id)). Exit it normally before uninstalling." }
        }
    }
    foreach ($directory in $directories) {
        try { Assert-DirectoryPath $directory } catch { continue }
        foreach ($name in @('MPaste.exe', 'MPasteMcpBridge.exe')) {
            $binary = Join-Path $directory $name
            if (-not [IO.File]::Exists($binary)) { continue }
            try { Assert-NoLinks $binary } catch { continue }
            try {
                $handle = [IO.File]::Open($binary, [IO.FileMode]::Open, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
                $handle.Dispose()
            } catch { throw "An owned application file is in use or cannot be safely removed: $binary" }
        }
    }
}

function Get-VersionOwnership($Manager, $Version, [string]$Marker) {
    Assert-NoLinks $Marker
    $markerBytes = [IO.File]::ReadAllBytes($Marker)
    if ((Get-BytesHash $markerBytes) -ne $Version.MarkerSha256) { throw 'Version marker digest mismatch.' }
    $record = $utf8.GetString($markerBytes) | ConvertFrom-Json -AsHashtable
    if ($record.SchemaVersion -ne 1 -or $record.Tool -ne $tool -or
        $record.InstallationId -ne $Manager.InstallationId -or $record.VersionId -ne $Version.Id) {
        throw 'Version marker identity mismatch.'
    }
    $files = [Collections.Generic.Dictionary[string, object]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($file in @($Version.Files)) {
        $target = Get-RelativeTarget $Version.Directory $file.RelativePath
        if ($file.Length -lt 0 -or $file.Sha256 -notmatch '^[0-9A-Fa-f]{64}$' -or -not $files.TryAdd($target, $file)) {
            throw 'Invalid management file manifest.'
        }
    }
    $markerFiles = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($file in @($record.Files)) {
        $target = Get-RelativeTarget $Version.Directory $file.RelativePath
        if (-not $markerFiles.Add($target) -or -not $files.ContainsKey($target)) { throw 'Version file manifests differ.' }
        $expected = $files[$target]
        if ($file.Length -ne $expected.Length -or $file.Sha256 -ne $expected.Sha256) { throw 'Version file manifests differ.' }
    }
    if ($files.Count -ne $markerFiles.Count) { throw 'Version file manifests differ.' }

    $ownedDirectories = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $null = $ownedDirectories.Add($Version.Directory)
    if ($Version.Contains('Directories') -ne $record.Contains('Directories')) { throw 'Version directory manifests differ.' }
    if ($Version.Contains('Directories')) {
        $expectedDirectories = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        foreach ($relative in @($Version.Directories)) {
            $target = Get-RelativeTarget $Version.Directory $relative
            if (-not $expectedDirectories.Add($target)) { throw 'Invalid management directory manifest.' }
        }
        $markerDirectories = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        foreach ($relative in @($record.Directories)) {
            $target = Get-RelativeTarget $Version.Directory $relative
            if (-not $markerDirectories.Add($target) -or -not $expectedDirectories.Contains($target)) {
                throw 'Version directory manifests differ.'
            }
        }
        if ($expectedDirectories.Count -ne $markerDirectories.Count) { throw 'Version directory manifests differ.' }
        foreach ($directory in $expectedDirectories) { $null = $ownedDirectories.Add($directory) }
    } else {
        # Older records prove ownership only for directories needed by their recorded files.
        foreach ($filePath in $files.Keys) {
            for ($parent = [IO.Path]::GetDirectoryName($filePath); (Test-UnderPath $parent $Version.Directory); $parent = [IO.Path]::GetDirectoryName($parent)) {
                $null = $ownedDirectories.Add($parent)
            }
        }
    }
    return @{ Directories = $ownedDirectories }
}

function Remove-OwnedVersions($Manager, $Preserved) {
    foreach ($version in @($Manager.Versions)) {
        $directory = Get-NormalPath $version.Directory
        if (-not (Get-Entry $directory)) { continue }
        try {
            Assert-DirectoryPath $directory
            $marker = Join-Path $directory '.mypaste-version.json'
            $ownership = Get-VersionOwnership $Manager $version $marker
        } catch {
            $null = $Preserved.Add($directory)
            continue
        }
        $known = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        $null = $known.Add($marker)
        foreach ($file in @($version.Files)) {
            $target = Get-RelativeTarget $directory $file.RelativePath
            $null = $known.Add($target)
            if (-not (Get-Entry $target)) { continue }
            try {
                $null = Assert-WritePath $target
                $entry = Get-Item -LiteralPath $target -Force
                if ($entry.PSIsContainer -or $entry.Length -ne $file.Length -or (Get-PathHash $target) -ne $file.Sha256) {
                    $null = $Preserved.Add($target)
                    continue
                }
                Remove-SafeFile $target
            } catch { $null = $Preserved.Add($target) }
        }
        $tree = Get-Tree $directory -AllowLinks
        foreach ($link in $tree.Links) { $null = $Preserved.Add($link) }
        foreach ($file in $tree.Files) {
            if (-not $known.Contains($file.FullName)) { $null = $Preserved.Add($file.FullName) }
        }
        $unownedDirectories = @($tree.Directories | Where-Object { -not $ownership.Directories.Contains($_) })
        foreach ($unownedDirectory in $unownedDirectories) { $null = $Preserved.Add($unownedDirectory) }
        if ($tree.Files.Count -eq 1 -and $tree.Files[0].FullName -eq $marker -and
            $tree.Links.Count -eq 0 -and $unownedDirectories.Count -eq 0) {
            Remove-SafeFile $marker
        }
        foreach ($emptyCandidate in @($tree.Directories | Sort-Object Length -Descending)) {
            if (-not $ownership.Directories.Contains($emptyCandidate)) { continue }
            $target = Assert-WritePath $emptyCandidate
            if (@(Get-ChildItem -LiteralPath $target -Force).Count -eq 0) { [IO.Directory]::Delete($target, $false) }
        }
    }
}

if (-not $IsWindows) { throw 'Current-user installation requires Windows and PowerShell 7.' }
$InstallRoot = Get-NormalPath $InstallRoot
$ShortcutDirectory = Get-NormalPath $ShortcutDirectory
foreach ($directory in @($InstallRoot, $ShortcutDirectory)) {
    if ((Test-SamePath $directory ([IO.Path]::GetPathRoot($directory))) -or (Test-SamePath $directory $repoRoot)) {
        throw 'Program and shortcut directories cannot be a volume root or the source checkout root.'
    }
    Assert-DirectoryPath $directory
}
if ((Test-SamePath $InstallRoot $ShortcutDirectory) -or (Test-UnderPath $InstallRoot $ShortcutDirectory) -or
    (Test-UnderPath $ShortcutDirectory $InstallRoot)) { throw 'InstallRoot and ShortcutDirectory must not contain one another.' }
if ($Action -eq 'Install') {
    if (-not $PSBoundParameters.ContainsKey('PackageDirectory')) { throw 'Install requires an explicit PackageDirectory.' }
    $PackageDirectory = Get-NormalPath $PackageDirectory
    if ((Test-SamePath $PackageDirectory $repoRoot) -or (Test-SamePath $PackageDirectory ([IO.Path]::GetPathRoot($PackageDirectory)))) {
        throw 'PackageDirectory cannot be a source checkout root or volume root.'
    }
    Assert-DirectoryPath $PackageDirectory
    foreach ($directory in @($InstallRoot, $ShortcutDirectory)) {
        if ((Test-SamePath $PackageDirectory $directory) -or (Test-UnderPath $PackageDirectory $directory) -or
            (Test-UnderPath $directory $PackageDirectory)) { throw 'Package, program and shortcut directories must not overlap.' }
    }
}
$versionsPath = Join-Path $InstallRoot 'versions'
$currentPath = Join-Path $InstallRoot 'current.json'
$managerPath = Join-Path $InstallRoot '.mypaste-install.json'
$transactionPath = Join-Path $InstallRoot '.mypaste-transaction.json'
$shortcutPath = Join-Path $ShortcutDirectory 'MyPaste.lnk'
$resultPath = Join-Path $InstallRoot 'install-result.json'
$lockPath = Join-Path $InstallRoot '.mypaste-install.lock'
$lock = $null
$result = [ordered]@{
    Action = $Action; Status = 'running'; InstalledDirectory = $null; Binary = $null; BinarySha256 = $null
    RequiresRestart = $false; PreservedPaths = @(); passed = $false; DesktopAcceptance = 'not_run'; Error = $null
}
try {
    Assert-DirectoryPath $InstallRoot
    $null = [IO.Directory]::CreateDirectory($InstallRoot)
    $null = Assert-WritePath $lockPath
    try { $lock = [IO.File]::Open($lockPath, [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None) }
    catch { throw 'Another installer invocation holds the installation lock, or the lock cannot be opened.' }
    Write-Json $resultPath $result
    Assert-DirectoryPath $versionsPath
    $null = [IO.Directory]::CreateDirectory($versionsPath)
    Assert-DirectoryPath $ShortcutDirectory
    $null = [IO.Directory]::CreateDirectory($ShortcutDirectory)
    if (Get-Entry $transactionPath) {
        Assert-NoLinks $transactionPath
        $journal = [IO.File]::ReadAllText($transactionPath) | ConvertFrom-Json -AsHashtable
        Restore-Journal $journal
    }
    $manager = Read-Manager
    if ($Action -eq 'Install') {
        $manifest = @(Get-PackageManifest)
        $oldState = @{ Id = 'original'; PreviousStateId = $null; Current = Get-Snapshot $currentPath; Shortcut = Get-Snapshot $shortcutPath }
        if ($manager -and $manager.Status -eq 'installed') {
            $oldState = Assert-OwnedEntries $manager
            $null = Assert-State $oldState
        } else {
            if ($oldState.Current.Exists) { $null = Assert-State $oldState }
            if (-not $manager) {
                $manager = @{
                    SchemaVersion = 1; Tool = $tool; InstallationId = [Guid]::NewGuid().ToString('N')
                    InstallRoot = $InstallRoot; ShortcutDirectory = $ShortcutDirectory; Versions = @()
                    States = @(); CurrentStateId = $null; Status = 'prepared'; Original = $oldState
                }
            }
            $manager.Original = $oldState
            $manager.States = @($oldState)
            $manager.CurrentStateId = $null
            $manager.Status = 'prepared'
        }
        $version = New-Version $manager $manifest
        $binary = Join-Path $version.Directory 'MPaste.exe'
        $stateId = [Guid]::NewGuid().ToString('N')
        $pointer = @{
            SchemaVersion = 1; Tool = $tool; InstallationId = $manager.InstallationId; StateId = $stateId
            PreviousStateId = $oldState.Id; Status = 'installed'; InstalledDirectory = $version.Directory
            Binary = $binary; BinarySha256 = Get-PathHash $binary; Ui = 'quick'
            Arguments = @('--ui=quick', '--show'); Shortcuts = @($shortcutPath)
        }
        $newState = @{
            Id = $stateId; PreviousStateId = $oldState.Id
            Current = New-Snapshot (ConvertTo-Bytes $pointer)
            Shortcut = New-ShortcutSnapshot $binary $version.Directory
        }
        if (-not (Test-SnapshotEqual (Get-Snapshot $currentPath) $oldState.Current) -or
            -not (Test-SnapshotEqual (Get-Snapshot $shortcutPath) $oldState.Shortcut)) {
            throw 'An entry changed while the package was being copied. The new version was not activated.'
        }
        $manager.States = @($manager.States) + @($newState)
        $manager.CurrentStateId = $stateId
        $manager.Status = 'installed'
        Invoke-EntryTransaction $manager $newState.Current $newState.Shortcut
        $result.Status = 'installed'
        $result.InstalledDirectory = $pointer.InstalledDirectory
        $result.Binary = $pointer.Binary
        $result.BinarySha256 = $pointer.BinarySha256
        $result.RequiresRestart = $true
    } elseif ($Action -eq 'Rollback') {
        if (-not $manager -or $manager.Status -ne 'installed') { throw 'There is no managed installation to roll back.' }
        $active = Assert-OwnedEntries $manager
        $previous = @($manager.States | Where-Object { $_.Id -eq $active.PreviousStateId })
        if ($previous.Count -ne 1) { throw 'There is no saved previous state.' }
        $pointer = Assert-State $previous[0]
        $manager.CurrentStateId = $previous[0].Id
        Invoke-EntryTransaction $manager $previous[0].Current $previous[0].Shortcut
        $result.Status = 'rolled_back'
        $result.InstalledDirectory = $pointer.InstalledDirectory
        $result.Binary = $pointer.Binary
        $result.BinarySha256 = $pointer.BinarySha256
        $result.RequiresRestart = $true
    } else {
        if (-not $manager) { throw 'This root has no installation ownership record.' }
        Assert-VersionsNotInUse $manager
        $preserved = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        if ($manager.Status -eq 'installed') {
            $active = @($manager.States | Where-Object { $_.Id -eq $manager.CurrentStateId })
            if ($active.Count -ne 1) { throw 'The managed current state is missing or ambiguous.' }
            $nextCurrent = Get-Snapshot $currentPath
            $nextShortcut = Get-Snapshot $shortcutPath
            if (Test-SnapshotEqual $nextCurrent $active[0].Current) {
                if ($manager.Original.Current.Exists) { $null = Assert-State $manager.Original }
                $nextCurrent = $manager.Original.Current
            } else { $null = $preserved.Add($currentPath) }
            if (Test-SnapshotEqual $nextShortcut $active[0].Shortcut) { $nextShortcut = $manager.Original.Shortcut }
            else { $null = $preserved.Add($shortcutPath) }
            $manager.Status = 'uninstalling'
            Invoke-EntryTransaction $manager $nextCurrent $nextShortcut
        }
        Remove-OwnedVersions $manager $preserved
        $ownedDirectories = @($manager.Versions | ForEach-Object { $_.Directory })
        foreach ($entry in @(Get-ChildItem -LiteralPath $versionsPath -Force)) {
            if ($entry.FullName -notin $ownedDirectories) { $null = $preserved.Add($entry.FullName) }
        }
        foreach ($entry in @(Get-ChildItem -LiteralPath $InstallRoot -Force)) {
            if ($entry.Name -notin @('versions', 'current.json', '.mypaste-install.json', '.mypaste-install.lock', 'install-result.json')) {
                $null = $preserved.Add($entry.FullName)
            }
        }
        $manager.Status = 'uninstalled'
        Write-Json $managerPath $manager
        $result.Status = 'uninstalled'
        $result.PreservedPaths = @($preserved | Sort-Object)
    }
    $result.passed = $true
    Write-Json $resultPath $result
} catch {
    $result.Status = 'failed'
    $result.passed = $false
    $result.Error = $_.Exception.Message
    if ($lock) {
        try { Write-Json $resultPath $result } catch { Write-Warning "Cannot write failed installation result: $($_.Exception.Message)" }
    }
    throw
} finally {
    if ($lock) { $lock.Dispose() }
}
$result | ConvertTo-Json -Depth 8
