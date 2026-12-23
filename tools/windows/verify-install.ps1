# input: The repository's install.ps1, a legacy package and a clipboard-only package of synthetic bytes.
# output: Per-case pass/fail/skip output and summary.json in a new repository-local build directory.
# pos: One bounded Windows installer contract run, without starting an application or changing daily data.
# update: Keep the installer CLI and its verification notes in tools/windows/README.md synchronized.
#requires -Version 7.0
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$installer = Join-Path $PSScriptRoot 'install.ps1'
$buildParent = Join-Path $repoRoot 'build'
$testRoot = Join-Path $buildParent ('p15b-contract-' + [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N'))
if (-not $IsWindows) { throw 'Installer contracts require Windows and PowerShell 7.' }
if (-not (Test-Path -LiteralPath $installer -PathType Leaf)) { throw "Installer is missing: $installer" }
for ($ancestor = $testRoot; $ancestor; $ancestor = [IO.Path]::GetDirectoryName($ancestor)) {
    if (Test-Path -LiteralPath $ancestor) {
        $entry = Get-Item -LiteralPath $ancestor -Force
        if (-not $entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "The test directory has a file or reparse point ancestor: $ancestor"
        }
    }
}
if (-not $testRoot.StartsWith($buildParent + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'The new test directory must stay inside the repository build directory.'
}
if (Test-Path -LiteralPath $testRoot) { throw 'Installer contracts require a unique new test directory.' }
[IO.Directory]::CreateDirectory($testRoot) | Out-Null
$summaryPath = Join-Path $testRoot 'summary.json'
$script:cases = [Collections.Generic.List[object]]::new()
$script:shell = $null
$summary = [ordered]@{
    SchemaVersion = 1
    Status = 'running'
    passed = $false
    StartedAt = [DateTimeOffset]::Now.ToString('o')
    CompletedAt = $null
    TestRoot = $testRoot
    Installer = $installer
    SyntheticExecutables = $true
    ApplicationExecutions = 0
    DesktopAcceptance = 'not_run'
    Counts = [ordered]@{ pass = 0; fail = 0; skip = 0 }
    Cases = @()
    Limitations = @(
        'Synthetic package bytes verify installer file and entry contracts. They do not verify PE loading, Qt deployment or native application behavior.'
        'A held executable file simulates Windows in-use deletion restrictions. No application process is started or stopped.'
        'Junction checks are skipped only when the current Windows account or volume cannot create a junction.'
    )
    Error = $null
}

function Write-Summary {
    $summary.Cases = @($script:cases.ToArray())
    foreach ($status in @('pass', 'fail', 'skip')) {
        $summary.Counts[$status] = @($script:cases | Where-Object Status -eq $status).Count
    }
    $summary | ConvertTo-Json -Depth 20 | Set-Content -LiteralPath $summaryPath -Encoding utf8
}

function Assert-Contract([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw $Message }
}

function Invoke-Case([string]$Name, [scriptblock]$Body) {
    $started = [DateTimeOffset]::Now
    try {
        & $Body | Out-Null
        $script:cases.Add([ordered]@{ Name = $Name; Status = 'pass'; Detail = $null; DurationMs = [long]([DateTimeOffset]::Now - $started).TotalMilliseconds })
        Write-Host "[pass] $Name"
        Write-Summary
        return $true
    } catch {
        $script:cases.Add([ordered]@{ Name = $Name; Status = 'fail'; Detail = $_.Exception.Message; DurationMs = [long]([DateTimeOffset]::Now - $started).TotalMilliseconds })
        Write-Host "[fail] $Name -- $($_.Exception.Message)"
        Write-Summary
        return $false
    }
}

function Add-Skip([string]$Name, [string]$Reason) {
    $script:cases.Add([ordered]@{ Name = $Name; Status = 'skip'; Detail = $Reason; DurationMs = 0 })
    Write-Host "[skip] $Name -- $Reason"
    Write-Summary
}

function Write-Bytes([string]$Path, [byte[]]$Bytes) {
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Path)) | Out-Null
    [IO.File]::WriteAllBytes($Path, $Bytes)
}

function Write-Synthetic([string]$Path, [string]$Content) {
    Write-Bytes $Path ([Text.Encoding]::UTF8.GetBytes($Content))
}

function Get-Digest([string]$Path) {
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}

function Get-Snapshot([string]$Path) {
    if (-not [IO.File]::Exists($Path)) { return [ordered]@{ Exists = $false; Base64 = $null; Sha256 = $null } }
    $bytes = [IO.File]::ReadAllBytes($Path)
    return [ordered]@{ Exists = $true; Base64 = [Convert]::ToBase64String($bytes); Sha256 = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes)) }
}

function Assert-Snapshot([string]$Path, $Expected) {
    $actual = Get-Snapshot $Path
    Assert-Contract ($actual.Exists -eq $Expected.Exists) "Entry existence changed: $Path"
    Assert-Contract ($actual.Base64 -ceq $Expected.Base64) "Entry bytes changed: $Path"
}

function Get-TreeFiles([string]$Root) {
    return @(Get-ChildItem -LiteralPath $Root -File -Recurse -Force | Sort-Object FullName | ForEach-Object {
        [ordered]@{ RelativePath = [IO.Path]::GetRelativePath($Root, $_.FullName); Length = $_.Length; Sha256 = Get-Digest $_.FullName }
    })
}

