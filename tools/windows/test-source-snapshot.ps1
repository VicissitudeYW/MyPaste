# input: source-snapshot.ps1 and synthetic Git repositories created under a unique build/p15k directory.
# output: Eleven bounded contract groups, run.log, git.log and summary.json retained beside the fixtures.
# pos: Windows source capture and archive regression entry, with zero application executions.
# update: Keep source-snapshot.ps1's public functions and tools/windows/README.md synchronized.
#requires -Version 7.0
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$helperPath = Join-Path $PSScriptRoot 'source-snapshot.ps1'
$buildParent = Join-Path $repoRoot 'build\p15k'
$testRoot = Join-Path $buildParent ('checks-' + [Guid]::NewGuid().ToString('N'))
if (-not $IsWindows) { throw 'Source snapshot contracts require Windows and PowerShell 7.' }
if (-not (Test-Path -LiteralPath $helperPath -PathType Leaf)) { throw "Snapshot helper is missing: $helperPath" }
$gitPath = (Get-Command git -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
for ($ancestor = $testRoot; $ancestor; $ancestor = [IO.Path]::GetDirectoryName($ancestor)) {
    if (Test-Path -LiteralPath $ancestor) {
        $entry = Get-Item -LiteralPath $ancestor -Force
        if (-not $entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "The test directory has a file or reparse point ancestor: $ancestor"
        }
    }
}
if (-not $testRoot.StartsWith($buildParent + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'The new test directory must stay inside the repository build/p15k directory.'
}
if (Test-Path -LiteralPath $testRoot) { throw 'Source snapshot contracts require a unique new test directory.' }
[IO.Directory]::CreateDirectory($testRoot) | Out-Null
$summaryPath = Join-Path $testRoot 'summary.json'
$logPath = Join-Path $testRoot 'run.log'
$gitLogPath = Join-Path $testRoot 'git.log'
$script:cases = [Collections.Generic.List[object]]::new()
$script:assertionCount = 0
$script:captured = $null
$script:manifest = $null
$script:archive = $null
$summary = [ordered]@{
    schemaVersion = 1
    status = 'running'
    passed = $false
    startedAt = [DateTimeOffset]::Now.ToString('o')
    completedAt = $null
    testRoot = $testRoot
    helper = $helperPath
    helperSha256 = (Get-FileHash -LiteralPath $helperPath -Algorithm SHA256).Hash.ToLowerInvariant()
    applicationExecutions = 0
    counts = [ordered]@{ pass = 0; fail = 0; skip = 0 }
    assertionCount = 0
    cases = @()
    snapshot = $null
    archive = $null
    logPath = $logPath
    gitLogPath = $gitLogPath
    limitations = @(
        'All repositories, resource bytes and Git identities are synthetic and remain in this unique test directory.'
        'Directory-link rejection uses a junction and is skipped with its creation error when the current account or volume cannot create it.'
        'These checks cover source selection and byte binding. Release compilation and desktop acceptance have separate evidence.'
    )
    error = $null
}

function Write-CheckLine([string]$Text) {
    [IO.File]::AppendAllText($logPath, $Text + [Environment]::NewLine, [Text.UTF8Encoding]::new($false))
    Write-Host $Text
}

function Write-Summary {
    $summary.cases = @($script:cases.ToArray())
    $summary.assertionCount = $script:assertionCount
    foreach ($status in @('pass', 'fail', 'skip')) {
        $summary.counts[$status] = @($script:cases | Where-Object Status -eq $status).Count
    }
    $summary | ConvertTo-Json -Depth 25 | Set-Content -LiteralPath $summaryPath -Encoding utf8
}

function Assert-Contract([bool]$Condition, [string]$Message) {
    $script:assertionCount++
    if (-not $Condition) { throw $Message }
}

function Assert-Bytes([byte[]]$Actual, [byte[]]$Expected, [string]$Message) {
    Assert-Contract ([Convert]::ToBase64String($Actual) -ceq [Convert]::ToBase64String($Expected)) $Message
}

function Assert-Rejected([scriptblock]$Body, [string]$Pattern) {
    $rejection = $null
    try { & $Body | Out-Null } catch { $rejection = $_.Exception.Message }
    Assert-Contract (-not [string]::IsNullOrEmpty($rejection)) 'The invalid source operation was accepted.'
    Assert-Contract ($rejection -match $Pattern) "The operation failed for an unrelated reason: $rejection"
}

function Invoke-Case([string]$Name, [scriptblock]$Body) {
    $started = [DateTimeOffset]::Now
    $assertionsBefore = $script:assertionCount
    try {
        & $Body | Out-Null
        $status = 'pass'
        $detail = $null
    } catch {
        $status = 'fail'
        $detail = $_.Exception.Message
    }
    $script:cases.Add([ordered]@{
        name = $Name
        status = $status
        detail = $detail
        assertions = $script:assertionCount - $assertionsBefore
        durationMs = [long]([DateTimeOffset]::Now - $started).TotalMilliseconds
    })
    Write-CheckLine "[$status] $Name$(if ($detail) { ' -- ' + $detail })"
    Write-Summary
    return $status -eq 'pass'
}

function Add-Skip([string]$Name, [string]$Reason) {
    $script:cases.Add([ordered]@{ name = $Name; status = 'skip'; detail = $Reason; assertions = 0; durationMs = 0 })
    Write-CheckLine "[skip] $Name -- $Reason"
    Write-Summary
}

function Write-Synthetic([string]$Path, [string]$Content) {
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Path)) | Out-Null
    [IO.File]::WriteAllBytes($Path, [Text.Encoding]::UTF8.GetBytes($Content))
}

