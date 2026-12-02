# input: A Debug build with MPASTE_BUILD_TESTS=ON and the bootstrap toolchain manifest.
# output: Isolated/opt-in checks and recovery prerequisites under the selected build directory; retains profiles.
# pos: P01 Windows regression runner; never starts the root portable executable.
# update: Keep tools/windows/README.md and tests/windows/README.md in sync.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [switch]$SystemClipboard,
    [switch]$NativeClipboard,
    [switch]$CleanupProfiles,
    [string]$BuildDirectory = 'build'
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
if ([string]::IsNullOrWhiteSpace($BuildDirectory)) { throw 'BuildDirectory must name a directory inside the repository.' }
$buildRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($BuildDirectory, $repoRoot))
if (-not $buildRoot.StartsWith($repoRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'BuildDirectory must be inside the repository and cannot be the repository root.'
}
# Keep run/report paths and cleanup ownership inside the selected physical directory.
for ($ancestor = $buildRoot; $ancestor -ne $repoRoot; $ancestor = [IO.Path]::GetDirectoryName($ancestor)) {
    if (Test-Path -LiteralPath $ancestor) {
        $entry = Get-Item -LiteralPath $ancestor -Force
        if (-not $entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw 'BuildDirectory cannot contain a file or linked directory in its path.'
        }
    }
}
$binary = Join-Path $buildRoot 'MPaste.exe'
$runRoot = Join-Path $buildRoot ('p01-run-' + [Guid]::NewGuid().ToString('N'))
$reportBase = Join-Path $buildRoot 'p01-verification'
$reportRoot = Join-Path $reportBase ([IO.Path]::GetFileName($runRoot))
$previousPath = $env:PATH
$previousPluginPath = $env:QT_PLUGIN_PATH
$previousPlatform = $env:QT_QPA_PLATFORM
$runtimePaths = @()
$runtimeBefore = @{}
$validationState = @{
    passed = $false
    baselinePassed = $false
    status = 'running'
    runId = [IO.Path]::GetFileName($runRoot)
    systemClipboardRequested = [bool]($SystemClipboard -or $NativeClipboard)
    systemPasteRequested = [bool]$SystemClipboard
    nativeClipboardRequested = [bool]$NativeClipboard
    startedAt = [DateTimeOffset]::Now.ToString('o')
    cleaned = $false
    profileRetained = $false
    fullLongTextSearchVerified = $false
    knownIssues = @()
}

function Assert-NoClipboardManager {
    $others = @(Get-Process -ErrorAction SilentlyContinue | Where-Object {
        $_.ProcessName -match '(?i)(mpaste|mypaste|ditto|copyq|clipboardfusion|clipclip|clipdiary)'
    })
    if ($others.Count) { throw ('System clipboard regression requires closing other clipboard managers manually: ' + (($others.ProcessName | Sort-Object -Unique) -join ', ')) }
}

function Invoke-Checked([string]$Executable, [string[]]$Arguments, [string]$OutputPath, [int]$ExpectedExit = 0,
                        [int]$TimeoutMilliseconds = 90000, [switch]$StreamOutput) {
    # The fixtures have an internal timeout. A hung process is killed by its exact PID.
    $start = [Diagnostics.ProcessStartInfo]::new()
    $start.FileName = $Executable
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    foreach ($argument in $Arguments) { $start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::Start($start)
    $writer = [IO.StreamWriter]::new($OutputPath, $false, [Text.UTF8Encoding]::new($false))
    $writer.AutoFlush = $true
    $readers = @($process.StandardOutput, $process.StandardError)
    $reading = @{}
    foreach ($index in 0,1) { $reading[$index] = $readers[$index].ReadLineAsync() }
    $elapsed = [Diagnostics.Stopwatch]::StartNew()
    try {
        while ($reading.Count -or -not $process.HasExited) {
            foreach ($index in @($reading.Keys)) {
                if (-not $reading[$index].IsCompleted) { continue }
                $line = $reading[$index].GetAwaiter().GetResult()
                if ($null -eq $line) { $reading.Remove($index); continue }
                $writer.WriteLine($line)
                if ($StreamOutput -and $line -match '\[paste-focus-smoke\]') { Write-Host $line }
                $reading[$index] = $readers[$index].ReadLineAsync()
            }
            if ($elapsed.ElapsedMilliseconds -gt $TimeoutMilliseconds) {
                if (-not $process.HasExited) { $process.Kill($true); $process.WaitForExit() }
                throw "Timed out: $Executable; see $OutputPath"
            }
            if ($reading.Count -or -not $process.HasExited) { Start-Sleep -Milliseconds 25 }
        }
        $process.WaitForExit()
        if ($process.ExitCode -ne $ExpectedExit) { throw "Unexpected exit $($process.ExitCode) from $Executable; see $OutputPath" }
    } finally {
        $writer.Dispose()
        $process.Dispose()
    }
}

function Invoke-Fixture([string]$Profile, [string]$Label, [switch]$UseSystemClipboard) {
    $fixtureArguments = @('--test-profile', $Profile, '--fixture-smoke')
    if ($UseSystemClipboard) { $fixtureArguments += '--test-system-clipboard' }
    try {
        $timeout = if ($UseSystemClipboard) { 210000 } else { 90000 }
        Invoke-Checked $binary $fixtureArguments (Join-Path $reportRoot "$Label.txt") -TimeoutMilliseconds $timeout -StreamOutput:$UseSystemClipboard
    } finally {
        # Copy evidence into the report folder even when the fixture fails.
        $source = Join-Path $Profile 'artifacts'
        if (Test-Path -LiteralPath $source) {
            $destination = Join-Path $reportRoot $Label
            New-Item -ItemType Directory -Path $destination -Force | Out-Null
            Copy-Item -Path (Join-Path $source '*') -Destination $destination -Recurse -Force
            $receiverEvidence = Join-Path $Profile 'receiver-profile\artifacts\paste-receiver-diagnostics.json'
            if (Test-Path -LiteralPath $receiverEvidence -PathType Leaf) {
                Copy-Item -LiteralPath $receiverEvidence -Destination (Join-Path $destination 'receiver-diagnostics.json') -Force
            }
        }
    }
}

function Remove-OwnedRun {
    $resolved = [IO.Path]::GetFullPath($runRoot)
    if (-not $resolved.StartsWith($buildRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) -or
        [IO.Path]::GetFileName($resolved) -notmatch '^p01-run-[0-9a-f]{32}$') { throw "Unsafe cleanup target: $resolved" }
    $marker = Join-Path $resolved '.mypaste-owned-run'
    if (-not (Test-Path -LiteralPath $marker) -or (Get-Content -LiteralPath $marker -Raw).Trim() -ne 'MyPaste P01 disposable run') {
        throw "Missing disposable-run marker: $resolved"
    }
    $links = @(Get-Item -LiteralPath $resolved -Force; Get-ChildItem -LiteralPath $resolved -Recurse -Force) |
        Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }
    if ($links.Count) { throw "Refusing recursive cleanup containing links: $resolved" }
    Write-Host "Cleaning owned test run: $resolved"
    Remove-Item -LiteralPath $resolved -Recurse -Force
}

try {
    New-Item -ItemType Directory -Path $reportRoot -Force | Out-Null
    $validationState | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $reportRoot 'summary.json') -Encoding utf8
    $validationState | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $reportBase 'latest.json') -Encoding utf8
    $manifest = Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
    $runtimePaths = @(Get-Content -LiteralPath (Join-Path $repoRoot '.git\info\exclude') |
        Where-Object { $_.StartsWith('/') -and (Test-Path -LiteralPath (Join-Path $repoRoot $_.Substring(1)) -PathType Leaf) })
    foreach ($path in $runtimePaths) {
        $runtimeBefore[$path] = (Get-FileHash -LiteralPath (Join-Path $repoRoot $path.Substring(1)) -Algorithm SHA256).Hash
    }
    if (-not (Test-Path -LiteralPath (Join-Path $buildRoot 'profile_tests.exe'))) {
        throw "Build first: ./tools/windows/build.ps1 -WithTests with the same -BuildDirectory ($buildRoot)"
    }
    if ($SystemClipboard -or $NativeClipboard) { Assert-NoClipboardManager }
    New-Item -ItemType Directory -Path $runRoot | Out-Null
    Set-Content -LiteralPath (Join-Path $runRoot '.mypaste-owned-run') -Value 'MyPaste P01 disposable run' -Encoding utf8
    $env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$previousPath"
    $env:QT_PLUGIN_PATH = Join-Path $manifest.qtRoot 'plugins'
    $env:QT_QPA_PLATFORM = 'windows'
    $ctest = Join-Path ([IO.Path]::GetDirectoryName($manifest.cmake)) 'ctest.exe'
    Invoke-Checked $ctest @('--test-dir', $buildRoot, '--output-on-failure') (Join-Path $reportRoot 'profile-tests.txt')
    Invoke-Checked $binary @('--test-profile', 'relative') (Join-Path $reportRoot 'invalid-path.txt') 2
    Invoke-Checked $binary @('--fixture-smoke') (Join-Path $reportRoot 'missing-profile.txt') 2
    Invoke-Checked $binary @('--test-system-clipboard') (Join-Path $reportRoot 'missing-clipboard-profile.txt') 2
    Invoke-Checked $binary @('--test-profile=invalid') (Join-Path $reportRoot 'invalid-test-option.txt') 2
    Invoke-Checked $binary @('--test-interactive') (Join-Path $reportRoot 'interactive-no-profile.txt') 2
    Invoke-Checked $binary @('--prepare-manual-profile') (Join-Path $reportRoot 'prepare-no-profile.txt') 2
    $manualProfile = Join-Path $runRoot 'manual preparation'
    Invoke-Checked $binary @('--test-profile', $manualProfile, '--test-interactive') (Join-Path $reportRoot 'interactive-no-clipboard.txt') 2
    Invoke-Checked $binary @('--test-profile', $manualProfile, '--prepare-manual-profile', '--test-system-clipboard') (Join-Path $reportRoot 'prepare-with-clipboard.txt') 2
    Invoke-Checked $binary @('--test-profile', $manualProfile, '--test-interactive', '--test-system-clipboard', '--prepare-manual-profile') (Join-Path $reportRoot 'interactive-with-prepare.txt') 2
    # This target compiles RuntimeProfile without MPASTE_BUILD_TESTS: the opt-in
    # is rejected before receiver initialization, even with all required flags.
    Invoke-Checked (Join-Path $buildRoot 'paste_receiver.exe') @('--test-profile', $manualProfile, '--test-interactive', '--test-system-clipboard') (Join-Path $reportRoot 'interactive-without-test-build.txt') 2
    if ([string](Get-Content -LiteralPath (Join-Path $reportRoot 'interactive-without-test-build.txt') -Raw) -notmatch
        'Interactive profiles require a Windows test build') { throw 'Missing explicit non-test-build interactive rejection' }
    try {
        $env:QT_QPA_PLATFORM = 'offscreen'
        Invoke-Checked $binary @('--test-profile', $manualProfile, '--prepare-manual-profile') (Join-Path $reportRoot 'manual-prepare.txt')
        $marker = Get-Content -LiteralPath (Join-Path $manualProfile 'manual-profile.json') -Raw | ConvertFrom-Json
        $samples = @(Get-ChildItem -LiteralPath (Join-Path $manualProfile 'history\Clipboard') -Filter '*.mpaste' -File)
        $settings = [string](Get-Content -LiteralPath (Join-Path $manualProfile 'settings.ini') -Raw)
        if ($marker.kind -ne 'mypaste-manual' -or $marker.schemaVersion -ne 1 -or $samples.Count -ne 4 -or
            $settings -notmatch '(?m)^shortcut=Meta\+Alt\+V\s*$') { throw 'Manual preparation contract failed' }
        $manualBefore = @{}
        foreach ($path in @($samples.FullName) + @((Join-Path $manualProfile 'settings.ini'), (Join-Path $manualProfile 'manual-profile.json'))) {
            $manualBefore[$path] = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
        }
        Invoke-Checked $binary @('--test-profile', $manualProfile, '--prepare-manual-profile') (Join-Path $reportRoot 'manual-prepare-again.txt')
        foreach ($path in $manualBefore.Keys) {
            if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $manualBefore[$path]) { throw "Manual preparation overwrote existing data: $path" }
        }
        $validationState.manualPreparationVerified = $true
        $validationState.manualDesktopAcceptance = 'not_run'
    } finally { $env:QT_QPA_PLATFORM = 'windows' }

    # Unicode and spaces exercise the real pre-QApplication Windows argument path.
    $fixtureRoot = Join-Path $runRoot '隔离 fixture'
    $allLongTailMatched = $true
    foreach ($pass in 1,2) {
        Invoke-Fixture $fixtureRoot "fixture-$pass"
        $artifacts = Join-Path $reportRoot "fixture-$pass"
        if (-not (Test-Path -LiteralPath $artifacts)) { throw 'Fixture produced no artifacts' }
        $fixtureReport = Get-Content -LiteralPath (Join-Path $artifacts 'fixture-report.json') -Raw | ConvertFrom-Json
        if (-not $fixtureReport.passed -or $fixtureReport.fixtureCount -ne 7 -or
            $fixtureReport.systemClipboard.requested -or ($pass -eq 2 -and $fixtureReport.seedCreated)) {
            throw "Fixture pass $pass did not satisfy the report contract"
        }
        $validationState.knownIssues += @($fixtureReport.knownGaps)
        $longTail = @($fixtureReport.observations | Where-Object { $_.name -eq 'search-full-long-text' })
        if ($longTail.Count -ne 1) { throw "Missing long-tail observation in pass $pass" }
        $allLongTailMatched = $allLongTailMatched -and $longTail[0].uiMatched -and $longTail[0].payloadMatched
    }
    $validationState.fullLongTextSearchVerified = [bool]$allLongTailMatched
    if ($NativeClipboard) {
        Assert-NoClipboardManager
        $nativeProfile = Join-Path $runRoot 'p02-native-fixture'
        $cmakeCache = Get-Content -LiteralPath (Join-Path $buildRoot 'CMakeCache.txt') -Raw
        $nativeHosts = @(if ($cmakeCache -match '(?m)^MPASTE_ENABLE_QUICK_UI:BOOL=ON\s*$') { 'quick','widgets' } else { 'widgets' })
        $nativeRuns = @()
        foreach ($pass in 1,2) {
            foreach ($hostName in $nativeHosts) {
                $nativeArtifacts = Join-Path $nativeProfile 'artifacts'
                $beforeReports = @(Get-ChildItem -LiteralPath $nativeArtifacts -Filter "native-clipboard-$hostName-*.json" -ErrorAction SilentlyContinue | ForEach-Object Name)
                Invoke-Checked $binary @('--test-profile',$nativeProfile,'--test-system-clipboard',"--ui=$hostName",'--p02-native-clipboard-smoke') (Join-Path $reportRoot "native-$pass-$hostName.txt")
                $newReports = @(Get-ChildItem -LiteralPath $nativeArtifacts -Filter "native-clipboard-$hostName-*.json" | Where-Object Name -NotIn $beforeReports)
                if ($newReports.Count -ne 1) { throw 'Native clipboard run must produce exactly one new report' }
                $nativeResult = Get-Content -LiteralPath $newReports[0].FullName -Raw | ConvertFrom-Json
                Copy-Item -LiteralPath $newReports[0].FullName -Destination (Join-Path $reportRoot "native-$pass-$hostName.json")
                $expectedSeed = $pass -eq 1 -and $hostName -eq $nativeHosts[0]
                if (-not $nativeResult.passed -or $nativeResult.ui -ne $hostName -or $nativeResult.readbacks.Count -ne 4 -or
                    $nativeResult.seedCreated -ne $expectedSeed) { throw 'Native clipboard MIME/restart verification failed' }
                $nativeRuns += [ordered]@{ pass=$pass; ui=$hostName; seedCreated=$nativeResult.seedCreated; report=$newReports[0].FullName }
            }
        }
        $validationState.nativeClipboardRuns = $nativeRuns
        $validationState.nativeClipboardExportsVerified = $true
        $validationState.nativeClipboardRestartVerified = $true
        $validationState.nativeClipboardHosts = $nativeHosts
    }
    if ($SystemClipboard) {
        Assert-NoClipboardManager
        Write-Host 'Testing synthetic system clipboard data and paste into a controlled receiver window.'
        Write-Host 'Wait for P01B_WAIT_START, then click 开始验证 inside MyPaste P01b synthetic paste target. No paste starts before the native foreground handshake.'
        $clipboardRoot = Join-Path $runRoot 'clipboard-fixture'
        $clipboardReportPath = Join-Path $reportRoot 'system-clipboard\fixture-report.json'
        try {
            Invoke-Fixture $clipboardRoot 'system-clipboard' -UseSystemClipboard
        } finally {
            # Keep partial evidence when the test process exits on a later check.
            if (Test-Path -LiteralPath $clipboardReportPath) {
                $clipboardResult = Get-Content -LiteralPath $clipboardReportPath -Raw | ConvertFrom-Json
                $validationState.systemCaptureVerified = [bool]$clipboardResult.systemClipboard.captureVerified
                $validationState.targetReadbackVerified = [bool]$clipboardResult.systemClipboard.targetReadbackVerified
                $validationState.startHandshakeVerified = [bool]$clipboardResult.systemClipboard.startHandshakeVerified
                $validationState.pasteRounds = [int]$clipboardResult.systemClipboard.pasteRounds
                $validationState.foregroundChangeRejected = [bool]$clipboardResult.systemClipboard.foregroundChangeRejected
                $validationState.publicationRefusalVerified = [bool]$clipboardResult.systemClipboard.publicationRefusalVerified
                $validationState.systemPrerequisite = $clipboardResult.systemClipboard.prerequisite
                $validationState.failedSystemChecks = @($clipboardResult.checks | Where-Object { -not $_.passed } | ForEach-Object { $_.name })
                Write-Host ("System clipboard: readback {0}/10; foreground change rejected: {1}; publication refusal verified: {2}; failed checks: {3}" -f
                    $validationState.pasteRounds, $validationState.foregroundChangeRejected,
                    $validationState.publicationRefusalVerified,
                    ($validationState.failedSystemChecks -join ', '))
            }
        }
        if (-not $clipboardResult.passed -or -not $clipboardResult.systemClipboard.captureVerified -or
            -not $clipboardResult.systemClipboard.targetReadbackVerified -or
            -not $clipboardResult.systemClipboard.startHandshakeVerified -or
            $clipboardResult.systemClipboard.pasteRounds -ne 10 -or
            -not $clipboardResult.systemClipboard.foregroundChangeRejected -or
            -not $clipboardResult.systemClipboard.publicationRefusalVerified) { throw 'System clipboard validation requires ten rounds, foreground-change rejection and native publication refusal' }
    }
    foreach ($path in $runtimePaths) {
        if ((Get-FileHash -LiteralPath (Join-Path $repoRoot $path.Substring(1)) -Algorithm SHA256).Hash -ne $runtimeBefore[$path]) {
            throw "Original portable runtime changed: $path"
        }
    }
    $validationState.passed = $true
    $validationState.baselinePassed = $true
    $validationState.status = if ($validationState.knownIssues.Count) { 'passed-with-known-issues' } else { 'passed' }
    $validationState.originalRuntimeFilesUnchanged = $runtimePaths.Count
    $validationState.fixtureRestarts = 2
    $validationState.qtRoot = $manifest.qtRoot
} catch {
    $validationState.status = 'failed'
    $validationState.error = $_.Exception.Message
    throw
} finally {
    $env:PATH = $previousPath
    $env:QT_PLUGIN_PATH = $previousPluginPath
    $env:QT_QPA_PLATFORM = $previousPlatform
    try {
        if (Test-Path -LiteralPath $runRoot) {
            if ($CleanupProfiles) { Remove-OwnedRun; $validationState.cleaned = $true }
            else { $validationState.profileRetained = $true; $validationState.profilePath = $runRoot }
        } else { $validationState.cleaned = $true }
    } catch {
        $validationState.passed = $false
        $validationState.status = 'cleanup-failed'
        $validationState.error = $_.Exception.Message
        throw
    } finally {
        $validationState.completedAt = [DateTimeOffset]::Now.ToString('o')
        $validationState | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $reportRoot 'summary.json') -Encoding utf8
        $validationState | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $reportBase 'latest.json') -Encoding utf8
    }
}
Write-Host "P01 environment baseline: $($validationState.status). Reports: $reportRoot"