function Assert-TreeFiles([string]$Root, $Expected) {
    $actual = @(Get-TreeFiles $Root)
    Assert-Contract ($actual.Count -eq $Expected.Count) "File count changed under $Root"
    for ($index = 0; $index -lt $Expected.Count; $index++) {
        Assert-Contract ($actual[$index].RelativePath -ceq $Expected[$index].RelativePath) "File names changed under $Root"
        Assert-Contract ($actual[$index].Length -eq $Expected[$index].Length -and $actual[$index].Sha256 -eq $Expected[$index].Sha256) "File bytes changed: $($Expected[$index].RelativePath)"
    }
}

function New-Package([string]$Root, [string]$Version) {
    $files = @(
        'MPaste.exe', 'Qt6Core.dll', 'Qt6Gui.dll',
        'Qt6Widgets.dll', 'Qt6Network.dll', 'Qt6Qml.dll', 'Qt6Quick.dll', 'Qt6QuickControls2.dll',
        'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll',
        'platforms\qwindows.dll', 'platforms\qoffscreen.dll', 'translations\MPaste_zh_CN.qm',
        'qt.conf', 'LICENSE', 'README.md', 'README.txt', 'imageformats\qjpeg.dll',
        'qml\QtQuick\qmldir', 'qml\QtQuick\Controls\Basic\qmldir',
        'qml\QtQuick\Layouts\qmldir', 'qml\QtQuick\Effects\qmldir'
    )
    foreach ($relative in $files) {
        # These are plain synthetic bytes, including the files carrying an .exe extension.
        Write-Synthetic (Join-Path $Root $relative) "P15b synthetic package $Version`r`n$relative`r`nNever execute this fixture.`r`n"
    }
}

function New-Link([string]$Path, [string]$Binary, [string]$Arguments, [string]$Description) {
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Path)) | Out-Null
    $link = $script:shell.CreateShortcut($Path)
    try {
        $link.TargetPath = $Binary
        $link.Arguments = $Arguments
        $link.WorkingDirectory = [IO.Path]::GetDirectoryName($Binary)
        $link.IconLocation = $Binary + ',0'
        $link.Description = $Description
        $link.Save()
    } finally {
        [Runtime.InteropServices.Marshal]::FinalReleaseComObject($link) | Out-Null
    }
}

function Invoke-Installer([hashtable]$Arguments, [switch]$ExpectFailure, [switch]$ConcurrentRejection) {
    $output = @()
    $failure = $null
    try { $output = @(& $installer @Arguments) } catch { $failure = $_.Exception.Message }
    $reportPath = Join-Path $Arguments.InstallRoot 'install-result.json'
    if ($ExpectFailure) {
        Assert-Contract ($null -ne $failure) "Installer unexpectedly accepted action $($Arguments.Action)"
        # A caller that never acquires the root lock must preserve the lock holder's result.
        if (-not $ConcurrentRejection -and [IO.File]::Exists($reportPath)) {
            $failureReport = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
            Assert-Contract ($failureReport.passed -eq $false) 'A failed invocation left a passing install-result.json.'
        }
        return $failure
    }
    if ($null -ne $failure) { throw "Installer action $($Arguments.Action) failed: $failure" }
    $text = ($output | ForEach-Object { [string]$_ }) -join [Environment]::NewLine
    $result = $text | ConvertFrom-Json
    Assert-Contract ($null -ne $result -and $result.passed -eq $true) 'Successful invocation did not return a passing JSON object.'
    Assert-Contract ($result.Action -eq $Arguments.Action) 'The result Action does not match the invocation.'
    Assert-Contract ($result.DesktopAcceptance -eq 'not_run') 'Installer output claimed desktop acceptance.'
    Assert-Contract ($result.PreservedPaths -is [array]) 'PreservedPaths must be a JSON array.'
    Assert-Contract ([IO.File]::Exists($reportPath)) 'Successful invocation did not save install-result.json.'
    $saved = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
    Assert-Contract ($saved.passed -eq $true -and $saved.Status -eq $result.Status) 'Saved result disagrees with successful stdout.'
    return $result
}

function Get-EntrySet([string]$Root, [string]$Shortcuts) {
    return [ordered]@{
        Current = Get-Snapshot (Join-Path $Root 'current.json')
        Shortcut = Get-Snapshot (Join-Path $Shortcuts 'MyPaste.lnk')
        Manager = Get-Snapshot (Join-Path $Root '.mypaste-install.json')
    }
}

function Write-RecoveryJournal([string]$Root, [string]$Shortcuts, [string]$Phase, $Before, $After) {
    $manager = [Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($After.Manager.Base64)) | ConvertFrom-Json
    $journal = [ordered]@{
        SchemaVersion = 1
        Tool = 'MyPaste.Install'
        InstallationId = $manager.InstallationId
        InstallRoot = $Root
        ShortcutDirectory = $Shortcuts
        Phase = $Phase
        Before = $Before
        After = $After
    }
    $journal | ConvertTo-Json -Depth 20 | Set-Content -LiteralPath (Join-Path $Root '.mypaste-transaction.json') -Encoding utf8
}