function Get-Digest([string]$Path) {
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
}

function Get-BytesDigest([byte[]]$Bytes) {
    $hasher = [Security.Cryptography.SHA256]::Create()
    try { return [Convert]::ToHexString($hasher.ComputeHash($Bytes)).ToLowerInvariant() }
    finally { $hasher.Dispose() }
}

function Invoke-FixtureGit([string]$Repository, [string[]]$Arguments) {
    $startInfo = [Diagnostics.ProcessStartInfo]::new()
    $startInfo.FileName = $gitPath
    $startInfo.UseShellExecute = $false
    $startInfo.CreateNoWindow = $true
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true
    foreach ($argument in @('-c', 'core.autocrlf=false', '-c', 'commit.gpgsign=false', '-c', 'core.fsmonitor=false', '-c', ('core.hooksPath=' + (Join-Path $Repository '.git\disabled-hooks')), '-C', $Repository) + $Arguments) {
        $startInfo.ArgumentList.Add($argument)
    }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $startInfo
    try {
        if (-not $process.Start()) { throw 'Synthetic Git process could not start.' }
        $stdoutTask = $process.StandardOutput.ReadToEndAsync()
        $stderrTask = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(30000)) {
            $process.Kill($true)
            throw 'Synthetic Git command exceeded 30 seconds.'
        }
        $stdout = $stdoutTask.GetAwaiter().GetResult()
        $stderr = $stderrTask.GetAwaiter().GetResult()
        $log = "git -C $Repository $($Arguments -join ' ')`nexitCode=$($process.ExitCode)`n$stdout$stderr`n"
        [IO.File]::AppendAllText($gitLogPath, $log, [Text.UTF8Encoding]::new($false))
        if ($process.ExitCode -ne 0) { throw "Synthetic Git command failed ($($process.ExitCode)): $stderr" }
        return $stdout.TrimEnd("`r", "`n")
    } finally { $process.Dispose() }
}

function New-FixtureRepository([string]$Name) {
    $root = Join-Path $testRoot ($Name + '\repository')
    [IO.Directory]::CreateDirectory($root) | Out-Null
    Invoke-FixtureGit $root @('init', '--quiet', '--template=') | Out-Null
    Invoke-FixtureGit $root @('config', '--local', 'user.name', 'MyPaste Synthetic Fixture') | Out-Null
    Invoke-FixtureGit $root @('config', '--local', 'user.email', 'snapshot-fixture@example.invalid') | Out-Null
    Write-Synthetic (Join-Path $root 'CMakeLists.txt') "cmake_minimum_required(VERSION 3.16)`nproject(MPasteFixture LANGUAGES CXX)`nadd_executable(MPaste main.cpp)`n"
    Write-Synthetic (Join-Path $root 'main.cpp') "int fixture_revision = 1;`r`n"
    Write-Synthetic (Join-Path $root 'LICENSE') "Synthetic fixture license bytes.`n"
    Invoke-FixtureGit $root @('add', '--all') | Out-Null
    Invoke-FixtureGit $root @('commit', '--quiet', '-m', 'Synthetic source baseline') | Out-Null
    return $root
}

function New-FixtureSnapshot([string]$Repository, [string]$Name) {
    $outer = Join-Path $testRoot $Name
    [IO.Directory]::CreateDirectory($outer) | Out-Null
    return New-MyPasteSourceSnapshot -RepositoryRoot $Repository -DestinationRoot (Join-Path $outer 'snapshot') -ManifestPath (Join-Path $outer 'source-files.json')
}

function Get-ManifestFile([string]$RelativePath) {
    $matches = @($script:captured.files | Where-Object path -CEQ $RelativePath)
    Assert-Contract ($matches.Count -eq 1) "Expected exactly one manifest entry for $RelativePath."
    return $matches[0]
}

function Read-ArchiveBytes($Entry) {
    $stream = $Entry.Open()
    $buffer = [IO.MemoryStream]::new()
    try { $stream.CopyTo($buffer); return ,$buffer.ToArray() }
    finally { $buffer.Dispose(); $stream.Dispose() }
}

try {
    . $helperPath
    Write-CheckLine "Source snapshot contracts use $testRoot"
    $repository = New-FixtureRepository 'baseline'
    Write-Synthetic (Join-Path $repository '.gitignore') "assets/ignored/`nresources/ignored/`nbuild/`n"
    Write-Synthetic (Join-Path $repository 'removed.cpp') "int deleted_source = 1;`n"
    Write-Synthetic (Join-Path $repository 'staged-removed.cpp') "int staged_deleted_source = 1;`n"
    Write-Synthetic (Join-Path $repository 'qml.qrc') '<RCC><qresource prefix="/"><file>assets/ignored/qrc.bin</file></qresource></RCC>'
    Write-Synthetic (Join-Path $repository 'MPaste.rc') '1 ICON "resources\ignored\app.ico"'
    $excluded = @(
        'Fixture TO DO list.csv', 'Discard TO DO list.csv',
        'tools/__pycache__/tracked.pyc', 'tools/__pycache__/untracked.pyc',
        '.vscode/settings.json', '.idea/workspace.xml', 'MPaste.pro.user',
        'build/CMakeCache.txt', 'build/generated.cpp', 'MPaste.exe'
    )
    foreach ($relative in @('Fixture TO DO list.csv', 'tools/__pycache__/tracked.pyc', '.vscode/settings.json', 'MPaste.pro.user')) {
        Write-Synthetic (Join-Path $repository $relative) "Synthetic excluded tracked file $relative`n"
    }
    Invoke-FixtureGit $repository @('add', '--all') | Out-Null
    Invoke-FixtureGit $repository @('commit', '--quiet', '-m', 'Synthetic tracked resources and exclusions') | Out-Null
    $fixtureHead = Invoke-FixtureGit $repository @('rev-parse', 'HEAD')
    Write-Synthetic (Join-Path $repository 'main.cpp') "int fixture_revision = 2; // staged bytes`r`n"
    Invoke-FixtureGit $repository @('add', 'main.cpp') | Out-Null
    $capturedMain = [Text.Encoding]::UTF8.GetBytes("int fixture_revision = 3; // current UTF-8 字节`r`n")
    [IO.File]::WriteAllBytes((Join-Path $repository 'main.cpp'), $capturedMain)
    Remove-Item -LiteralPath (Join-Path $repository 'removed.cpp')
    Invoke-FixtureGit $repository @('rm', '--quiet', '--', 'staged-removed.cpp') | Out-Null
    Write-Synthetic (Join-Path $repository 'widget/Untracked.cpp') "int untracked_source = 4;`r`n"
    Write-Synthetic (Join-Path $repository 'tools/windows/new-helper.ps1') "# synthetic Windows build helper`r`n"
    Write-Synthetic (Join-Path $repository 'assets/ignored/qrc.bin') "ignored QRC resource`0raw bytes`r`n"
    Write-Synthetic (Join-Path $repository 'resources/ignored/app.ico') "ignored RC resource`0raw bytes`r`n"
    foreach ($relative in @('Discard TO DO list.csv', 'tools/__pycache__/untracked.pyc', '.idea/workspace.xml', 'build/CMakeCache.txt', 'build/generated.cpp', 'MPaste.exe')) {
        Write-Synthetic (Join-Path $repository $relative) "Synthetic excluded untracked file $relative`n"
    }

    $created = Invoke-Case '01 dirty working-tree bytes and source identity' {
        $script:captured = New-FixtureSnapshot $repository 'captured'
        $script:manifest = Get-Content -LiteralPath $script:captured.manifestPath -Raw | ConvertFrom-Json -Depth 25
        Assert-Contract ($script:captured.head -ceq $fixtureHead) 'Snapshot HEAD differs from the fixture commit.'
        Assert-Contract ($script:captured.dirty -eq $true) 'Dirty source was reported as clean.'
        Assert-Contract ($script:manifest.schemaVersion -eq 1) 'Unexpected source manifest schema.'
        $entry = Get-ManifestFile 'main.cpp'
        Assert-Contract ($entry.origin -ceq 'tracked') 'Tracked dirty input lost its origin.'
        Assert-Contract ($entry.bytes -eq $capturedMain.Length) 'Captured byte length does not describe the working tree.'
        Assert-Contract ($entry.sha256 -ieq (Get-BytesDigest $capturedMain)) 'Captured digest does not describe the working tree.'
        Assert-Bytes ([IO.File]::ReadAllBytes((Join-Path $script:captured.root 'main.cpp'))) $capturedMain 'Snapshot used HEAD or staged bytes instead of current source bytes.'
        $summary.snapshot = [ordered]@{ root = $script:captured.root; manifestPath = $script:captured.manifestPath; head = $script:captured.head; dirty = $script:captured.dirty; fileCount = @($script:captured.files).Count }
    }
    if (-not $created) { throw 'The initial snapshot failed. Dependent assertions were not run.' }

    Invoke-Case '02 untracked C++ and Windows helper inputs' {
        foreach ($relative in @('widget/Untracked.cpp', 'tools/windows/new-helper.ps1')) {
            $entry = Get-ManifestFile $relative
            Assert-Contract ($entry.origin -ceq 'untracked') "Untracked build input lost its origin: $relative"
            Assert-Bytes ([IO.File]::ReadAllBytes((Join-Path $script:captured.root $relative))) ([IO.File]::ReadAllBytes((Join-Path $repository $relative))) "Untracked build input bytes changed: $relative"
        }
    } | Out-Null

    Invoke-Case '03 ignored QRC and RC explicit resource bytes' {
        foreach ($relative in @('assets/ignored/qrc.bin', 'resources/ignored/app.ico')) {
            Invoke-FixtureGit $repository @('check-ignore', '--quiet', '--', $relative) | Out-Null
            $entry = Get-ManifestFile $relative
            Assert-Contract ($entry.origin -ceq 'explicit-resource') "Ignored explicit resource lost its origin: $relative"
            Assert-Bytes ([IO.File]::ReadAllBytes((Join-Path $script:captured.root $relative))) ([IO.File]::ReadAllBytes((Join-Path $repository $relative))) "Ignored explicit resource bytes changed: $relative"
        }
    } | Out-Null

    Invoke-Case '04 task, Python, IDE and build artifacts excluded' {
        foreach ($relative in $excluded) {
            Assert-Contract (@($script:captured.files | Where-Object path -CEQ $relative).Count -eq 0) "Excluded artifact entered the manifest: $relative"
            Assert-Contract (-not (Test-Path -LiteralPath (Join-Path $script:captured.root $relative))) "Excluded artifact entered the snapshot: $relative"
        }
    } | Out-Null

    Invoke-Case '05 tracked deletion retained in source diagnostics' {
        foreach ($relative in @('removed.cpp', 'staged-removed.cpp')) {
            Assert-Contract (@($script:captured.files | Where-Object path -CEQ $relative).Count -eq 0) "Deleted tracked source entered the manifest: $relative"
            Assert-Contract (-not (Test-Path -LiteralPath (Join-Path $script:captured.root $relative))) "Deleted tracked source was restored into the snapshot: $relative"
            Assert-Contract ($relative -cin @($script:manifest.omittedTracked)) "Deleted tracked source is absent from omittedTracked: $relative"
            Assert-Contract (@($script:captured.changes | Where-Object { $_.EndsWith($relative, [StringComparison]::Ordinal) }).Count -gt 0) "Deleted tracked source is absent from change diagnostics: $relative"
        }
    } | Out-Null

    Invoke-Case '06 later source edits leave every captured byte fixed' {
        Write-Synthetic (Join-Path $repository 'main.cpp') "int fixture_revision = 99; // changed after capture`n"
        Write-Synthetic (Join-Path $repository 'widget/Untracked.cpp') "int untracked_source = 99;`n"
        Write-Synthetic (Join-Path $repository 'assets/ignored/qrc.bin') "changed resource after capture`n"
        Assert-Contract ((Get-Digest (Join-Path $repository 'main.cpp')) -ine (Get-BytesDigest $capturedMain)) 'The source mutation precondition was not established.'
        foreach ($entry in $script:captured.files) {
            $file = Join-Path $script:captured.root $entry.path
            Assert-Contract ((Get-Item -LiteralPath $file).Length -eq $entry.bytes) "Snapshot length changed after source edits: $($entry.path)"
            Assert-Contract ((Get-Digest $file) -ieq $entry.sha256) "Snapshot bytes changed after source edits: $($entry.path)"
        }
    } | Out-Null

    Invoke-Case '07 archive bytes, manifest and returned summary agree' {
        $zipPath = Join-Path $testRoot 'captured/source.zip'
        $script:archive = Export-MyPasteSourceArchive -SnapshotRoot $script:captured.root -ManifestPath $script:captured.manifestPath -ZipPath $zipPath
        Assert-Contract ($script:archive.path -ieq $zipPath) 'Archive summary points at another ZIP.'
        Assert-Contract ($script:archive.sha256 -ieq (Get-Digest $zipPath)) 'Archive SHA-256 does not describe the written ZIP.'
        Assert-Contract ($script:archive.fileCount -eq (@($script:captured.files).Count + 1)) 'Archive file count omits source files or the root manifest.'
        $zip = [IO.Compression.ZipFile]::OpenRead($zipPath)
        try {
            $expected = @('source-files.json') + @($script:captured.files | ForEach-Object { 'MPaste/' + $_.path })
            $actual = @($zip.Entries | ForEach-Object FullName)
            Assert-Contract ($actual.Count -eq $expected.Count) 'ZIP contains unexpected or missing entries.'
            Assert-Contract (@($actual | Sort-Object -Unique).Count -eq $actual.Count) 'ZIP contains duplicate entries.'
            foreach ($name in $expected) { Assert-Contract ($name -cin $actual) "ZIP entry is missing: $name" }
            Assert-Bytes (Read-ArchiveBytes ($zip.GetEntry('source-files.json'))) ([IO.File]::ReadAllBytes($script:captured.manifestPath)) 'ZIP manifest bytes differ from the bound manifest.'
            foreach ($entry in $script:captured.files) {
                $bytes = Read-ArchiveBytes ($zip.GetEntry('MPaste/' + $entry.path))
                Assert-Contract ($bytes.Length -eq $entry.bytes) "ZIP source length differs: $($entry.path)"
                Assert-Contract ((Get-BytesDigest $bytes) -ieq $entry.sha256) "ZIP source digest differs: $($entry.path)"
            }
        } finally { $zip.Dispose() }
        $summary.archive = $script:archive
    } | Out-Null

    Invoke-Case '08 changed snapshot is rejected before a successful export' {
        $tampered = New-FixtureSnapshot $repository 'tampered'
        Write-Synthetic (Join-Path $tampered.root 'main.cpp') "int changed_snapshot = 1;`n"
        Assert-Rejected {
            Export-MyPasteSourceArchive -SnapshotRoot $tampered.root -ManifestPath $tampered.manifestPath -ZipPath (Join-Path $testRoot 'tampered/rejected.zip')
        } '(?i)(snapshot|hash|digest|bytes|manifest|changed|mismatch|length)'
    } | Out-Null

    $linkedRepository = New-FixtureRepository 'directory-link'
    $linkTarget = Join-Path $testRoot 'directory-link/target'
    Write-Synthetic (Join-Path $linkTarget 'entry.cpp') "int linked_resource = 1;`n"
    $linkPath = Join-Path $linkedRepository 'widget/linked'
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($linkPath)) | Out-Null
    $linkError = $null
    try { New-Item -ItemType Junction -Path $linkPath -Target $linkTarget -ErrorAction Stop | Out-Null }
    catch { $linkError = $_.Exception.Message }
    if ($linkError) {
        Add-Skip '09 selected directory link is rejected' "Junction creation unavailable: $linkError"
    } else {
        Invoke-Case '09 selected directory link is rejected' {
            Write-Synthetic (Join-Path $linkedRepository 'qml.qrc') '<RCC><qresource><file>widget/linked/entry.cpp</file></qresource></RCC>'
            $targetDigest = Get-Digest (Join-Path $linkTarget 'entry.cpp')
            Assert-Rejected { New-FixtureSnapshot $linkedRepository 'directory-link/capture' } '(?i)(link|reparse)'
            Assert-Contract ((Get-Digest (Join-Path $linkTarget 'entry.cpp')) -ceq $targetDigest) 'The linked target bytes changed during rejection.'
        } | Out-Null
    }

    Invoke-Case '10 QRC and RC resources escaping repository root are rejected' {
        foreach ($kind in @('qrc', 'rc')) {
            $escapeRepository = New-FixtureRepository ('escape-' + $kind)
            $payload = Join-Path ([IO.Path]::GetDirectoryName($escapeRepository)) 'outside.bin'
            Write-Synthetic $payload "Synthetic resource outside the declared repository root.`n"
            $payloadDigest = Get-Digest $payload
            if ($kind -eq 'qrc') {
                Write-Synthetic (Join-Path $escapeRepository 'qml.qrc') '<RCC><qresource><file>../outside.bin</file></qresource></RCC>'
            } else {
                Write-Synthetic (Join-Path $escapeRepository 'MPaste.rc') '1 RCDATA "../outside.bin"'
                Invoke-FixtureGit $escapeRepository @('add', '--', 'MPaste.rc') | Out-Null
            }
            Assert-Rejected { New-FixtureSnapshot $escapeRepository ('escape-' + $kind + '/capture') } '(?i)(escape|outside|root|relative|traversal)'
            Assert-Contract ((Get-Digest $payload) -ceq $payloadDigest) "Escaping $kind resource bytes changed during rejection."
        }
    } | Out-Null

    Invoke-Case '11 Git index gitlink is rejected' {
        $gitlinkRepository = New-FixtureRepository 'gitlink'
        $gitlinkHead = Invoke-FixtureGit $gitlinkRepository @('rev-parse', 'HEAD')
        Invoke-FixtureGit $gitlinkRepository @('update-index', '--add', '--cacheinfo', ('160000,' + $gitlinkHead + ',embedded-component')) | Out-Null
        $index = Invoke-FixtureGit $gitlinkRepository @('ls-files', '--stage')
        Assert-Contract ($index -match '160000 [0-9a-f]+ 0\s+embedded-component') 'The gitlink index precondition was not established.'
        Assert-Rejected { New-FixtureSnapshot $gitlinkRepository 'gitlink/capture' } '(?i)(gitlink|submodule|160000)'
    } | Out-Null

    $summary.passed = @($script:cases | Where-Object status -eq 'fail').Count -eq 0
    $summary.status = if ($summary.passed) { 'completed' } else { 'failed' }
} catch {
    $summary.status = 'failed'
    $summary.passed = $false
    $summary.error = $_.Exception.Message
    Write-CheckLine "[error] $($summary.error)"
} finally {
    $summary.completedAt = [DateTimeOffset]::Now.ToString('o')
    Write-Summary
    Write-CheckLine "Counts pass=$($summary.counts.pass) fail=$($summary.counts.fail) skip=$($summary.counts.skip) assertions=$($summary.assertionCount)"
    Write-CheckLine "Summary $summaryPath"
}
if (-not $summary.passed) { exit 1 }