function Assert-Installed($Result, [string]$Package, [string]$InstallRoot, [string]$ShortcutDirectory, [string]$Status) {
    Assert-Contract ($Result.Status -eq $Status) "Unexpected successful result status: $($Result.Status)"
    Assert-Contract ($Result.RequiresRestart -eq $true) 'Entry activation must disclose that switching an already running instance requires a normal restart.'
    $current = Get-Content -LiteralPath (Join-Path $InstallRoot 'current.json') -Raw | ConvertFrom-Json
    $versionRoot = [IO.Path]::GetFullPath($current.InstalledDirectory)
    $versionsPrefix = (Join-Path $InstallRoot 'versions') + [IO.Path]::DirectorySeparatorChar
    Assert-Contract ($versionRoot.StartsWith($versionsPrefix, [StringComparison]::OrdinalIgnoreCase)) 'InstalledDirectory escapes the isolated versions directory.'
    $binary = Join-Path $versionRoot 'MPaste.exe'
    Assert-Contract ($current.Binary -eq $binary -and $Result.Binary -eq $binary) 'Current/result binary is inconsistent.'
    Assert-Contract ($Result.InstalledDirectory -eq $versionRoot) 'Result InstalledDirectory is inconsistent.'
    Assert-Contract ($current.BinarySha256 -eq (Get-Digest $binary) -and $Result.BinarySha256 -eq $current.BinarySha256) 'Current/result executable digest is inconsistent.'
    $sourceFiles = @(Get-TreeFiles $Package)
    $installedFiles = @(Get-TreeFiles $versionRoot | Where-Object RelativePath -ne '.mypaste-version.json')
    Assert-Contract ($installedFiles.Count -eq $sourceFiles.Count) 'Installed version does not contain exactly the source package files plus its ownership marker.'
    $marker = Get-Content -LiteralPath (Join-Path $versionRoot '.mypaste-version.json') -Raw | ConvertFrom-Json
    Assert-Contract ($marker.Tool -eq 'MyPaste.Install' -and $marker.InstallationId -eq $current.InstallationId) 'Version marker ownership is inconsistent.'
    Assert-Contract (@($marker.Files).Count -eq $sourceFiles.Count) 'Version manifest does not cover all source package files.'
    foreach ($expected in $sourceFiles) {
        $destination = Join-Path $versionRoot $expected.RelativePath
        Assert-Contract ([IO.File]::Exists($destination)) "Copied package file is missing: $($expected.RelativePath)"
        Assert-Contract ((Get-Item -LiteralPath $destination).Length -eq $expected.Length -and (Get-Digest $destination) -eq $expected.Sha256) "Copied package bytes differ: $($expected.RelativePath)"
        $record = @($marker.Files | Where-Object { $_.RelativePath.Replace('/', '\') -eq $expected.RelativePath.Replace('/', '\') })
        Assert-Contract ($record.Count -eq 1 -and $record[0].Length -eq $expected.Length -and $record[0].Sha256 -eq $expected.Sha256) "Version manifest bytes differ: $($expected.RelativePath)"
    }
    $link = $script:shell.CreateShortcut((Join-Path $ShortcutDirectory 'MyPaste.lnk'))
    try {
        Assert-Contract ($link.TargetPath -eq $binary) 'Shortcut TargetPath does not point directly to the installed executable.'
        Assert-Contract ($link.Arguments -ceq '--ui=quick --show') 'Shortcut Arguments differ.'
        Assert-Contract ($link.WorkingDirectory -eq $versionRoot) 'Shortcut WorkingDirectory differs.'
        Assert-Contract ($link.IconLocation -eq ($binary + ',0')) 'Shortcut IconLocation differs.'
    } finally {
        [Runtime.InteropServices.Marshal]::FinalReleaseComObject($link) | Out-Null
    }
    Assert-Contract ($current.Ui -eq 'quick' -and ($current.Arguments -join ' ') -ceq '--ui=quick --show') 'Managed current entry did not select Quick.'
    Assert-Contract (@($current.Shortcuts).Count -eq 1 -and $current.Shortcuts[0] -eq (Join-Path $ShortcutDirectory 'MyPaste.lnk')) 'Managed current entry contains an unexpected shortcut path.'
    return $versionRoot
}

function Assert-Preserved($Result, [string]$Path) {
    Assert-Contract (@($Result.PreservedPaths | Where-Object { $_ -eq $Path }).Count -gt 0) "PreservedPaths omitted $Path"
}

Write-Summary
try {
    $packageA = Join-Path $testRoot 'packages\A'
    $packageB = Join-Path $testRoot 'packages\B'
    New-Package $packageA 'A'
    Write-Synthetic (Join-Path $packageA 'MPasteMcpBridge.exe') 'Legacy helper fixture. Never execute.'
    New-Package $packageB 'B'
    $packageABaseline = @(Get-TreeFiles $packageA)
    $packageBBaseline = @(Get-TreeFiles $packageB)
    $scenario = Join-Path $testRoot 'legacy-upgrade'
    $installRoot = Join-Path $scenario 'install'
    $shortcutRoot = Join-Path $scenario 'shortcuts'
    $currentPath = Join-Path $installRoot 'current.json'
    $linkPath = Join-Path $shortcutRoot 'MyPaste.lnk'
    $legacyRoot = Join-Path $installRoot 'versions\legacy-unowned'
    $legacyBinary = Join-Path $legacyRoot 'MPaste.exe'
    $foreignLink = Join-Path $scenario 'foreign-shortcuts\MyPaste.lnk'
    $dataRoot = Join-Path $scenario 'independent-data'
    $rootNote = Join-Path $installRoot 'owner-note.txt'
    $script:shell = New-Object -ComObject WScript.Shell
    Write-Synthetic $legacyBinary 'P15b legacy executable bytes. Never execute.'
    Write-Synthetic (Join-Path $legacyRoot 'legacy-owned-by-user.txt') 'Preserve the unowned legacy version.'
    Write-Synthetic $foreignLink 'Unmanaged shortcut bytes named by historical JSON.'
    Write-Synthetic $rootNote 'Ordinary existing installation root contents belong to the user.'
    foreach ($relative in @('history\sample.mpaste', 'settings.json', 'credentials.dat', 'models\synthetic.gguf')) {
        Write-Synthetic (Join-Path $dataRoot $relative) "P15b synthetic independent data $relative"
    }
    New-Link $linkPath $legacyBinary '--ui=widgets' 'P15b legacy shortcut'
    # Whitespace and old probe fields deliberately make byte-for-byte restoration observable.
    $legacyJson = [ordered]@{
        InstalledDirectory = $legacyRoot
        Binary = $legacyBinary
        BinarySha256 = Get-Digest $legacyBinary
        Ui = 'widgets'
        Arguments = @('--ui=widgets')
        Shortcuts = @($linkPath, $foreignLink)
        probe = [ordered]@{ passed = $true; note = 'historical record only' }
    } | ConvertTo-Json -Depth 5
    Write-Synthetic $currentPath ("`r`n" + $legacyJson + "`r`n  `r`n")
    $oldCurrent = Get-Snapshot $currentPath
    $oldLink = Get-Snapshot $linkPath
    $foreignBaseline = Get-Snapshot $foreignLink
    $rootNoteBaseline = Get-Snapshot $rootNote
    $legacyBaseline = @(Get-TreeFiles $legacyRoot)
    $dataBaseline = @(Get-TreeFiles $dataRoot)
    $installArgs = @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot }

    $null = Invoke-Case 'reject incomplete package without changing existing entries' {
        $requiredFile = Join-Path $packageA 'platforms\qwindows.dll'
        $originalBytes = [IO.File]::ReadAllBytes($requiredFile)
        [IO.File]::Delete($requiredFile)
        try {
            Invoke-Installer $installArgs -ExpectFailure | Out-Null
            Assert-Snapshot $currentPath $oldCurrent
            Assert-Snapshot $linkPath $oldLink
        } finally { Write-Bytes $requiredFile $originalBytes }
    }
    $null = Invoke-Case 'reject unreadable source before activation' {
        $handle = [IO.File]::Open((Join-Path $packageA 'MPaste.exe'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::None)
        try {
            Invoke-Installer $installArgs -ExpectFailure | Out-Null
            Assert-Snapshot $currentPath $oldCurrent
            Assert-Snapshot $linkPath $oldLink
        } finally { $handle.Dispose() }
    }
    $null = Invoke-Case 'reject package and install path overlap' {
        Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $packageA; ShortcutDirectory = $shortcutRoot } -ExpectFailure | Out-Null
        Assert-TreeFiles $packageA $packageABaseline
        Assert-Snapshot $currentPath $oldCurrent
    }
    $null = Invoke-Case 'reject shortcut and package path overlap' {
        Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $installRoot; ShortcutDirectory = (Join-Path $packageA 'shortcuts') } -ExpectFailure | Out-Null
        Assert-TreeFiles $packageA $packageABaseline
        Assert-Snapshot $linkPath $oldLink
    }
    $null = Invoke-Case 'reject shortcut and install path overlap' {
        Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $installRoot; ShortcutDirectory = (Join-Path $installRoot 'shortcuts') } -ExpectFailure | Out-Null
        Assert-Snapshot $currentPath $oldCurrent
        Assert-Snapshot $linkPath $oldLink
    }
    $null = Invoke-Case 'reject Install without explicit package directory' {
        Invoke-Installer @{ Action = 'Install'; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot } -ExpectFailure | Out-Null
        Assert-Snapshot $currentPath $oldCurrent
        Assert-Snapshot $linkPath $oldLink
    }
    foreach ($namespace in @(
        @{ Name = 'extended'; Prefix = '\\?\' }
        @{ Name = 'device'; Prefix = '\\.\' }
    )) {
        foreach ($parameter in @('PackageDirectory', 'InstallRoot', 'ShortcutDirectory')) {
            $null = Invoke-Case "reject $($namespace.Name) namespace in $parameter using an isolated path alias" {
                $namespaceRoot = Join-Path $testRoot ("namespace-$($namespace.Name)-$parameter")
                $root = Join-Path $namespaceRoot 'install'
                $shortcuts = Join-Path $namespaceRoot 'shortcuts'
                Write-Synthetic (Join-Path $root 'root-note.txt') 'Only this new synthetic root may be addressed by its namespace alias.'
                Write-Synthetic (Join-Path $shortcuts 'shortcut-note.txt') 'No entry should be created by a rejected namespace path.'
                $before = @(Get-TreeFiles $namespaceRoot)
                $arguments = @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts }
                $ordinaryPath = $arguments[$parameter]
                Assert-Contract ($ordinaryPath.StartsWith($testRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) 'Namespace alias must refer only to this new synthetic test root.'
                $arguments[$parameter] = $namespace.Prefix + $ordinaryPath
                Invoke-Installer $arguments -ExpectFailure | Out-Null
                Assert-TreeFiles $namespaceRoot $before
                Assert-TreeFiles $packageA $packageABaseline
            }
        }
    }
    $null = Invoke-Case 'reject concurrent root lock without changing entries' {
        $resultBefore = Get-Snapshot (Join-Path $installRoot 'install-result.json')
        $handle = [IO.File]::Open((Join-Path $installRoot '.mypaste-install.lock'), [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
        try {
            $message = Invoke-Installer $installArgs -ExpectFailure -ConcurrentRejection
            Assert-Contract ($message -match 'lock') 'Concurrent invocation did not identify its root lock rejection.'
            Assert-Snapshot $currentPath $oldCurrent
            Assert-Snapshot $linkPath $oldLink
            Assert-Snapshot (Join-Path $installRoot 'install-result.json') $resultBefore
        } finally { $handle.Dispose() }
    }

    $junctionTarget = Join-Path $testRoot 'junction-target'
    [IO.Directory]::CreateDirectory($junctionTarget) | Out-Null
    Write-Synthetic (Join-Path $junctionTarget 'sentinel.txt') 'Junction target must remain intact.'
    $junctionBaseline = @(Get-TreeFiles $junctionTarget)
    foreach ($kind in @('package', 'ancestor')) {
        $junction = if ($kind -eq 'package') { Join-Path $packageA 'linked-directory' } else { Join-Path $testRoot 'linked-install-ancestor' }
        $junctionCreated = $false
        try {
            try {
                New-Item -ItemType Junction -Path $junction -Target $junctionTarget -ErrorAction Stop | Out-Null
                $junctionCreated = $true
            } catch { Add-Skip "reject $kind reparse point" ("Junction creation unavailable: " + $_.Exception.Message) }
            if ($junctionCreated) {
                $null = Invoke-Case "reject $kind reparse point" {
                    $arguments = if ($kind -eq 'package') { $installArgs } else { @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = (Join-Path $junction 'install'); ShortcutDirectory = $shortcutRoot } }
                    Invoke-Installer $arguments -ExpectFailure | Out-Null
                    Assert-Snapshot $currentPath $oldCurrent
                    Assert-Snapshot $linkPath $oldLink
                    Assert-TreeFiles $junctionTarget $junctionBaseline
                }
            }
        } finally {
            # Delete the synthetic junction itself, without traversing or recursively deleting its target.
            if ($junctionCreated) { [IO.Directory]::Delete($junction, $false) }
        }
    }

    $script:versionA = $null
    $script:versionB = $null
    $installedA = Invoke-Case 'install A into existing root and verify every copied file and shortcut property' {
        $result = Invoke-Installer $installArgs
        $script:versionA = Assert-Installed $result $packageA $installRoot $shortcutRoot 'installed'
        Assert-TreeFiles $legacyRoot $legacyBaseline
        Assert-TreeFiles $dataRoot $dataBaseline
        Assert-Snapshot $foreignLink $foreignBaseline
        Assert-Snapshot $rootNote $rootNoteBaseline
    }
    $upgradedB = $false
    if ($installedA) {
        $upgradedB = Invoke-Case 'upgrade to separate B version and retain A and unowned legacy bytes' {
            $result = Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageB; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot }
            $script:versionB = Assert-Installed $result $packageB $installRoot $shortcutRoot 'installed'
            Assert-Contract ($script:versionA -ne $script:versionB) 'Upgrade reused the active version directory.'
            Assert-Contract ((Get-Digest (Join-Path $script:versionA 'MPaste.exe')) -eq (Get-Digest (Join-Path $packageA 'MPaste.exe'))) 'Upgrade changed retained A bytes.'
            Assert-TreeFiles $legacyRoot $legacyBaseline
        }
    } else { Add-Skip 'upgrade B' 'Initial A installation failed.' }
    $rolledA = $false
    if ($upgradedB) {
        $null = Invoke-Case 'clipboard-only upgrade retains locked legacy helper and both entry points' {
            Assert-Contract (-not [IO.File]::Exists((Join-Path $script:versionB 'MPasteMcpBridge.exe'))) 'New version inherited a legacy helper.'
            $beforeCurrent = Get-Snapshot $currentPath
            $beforeLink = Get-Snapshot $linkPath
            $handle = [IO.File]::Open((Join-Path $script:versionA 'MPasteMcpBridge.exe'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::None)
            try {
                Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot } -ExpectFailure | Out-Null
                Assert-Snapshot $currentPath $beforeCurrent
                Assert-Snapshot $linkPath $beforeLink
            } finally { $handle.Dispose() }
            Assert-TreeFiles $packageA $packageABaseline
        }
        $null = Invoke-Case 'rollback rejects a changed predecessor executable before switching entries' {
            $predecessor = Join-Path $script:versionA 'MPaste.exe'
            $originalBytes = [IO.File]::ReadAllBytes($predecessor)
            $beforeCurrent = Get-Snapshot $currentPath
            $beforeLink = Get-Snapshot $linkPath
            Write-Synthetic $predecessor 'Changed predecessor bytes must fail the saved digest.'
            try {
                Invoke-Installer @{ Action = 'Rollback'; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot } -ExpectFailure | Out-Null
                Assert-Snapshot $currentPath $beforeCurrent
                Assert-Snapshot $linkPath $beforeLink
            } finally { Write-Bytes $predecessor $originalBytes }
        }
        $rolledA = Invoke-Case 'rollback B to A with complete package and shortcut verification' {
            $result = Invoke-Installer @{ Action = 'Rollback'; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot }
            $directory = Assert-Installed $result $packageA $installRoot $shortcutRoot 'rolled_back'
            Assert-Contract ($directory -eq $script:versionA) 'Rollback did not select retained A.'
        }
    } else { Add-Skip 'rollback B to A' 'B upgrade failed or was skipped.' }

    $retryReady = $false
    if ($rolledA) {
        $compensated = Invoke-Case 'locked shortcut rejects activation and compensation restores exact entry bytes' {
            $beforeCurrent = Get-Snapshot $currentPath
            $beforeLink = Get-Snapshot $linkPath
            $handle = [IO.File]::Open($linkPath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
            try {
                Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageB; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot } -ExpectFailure | Out-Null
                Assert-Snapshot $currentPath $beforeCurrent
                Assert-Snapshot $linkPath $beforeLink
            } finally { $handle.Dispose() }
        }
        if ($compensated) {
            $retryReady = Invoke-Case 'retry after releasing shortcut lock recovers and activates B' {
                $result = Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageB; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot }
                $script:versionB = Assert-Installed $result $packageB $installRoot $shortcutRoot 'installed'
                Assert-Contract (-not [IO.File]::Exists((Join-Path $installRoot '.mypaste-transaction.json'))) 'Completed retry retained an unfinished transaction.'
            }
        } else { Add-Skip 'retry after releasing shortcut lock' 'Compensation contract failed.' }
    } else { Add-Skip 'activation compensation and retry' 'Rollback to A failed or was skipped.' }

    if ($retryReady) {
        $null = Invoke-Case 'in-use owned executable rejects uninstall before entry or file removal' {
            $beforeCurrent = Get-Snapshot $currentPath
            $beforeLink = Get-Snapshot $linkPath
            $beforeVersion = @(Get-TreeFiles $script:versionB)
            $handle = [IO.File]::Open((Join-Path $script:versionB 'MPaste.exe'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
            try {
                Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot } -ExpectFailure | Out-Null
                Assert-Snapshot $currentPath $beforeCurrent
                Assert-Snapshot $linkPath $beforeLink
                Assert-TreeFiles $script:versionB $beforeVersion
            } finally { $handle.Dispose() }
        }
        $null = Invoke-Case 'uninstall preserves modified and added files and restores original legacy entries byte for byte' {
            $modifiedPath = Join-Path $script:versionB 'translations\MPaste_zh_CN.qm'
            $addedPath = Join-Path $script:versionB 'user-added.txt'
            Write-Synthetic $modifiedPath 'User-modified synthetic translation bytes.'
            Write-Synthetic $addedPath 'User-added content must survive uninstall.'
            $modifiedSnapshot = Get-Snapshot $modifiedPath
            $addedSnapshot = Get-Snapshot $addedPath
            $linkedPath = Join-Path $script:versionB 'user-linked-directory'
            $linked = $false
            try {
                New-Item -ItemType Junction -Path $linkedPath -Target $junctionTarget -ErrorAction Stop | Out-Null
                $linked = $true
            } catch { Add-Skip 'preserve linked path during uninstall' ("Junction creation unavailable: " + $_.Exception.Message) }
            $result = Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $installRoot; ShortcutDirectory = $shortcutRoot }
            Assert-Contract ($result.Status -eq 'uninstalled') 'Uninstall result status differs.'
            Assert-Snapshot $currentPath $oldCurrent
            Assert-Snapshot $linkPath $oldLink
            Assert-Snapshot $modifiedPath $modifiedSnapshot
            Assert-Snapshot $addedPath $addedSnapshot
            Assert-Preserved $result $modifiedPath
            Assert-Preserved $result $addedPath
            Assert-Preserved $result $legacyRoot
            Assert-Preserved $result $rootNote
            if ($linked) {
                Assert-Contract ([bool]((Get-Item -LiteralPath $linkedPath -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) 'Uninstall removed or traversed the user-added junction.'
                Assert-Preserved $result $linkedPath
                Assert-TreeFiles $junctionTarget $junctionBaseline
            }
            Assert-Contract (-not [IO.File]::Exists((Join-Path $script:versionA 'MPaste.exe'))) 'Verified owned A executable survived uninstall.'
            Assert-Contract (-not [IO.File]::Exists((Join-Path $script:versionB 'MPaste.exe'))) 'Verified owned B executable survived uninstall.'
            Assert-TreeFiles $legacyRoot $legacyBaseline
            Assert-TreeFiles $dataRoot $dataBaseline
            Assert-Snapshot $foreignLink $foreignBaseline
            Assert-Snapshot $rootNote $rootNoteBaseline
        }
    } else { Add-Skip 'owned file uninstall and legacy restoration' 'The successful B retry prerequisite failed or was skipped.' }

    $null = Invoke-Case 'rollback can restore the original no-schema legacy state' {
        $root = Join-Path $testRoot 'legacy-rollback\install'
        $shortcuts = Join-Path $testRoot 'legacy-rollback\shortcuts'
        $oldVersion = Join-Path $root 'versions\old'
        $oldBinary = Join-Path $oldVersion 'MPaste.exe'
        Write-Synthetic $oldBinary 'Separate legacy rollback executable bytes. Never execute.'
        $oldEntry = Join-Path $root 'current.json'
        $oldShortcut = Join-Path $shortcuts 'MyPaste.lnk'
        New-Link $oldShortcut $oldBinary '--ui=widgets' 'Original schema-free legacy entry'
        $document = [ordered]@{ InstalledDirectory = $oldVersion; Binary = $oldBinary; BinarySha256 = Get-Digest $oldBinary; Ui = 'widgets'; Arguments = @('--ui=widgets'); Shortcuts = @($oldShortcut); probe = 'historical' }
        Write-Synthetic $oldEntry (" `r`n" + ($document | ConvertTo-Json -Depth 5) + "`r`n")
        $originalCurrent = Get-Snapshot $oldEntry
        $originalShortcut = Get-Snapshot $oldShortcut
        Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts } | Out-Null
        $result = Invoke-Installer @{ Action = 'Rollback'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        Assert-Contract ($result.Status -eq 'rolled_back' -and $result.Binary -eq $oldBinary) 'Rollback failed to return to the original legacy binary.'
        Assert-Snapshot $oldEntry $originalCurrent
        Assert-Snapshot $oldShortcut $originalShortcut
    }

    $null = Invoke-Case 'uninstall preserves externally changed current entry and shortcut' {
        $root = Join-Path $testRoot 'external-entries\install'
        $shortcuts = Join-Path $testRoot 'external-entries\shortcuts'
        Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts } | Out-Null
        $entry = Join-Path $root 'current.json'
        $shortcut = Join-Path $shortcuts 'MyPaste.lnk'
        $current = Get-Content -LiteralPath $entry -Raw | ConvertFrom-Json
        $current | Add-Member -NotePropertyName UserComment -NotePropertyValue 'External synthetic edit'
        $current | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath $entry -Encoding utf8
        New-Link $shortcut $current.Binary '--ui=quick --show' 'External synthetic shortcut edit'
        $entrySnapshot = Get-Snapshot $entry
        $shortcutSnapshot = Get-Snapshot $shortcut
        $result = Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        Assert-Snapshot $entry $entrySnapshot
        Assert-Snapshot $shortcut $shortcutSnapshot
        Assert-Preserved $result $entry
        Assert-Preserved $result $shortcut
    }

    $null = Invoke-Case 'tampered ownership marker preserves its version files' {
        $root = Join-Path $testRoot 'tampered-manifest\install'
        $shortcuts = Join-Path $testRoot 'tampered-manifest\shortcuts'
        $installed = Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        $versionRoot = $installed.InstalledDirectory
        $markerPath = Join-Path $versionRoot '.mypaste-version.json'
        [IO.File]::AppendAllText($markerPath, "`r`n ")
        $before = @(Get-TreeFiles $versionRoot)
        $result = Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        Assert-TreeFiles $versionRoot $before
        Assert-Contract (@($result.PreservedPaths | Where-Object { $_ -eq $versionRoot -or $_.StartsWith($versionRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) }).Count -gt 0) 'Tampered manifest preservation was not reported.'
    }

    $null = Invoke-Case 'manager-only file manifest addition preserves and reports the entire version' {
        $root = Join-Path $testRoot 'manager-only-file-addition\install'
        $shortcuts = Join-Path $testRoot 'manager-only-file-addition\shortcuts'
        $installed = Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        $versionRoot = $installed.InstalledDirectory
        $markerPath = Join-Path $versionRoot '.mypaste-version.json'
        $markerBefore = Get-Snapshot $markerPath
        $addedPath = Join-Path $versionRoot 'user-added-manager-forgery.txt'
        Write-Synthetic $addedPath 'This real user-added file is absent from the unchanged version marker.'
        $managerPath = Join-Path $root '.mypaste-install.json'
        $manager = Get-Content -LiteralPath $managerPath -Raw | ConvertFrom-Json -AsHashtable
        $versions = @($manager.Versions | Where-Object { $_.Directory -eq $versionRoot })
        Assert-Contract ($versions.Count -eq 1) 'The installed version has no unique manager record to modify.'
        $versions[0].Files = @($versions[0].Files) + @([ordered]@{
            RelativePath = [IO.Path]::GetRelativePath($versionRoot, $addedPath)
            Length = (Get-Item -LiteralPath $addedPath).Length
            Sha256 = Get-Digest $addedPath
        })
        $manager | ConvertTo-Json -Depth 40 | Set-Content -LiteralPath $managerPath -Encoding utf8
        Assert-Snapshot $markerPath $markerBefore
        $before = @(Get-TreeFiles $versionRoot)
        $result = Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        Assert-Contract ($result.Status -eq 'uninstalled') 'Manifest mismatch did not complete a preserving uninstall.'
        Assert-TreeFiles $versionRoot $before
        Assert-Snapshot $markerPath $markerBefore
        Assert-Preserved $result $versionRoot
    }

    $null = Invoke-Case 'user-added empty directory survives uninstall and is reported' {
        $root = Join-Path $testRoot 'new-empty-directory\install'
        $shortcuts = Join-Path $testRoot 'new-empty-directory\shortcuts'
        $installed = Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        $emptyDirectory = Join-Path $installed.InstalledDirectory 'user-created-empty'
        [IO.Directory]::CreateDirectory($emptyDirectory) | Out-Null
        $result = Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        Assert-Contract ($result.Status -eq 'uninstalled') 'Uninstall failed for a version with a new empty directory.'
        Assert-Contract ([IO.Directory]::Exists($emptyDirectory)) 'Uninstall removed the user-added empty directory.'
        Assert-Contract (@(Get-ChildItem -LiteralPath $emptyDirectory -Force).Count -eq 0) 'The preserved user-added directory is no longer empty.'
        Assert-Preserved $result $emptyDirectory
    }

    $null = Invoke-Case 'legacy manifests without Directories remove proven owned content and preserve a new empty directory' {
        $root = Join-Path $testRoot 'legacy-directory-manifest\install'
        $shortcuts = Join-Path $testRoot 'legacy-directory-manifest\shortcuts'
        $installed = Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        $versionRoot = $installed.InstalledDirectory
        $markerPath = Join-Path $versionRoot '.mypaste-version.json'
        $managerPath = Join-Path $root '.mypaste-install.json'
        $marker = Get-Content -LiteralPath $markerPath -Raw | ConvertFrom-Json -AsHashtable
        $manager = Get-Content -LiteralPath $managerPath -Raw | ConvertFrom-Json -AsHashtable
        $versions = @($manager.Versions | Where-Object { $_.Directory -eq $versionRoot })
        Assert-Contract ($versions.Count -eq 1) 'The installed version has no unique manager record for the legacy fixture.'
        $marker.Remove('Directories') | Out-Null
        $versions[0].Remove('Directories') | Out-Null
        $marker | ConvertTo-Json -Depth 40 | Set-Content -LiteralPath $markerPath -Encoding utf8
        $versions[0].MarkerSha256 = Get-Digest $markerPath
        $manager | ConvertTo-Json -Depth 40 | Set-Content -LiteralPath $managerPath -Encoding utf8
        $emptyDirectory = Join-Path $versionRoot 'user-created-empty'
        [IO.Directory]::CreateDirectory($emptyDirectory) | Out-Null
        $result = Invoke-Installer @{ Action = 'Uninstall'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
        Assert-Contract ($result.Status -eq 'uninstalled') 'The valid legacy manifest did not uninstall.'
        Assert-Contract (-not [IO.File]::Exists((Join-Path $versionRoot 'MPaste.exe'))) 'Legacy-compatible uninstall retained a verified owned executable.'
        foreach ($relative in @('platforms', 'translations', 'imageformats', 'qml')) {
            Assert-Contract (-not [IO.Directory]::Exists((Join-Path $versionRoot $relative))) "Legacy-compatible uninstall retained a proven owned ancestor directory: $relative"
        }
        Assert-Contract ([IO.Directory]::Exists($emptyDirectory)) 'Legacy-compatible uninstall removed the new empty directory.'
        Assert-Contract (@(Get-ChildItem -LiteralPath $emptyDirectory -Force).Count -eq 0) 'The preserved legacy-fixture directory is no longer empty.'
        Assert-Preserved $result $emptyDirectory
    }

    foreach ($phase in @('Prepared', 'Committed')) {
        $null = Invoke-Case "recover $phase journal from mixed entry snapshots on the next operation" {
            $root = Join-Path $testRoot ("recovery-$phase\install")
            $shortcuts = Join-Path $testRoot ("recovery-$phase\shortcuts")
            Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageA; InstallRoot = $root; ShortcutDirectory = $shortcuts } | Out-Null
            $before = Get-EntrySet $root $shortcuts
            Invoke-Installer @{ Action = 'Install'; PackageDirectory = $packageB; InstallRoot = $root; ShortcutDirectory = $shortcuts } | Out-Null
            $after = Get-EntrySet $root $shortcuts
            # Construct an interrupted multi-file switch from authentic snapshots. No public fault flag is added.
            Write-Bytes (Join-Path $shortcuts 'MyPaste.lnk') ([Convert]::FromBase64String($before.Shortcut.Base64))
            Write-RecoveryJournal $root $shortcuts $phase $before $after
            if ($phase -eq 'Prepared') {
                # Restoring A leaves no earlier installed entry in this initially empty root.
                Invoke-Installer @{ Action = 'Rollback'; InstallRoot = $root; ShortcutDirectory = $shortcuts } -ExpectFailure | Out-Null
                Assert-Snapshot (Join-Path $root 'current.json') $before.Current
                Assert-Snapshot (Join-Path $shortcuts 'MyPaste.lnk') $before.Shortcut
                Assert-Snapshot (Join-Path $root '.mypaste-install.json') $before.Manager
            } else {
                # Committed recovery selects B, allowing the requested rollback to restore A.
                $result = Invoke-Installer @{ Action = 'Rollback'; InstallRoot = $root; ShortcutDirectory = $shortcuts }
                Assert-Installed $result $packageA $root $shortcuts 'rolled_back' | Out-Null
            }
            Assert-Contract (-not [IO.File]::Exists((Join-Path $root '.mypaste-transaction.json'))) 'Recovered journal was not removed.'
        }
    }

    $null = Invoke-Case 'all synthetic source packages and independent baseline data remain intact' {
        Assert-TreeFiles $packageA $packageABaseline
        Assert-TreeFiles $packageB $packageBBaseline
        Assert-TreeFiles $legacyRoot $legacyBaseline
        Assert-TreeFiles $dataRoot $dataBaseline
        Assert-Snapshot $foreignLink $foreignBaseline
        Assert-Snapshot $rootNote $rootNoteBaseline
    }
    $summary.Status = if ($summary.Counts.fail -eq 0) { 'completed' } else { 'failed' }
    $summary.passed = $summary.Counts.fail -eq 0
} catch {
    $summary.Status = 'failed'
    $summary.Error = $_.Exception.Message
    $summary.passed = $false
} finally {
    if ($null -ne $script:shell) { [Runtime.InteropServices.Marshal]::FinalReleaseComObject($script:shell) | Out-Null }
    $summary.CompletedAt = [DateTimeOffset]::Now.ToString('o')
    Write-Summary
    Write-Host "Summary: $summaryPath"
    Write-Host "pass=$($summary.Counts.pass) fail=$($summary.Counts.fail) skip=$($summary.Counts.skip)"
}
if (-not $summary.passed) { throw "Installer contracts failed. Inspect $summaryPath" }
