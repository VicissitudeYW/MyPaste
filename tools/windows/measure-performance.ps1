# input: A Quick Debug test build, the bootstrap toolchain manifest, and requested p14e-v1 sizes.
# output: A new repository-local result.json, retained synthetic profiles, logs, events and CPU/memory samples.
# pos: P14e search and P14f presentation runner with separate hidden preparation and measurement processes.
# update: Keep tools/windows/README.md in sync with parameters, report schema and sampling boundaries.
#requires -Version 7.0
[CmdletBinding()]
param(
    [ValidateSet(100,1000,10000)][int[]]$Sizes = @(100,1000,10000),
    [string]$BuildDirectory = 'build',
    [string]$OutputDirectory,
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [ValidateRange(10,7200)][int]$PrepareTimeoutSeconds = 900,
    [ValidateRange(10,7200)][int]$MeasureTimeoutSeconds = 300,
    [ValidateSet('Search','Presentation')][string]$Scenario = 'Search'
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..')))
$sampleIntervalMs = 50
$prepareFilter = 'persistedSearchPerformanceBaseline'
$filter = if ($Scenario -eq 'Presentation') { 'persistedPanelPresentationBaseline' } else { $prepareFilter }
$phaseNames = if ($Scenario -eq 'Presentation') { @('initialize','first-show','load-rest','reshow','idle-after') } else { @('load','idle-before','search','idle-after') }
$requiredSampledPhases = if ($Scenario -eq 'Presentation') { @('idle-after') } else { @('idle-before','search','idle-after') }
$measurementPrefix = if ($Scenario -eq 'Presentation') { 'presentation' } else { 'performance' }
$scenarioLabel = if ($Scenario -eq 'Presentation') { 'P14f presentation' } else { 'P14e search' }
if (-not $PSBoundParameters.ContainsKey('OutputDirectory')) {
    $outputPrefix = if ($Scenario -eq 'Presentation') { 'p14f-presentation-' } else { 'p14e-performance-' }
    $OutputDirectory = 'build/' + $outputPrefix + [DateTime]::Now.ToString('yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)
}

function Get-NormalizedPath([string]$Path, [string]$Label) {
    if ([string]::IsNullOrWhiteSpace($Path) -or $Path.StartsWith('\\?\') -or $Path.StartsWith('\\.\')) {
        throw "$Label must be a normal nonempty filesystem path."
    }
    $full = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($Path, $repoRoot))
    $root = [IO.Path]::GetPathRoot($full)
    foreach ($part in $full.Substring($root.Length).Split([char[]]@('\','/'), [StringSplitOptions]::RemoveEmptyEntries)) {
        if ($part.EndsWith('.') -or $part.EndsWith(' ') -or $part.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0 -or
            $part -match '^(?i:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\.|$)') {
            throw "$Label contains an invalid Windows path component."
        }
    }
    return $full
}

function Assert-UnlinkedPath([string]$Path) {
    $ancestors = [Collections.Generic.List[string]]::new()
    for ($current = $Path; $current; $current = [IO.Path]::GetDirectoryName($current)) { $ancestors.Add($current) }
    for ($index = $ancestors.Count - 1; $index -ge 0; $index--) {
        try { $entry = Get-Item -LiteralPath $ancestors[$index] -Force -ErrorAction Stop }
        catch [System.Management.Automation.ItemNotFoundException] { break }
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Linked path is not allowed: $($entry.FullName)" }
        if ($index -gt 0 -and -not $entry.PSIsContainer) { throw "Path ancestor is not a directory: $($entry.FullName)" }
    }
}

function Get-RepositoryDirectory([string]$Path, [string]$Label) {
    $full = Get-NormalizedPath $Path $Label
    if (-not $full.StartsWith($repoRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw "$Label must be inside the repository and cannot be its root."
    }
    Assert-UnlinkedPath $full
    return $full
}

function Save-Report {
    Assert-UnlinkedPath $reportFile
    $report.updatedAt = [DateTimeOffset]::UtcNow.ToString('o')
    $report | ConvertTo-Json -Depth 20 | Set-Content -LiteralPath $reportFile -Encoding utf8
}

function Read-ProbeReport([string]$Path, [int]$Size, [string]$Phase) {
    Assert-UnlinkedPath $Path
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing $Phase probe report: $Path" }
    $value = Get-Content -LiteralPath $Path -Raw | ConvertFrom-Json
    if ($value.schemaVersion -ne 1 -or $value.datasetVersion -cne 'p14e-v1' -or $value.size -ne $Size -or
        $value.phase -cne $Phase -or $value.passed -isnot [bool] -or -not $value.passed) {
        throw "The $Phase probe report failed its shared outer schema: $Path"
    }
    return $value
}

function Invoke-PerformanceProcess([string]$Profile, [string]$Phase, [int]$Size, [string]$RunDirectory,
                                   [Collections.IDictionary]$Record, [int]$TimeoutSeconds) {
    $stdoutPath = Join-Path $RunDirectory "$Phase.stdout.txt"
    $stderrPath = Join-Path $RunDirectory "$Phase.stderr.txt"
    $samplesPath = Join-Path $RunDirectory 'measure-samples.jsonl'
    $processFilter = if ($Phase -eq 'prepare') { $prepareFilter } else { $filter }
    $Record.scenario = $Scenario
    $Record.contractFilter = $processFilter
    $Record.stdout = $stdoutPath
    $Record.stderr = $stderrPath
    $Record.sampleFile = if ($Phase -eq 'measure') { $samplesPath } else { $null }
    $Record.timeoutSeconds = $TimeoutSeconds
    $Record.processId = $null
    $Record.exitCode = $null
    $Record.timedOut = $false
    $Record.terminated = $false
    $Record.passed = $false
    $Record.error = $null
    $samples = [Collections.Generic.List[object]]::new()
    $writers = @()
    $sampleWriter = $null
    $process = $null
    $readers = @()
    $reading = @{}
    $clock = [Diagnostics.Stopwatch]::new()
    $drainClock = [Diagnostics.Stopwatch]::new()
    try {
        foreach ($path in @($stdoutPath,$stderrPath)) { $writers += [IO.StreamWriter]::new($path, $false, [Text.UTF8Encoding]::new($false)) }
        foreach ($writer in $writers) { $writer.AutoFlush = $true }
        if ($Phase -eq 'measure') {
            $sampleWriter = [IO.StreamWriter]::new($samplesPath, $false, [Text.UTF8Encoding]::new($false))
            $sampleWriter.AutoFlush = $true
        }
        $start = [Diagnostics.ProcessStartInfo]::new()
        $start.FileName = $binary
        $start.WorkingDirectory = $buildRoot
        $start.UseShellExecute = $false
        $start.CreateNoWindow = $true
        $start.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
        $start.RedirectStandardOutput = $true
        $start.RedirectStandardError = $true
        $start.Environment['PATH'] = "$mingwBin;$qtRoot\bin;$env:PATH"
        $start.Environment['QT_PLUGIN_PATH'] = Join-Path $qtRoot 'plugins'
        $start.Environment['QT_QPA_PLATFORM_PLUGIN_PATH'] = Join-Path $qtRoot 'plugins\platforms'
        $start.Environment['QT_QPA_PLATFORM'] = 'offscreen'
        $start.Environment['QT_QUICK_BACKEND'] = 'software'
        $start.Environment['MPASTE_APPLICATION_CONTRACTS_FILTER'] = $processFilter
        $start.Environment['MPASTE_PERFORMANCE_PHASE'] = $Phase
        $start.Environment['MPASTE_PERFORMANCE_SIZE'] = [string]$Size
        foreach ($argument in @('--ui=quick','--test-profile',$Profile,'--application-contracts')) { $start.ArgumentList.Add($argument) }
        $Record.startedAt = [DateTimeOffset]::UtcNow.ToString('o')
        $clock.Start()
        $process = [Diagnostics.Process]::Start($start)
        $Record.processId = $process.Id
        $readers = @($process.StandardOutput, $process.StandardError)
        foreach ($index in 0,1) { $reading[$index] = $readers[$index].ReadLineAsync() }
        $nextSampleMs = 0L
        while (-not $process.HasExited -or $reading.Count -gt 0) {
            foreach ($index in @($reading.Keys)) {
                for ($lineCount = 0; $lineCount -lt 256 -and $reading.ContainsKey($index) -and $reading[$index].IsCompleted; $lineCount++) {
                    $line = $reading[$index].GetAwaiter().GetResult()
                    if ($null -eq $line) { $reading.Remove($index); break }
                    $writers[$index].WriteLine($line)
                    $reading[$index] = $readers[$index].ReadLineAsync()
                }
            }
            if ($Phase -eq 'measure' -and -not $process.HasExited -and $clock.ElapsedMilliseconds -ge $nextSampleMs) {
                try {
                    $process.Refresh()
                    $sample = [ordered]@{
                        processId = $process.Id
                        utcMs = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
                        elapsedMs = $clock.ElapsedMilliseconds
                        totalProcessorTimeMs = $process.TotalProcessorTime.TotalMilliseconds
                        workingSet64 = $process.WorkingSet64
                        privateMemorySize64 = $process.PrivateMemorySize64
                    }
                    $samples.Add([pscustomobject]$sample)
                    $sampleWriter.WriteLine(($sample | ConvertTo-Json -Compress))
                } catch {
                    if (-not $process.HasExited) { throw }
                }
                $nextSampleMs = $clock.ElapsedMilliseconds + $sampleIntervalMs
            }
            if ($process.HasExited) {
                if (-not $drainClock.IsRunning) { $drainClock.Start() }
                if ($drainClock.ElapsedMilliseconds -gt 5000) { throw "Output streams did not close after $Phase exited." }
            } elseif ($clock.ElapsedMilliseconds -ge $TimeoutSeconds * 1000L) {
                $Record.timedOut = $true
                throw "$Phase timed out after $TimeoutSeconds seconds for size $Size."
            }
            if (-not $process.HasExited -or $reading.Count -gt 0) { Start-Sleep -Milliseconds 5 }
        }
        $process.WaitForExit()
        $Record.exitCode = $process.ExitCode
        if ($process.ExitCode -ne 0) { throw "$Phase exited $($process.ExitCode) for size $Size. See $stdoutPath and $stderrPath" }
        $Record.passed = $true
    } catch {
        $Record.error = $_.Exception.Message
        throw
    } finally {
        # Stop only the exact Process object created above. Never discover or stop other applications.
        try {
            if ($null -ne $process) {
                if (-not $process.HasExited) {
                    try { $process.Kill(); $Record.terminated = $true }
                    catch [InvalidOperationException] { if (-not $process.HasExited) { throw } }
                    if (-not $process.WaitForExit(5000)) { throw "Owned $Phase PID $($process.Id) did not exit after termination." }
                }
                $Record.exitCode = $process.ExitCode
                $flushClock = [Diagnostics.Stopwatch]::StartNew()
                while ($reading.Count -gt 0 -and $flushClock.ElapsedMilliseconds -lt 1000) {
                    foreach ($index in @($reading.Keys)) {
                        if (-not $reading[$index].IsCompleted) { continue }
                        $line = $reading[$index].GetAwaiter().GetResult()
                        if ($null -eq $line) { $reading.Remove($index); continue }
                        $writers[$index].WriteLine($line)
                        $reading[$index] = $readers[$index].ReadLineAsync()
                    }
                    if ($reading.Count -gt 0) { Start-Sleep -Milliseconds 1 }
                }
            }
        } catch {
            $Record.cleanupError = $_.Exception.Message
            $Record.passed = $false
            throw
        } finally {
            if ($null -ne $process) { $process.Dispose() }
            foreach ($writer in $writers) { $writer.Dispose() }
            if ($null -ne $sampleWriter) { $sampleWriter.Dispose() }
            $Record.completedAt = [DateTimeOffset]::UtcNow.ToString('o')
            $Record.elapsedMs = $clock.ElapsedMilliseconds
            $Record.sampleCount = $samples.Count
        }
    }
    return ,$samples
}

function Get-PhaseSummaries([string]$EventsPath, [Collections.Generic.List[object]]$Samples) {
    Assert-UnlinkedPath $EventsPath
    if (-not (Test-Path -LiteralPath $EventsPath -PathType Leaf)) { throw "Missing probe events: $EventsPath" }
    $events = @(Get-Content -LiteralPath $EventsPath | ForEach-Object { $_ | ConvertFrom-Json })
    $expectedEventCount = $phaseNames.Count * 2
    if ($events.Count -ne $expectedEventCount) { throw "Expected exactly $expectedEventCount performance events for the $($phaseNames.Count) ordered $Scenario phases." }
    $summaries = @()
    for ($index = 0; $index -lt $phaseNames.Count; $index++) {
        $name = $phaseNames[$index]
        $begin = $events[$index * 2]
        $end = $events[$index * 2 + 1]
        foreach ($event in @($begin,$end)) {
            if ($event.phase -cne $name -or ($event.utcMs -isnot [long] -and $event.utcMs -isnot [int] -and $event.utcMs -isnot [double]) -or
                [double]::IsNaN([double]$event.utcMs) -or [double]::IsInfinity([double]$event.utcMs)) {
                throw "Invalid phase or utcMs in $name performance events."
            }
        }
        if ($begin.event -cne 'begin' -or $end.event -cne 'end' -or $begin.utcMs -gt $end.utcMs -or
            ($index -gt 0 -and $begin.utcMs -lt $events[$index * 2 - 1].utcMs)) {
            throw "Invalid begin/end order in $name performance events."
        }
        $inside = @($Samples | Where-Object { $_.utcMs -ge $begin.utcMs -and $_.utcMs -le $end.utcMs })
        $summary = [ordered]@{
            phase = $name
            beginUtcMs = $begin.utcMs
            endUtcMs = $end.utcMs
            eventWallMs = $end.utcMs - $begin.utcMs
            sampleCount = $inside.Count
            coverage = 'insufficient_samples'
            firstSampleUtcMs = $null
            lastSampleUtcMs = $null
            cpuTimeMs = $null
            wallTimeMs = $null
            normalizedCpuPercent = $null
            peakWorkingSet64 = $null
            peakPrivateMemorySize64 = $null
        }
        if ($inside.Count -gt 0) {
            $summary.firstSampleUtcMs = $inside[0].utcMs
            $summary.lastSampleUtcMs = $inside[-1].utcMs
            $summary.peakWorkingSet64 = ($inside | Measure-Object -Property workingSet64 -Maximum).Maximum
            $summary.peakPrivateMemorySize64 = ($inside | Measure-Object -Property privateMemorySize64 -Maximum).Maximum
        }
        if ($inside.Count -ge 2 -and $inside[-1].utcMs -gt $inside[0].utcMs) {
            $cpuMs = $inside[-1].totalProcessorTimeMs - $inside[0].totalProcessorTimeMs
            if ($cpuMs -lt 0) { throw "Process CPU time decreased during $name." }
            $summary.coverage = 'sampled'
            $summary.cpuTimeMs = $cpuMs
            $summary.wallTimeMs = $inside[-1].utcMs - $inside[0].utcMs
            $summary.normalizedCpuPercent = 100.0 * $cpuMs / $summary.wallTimeMs / $report.machine.logicalProcessorCount
        }
        $summaries += [pscustomobject]$summary
    }
    return $summaries
}

if (-not $IsWindows) { throw 'Performance measurement requires Windows and PowerShell 7.' }
if ($Sizes.Count -eq 0 -or @($Sizes | Select-Object -Unique).Count -ne $Sizes.Count) { throw 'Sizes must contain distinct requested values.' }
$buildRoot = Get-RepositoryDirectory $BuildDirectory 'BuildDirectory'
$outputRoot = Get-RepositoryDirectory $OutputDirectory 'OutputDirectory'
if (Test-Path -LiteralPath $outputRoot) { throw "OutputDirectory must be new: $outputRoot" }
if (-not (Test-Path -LiteralPath $buildRoot -PathType Container)) { throw "BuildDirectory does not exist: $buildRoot" }
Assert-UnlinkedPath $repoRoot
$sourceHead = & git -C $repoRoot rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot record source revision.' }
$sourceChanges = @(& git -C $repoRoot status --short --untracked-files=normal)
if ($LASTEXITCODE -ne 0) { throw 'Cannot record source status.' }
New-Item -ItemType Directory -Path $outputRoot | Out-Null
$reportFile = Join-Path $outputRoot 'result.json'
$binary = Join-Path $buildRoot 'MPaste.exe'
$report = [ordered]@{
    schemaVersion = 1
    datasetVersion = 'p14e-v1'
    scenario = $Scenario
    prepareFilter = $prepareFilter
    measureFilter = $filter
    status = 'running'
    passed = $false
    exitCode = $null
    startedAt = [DateTimeOffset]::UtcNow.ToString('o')
    completedAt = $null
    updatedAt = $null
    sourceHead = "$sourceHead".Trim()
    sourceDirty = $sourceChanges.Count -gt 0
    sourceChanges = $sourceChanges
    buildDirectory = $buildRoot
    outputDirectory = $outputRoot
    binary = $binary
    binarySha256 = $null
    requestedSizes = @($Sizes)
    sampleIntervalMs = $sampleIntervalMs
    sampleEndpointPolicy = 'first_and_last_samples_inside_each_event_range'
    cacheState = 'filesystem_cache_not_cleared'
    systemClipboardRequested = $false
    desktopAcceptance = 'not_run'
    machine = [ordered]@{
        computerName = [Environment]::MachineName
        osVersion = [Environment]::OSVersion.VersionString
        logicalProcessorCount = [Environment]::ProcessorCount
        powershellVersion = $PSVersionTable.PSVersion.ToString()
    }
    runs = @()
    error = $null
}
try {
    Save-Report
    $toolchainPath = Get-NormalizedPath $ToolchainRoot 'ToolchainRoot'
    $manifestPath = Join-Path $toolchainPath 'mypaste-toolchain.json'
    Assert-UnlinkedPath $manifestPath
    $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    $qtRoot = Get-NormalizedPath $manifest.qtRoot 'manifest.qtRoot'
    $mingwBin = Get-NormalizedPath $manifest.mingwBin 'manifest.mingwBin'
    $report.toolchainManifest = $manifestPath
    $report.qtRoot = $qtRoot
    $report.mingwBin = $mingwBin
    foreach ($path in @($binary,(Join-Path $buildRoot 'CMakeCache.txt'),(Join-Path $qtRoot 'bin\Qt6Core.dll'),
        (Join-Path $qtRoot 'plugins\platforms\qoffscreen.dll'),(Join-Path $mingwBin 'libstdc++-6.dll'))) {
        Assert-UnlinkedPath $path
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing required runtime or build file: $path" }
    }
    $cache = Get-Content -LiteralPath (Join-Path $buildRoot 'CMakeCache.txt') -Raw
    foreach ($setting in @('MPASTE_ENABLE_QUICK_UI:BOOL=ON','MPASTE_BUILD_TESTS:BOOL=ON','CMAKE_BUILD_TYPE:STRING=Debug')) {
        if ($cache -notmatch ('(?m)^' + [regex]::Escape($setting) + '\s*$')) { throw "Build does not contain $setting. Use build.ps1 -WithQuick -WithTests with the same BuildDirectory." }
    }
    $report.binarySha256 = (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
    foreach ($size in $Sizes) {
        $runDirectory = Join-Path $outputRoot "size-$size"
        New-Item -ItemType Directory -Path $runDirectory | Out-Null
        $profile = Join-Path $runDirectory ('profile-' + [Guid]::NewGuid().ToString('N'))
        $artifacts = Join-Path $profile 'artifacts'
        $run = [ordered]@{
            size = $size
            profile = $profile
            profileRetained = $true
            passed = $false
            prepare = [ordered]@{}
            measure = [ordered]@{}
            datasetReport = Join-Path $artifacts 'performance-dataset.json'
            measurementReport = Join-Path $artifacts "$measurementPrefix-result.json"
            eventsFile = Join-Path $artifacts "$measurementPrefix-events.jsonl"
            phases = @()
        }
        $report.runs += $run
        Save-Report
        Write-Host "$scenarioLabel size $size preparing the shared p14e-v1 dataset in an isolated hidden process."
        $null = Invoke-PerformanceProcess $profile 'prepare' $size $runDirectory $run.prepare $PrepareTimeoutSeconds
        $null = Read-ProbeReport $run.datasetReport $size 'prepare'
        Save-Report
        Write-Host "$scenarioLabel size $size measuring with 50 ms CPU/memory sampling."
        $samples = Invoke-PerformanceProcess $profile 'measure' $size $runDirectory $run.measure $MeasureTimeoutSeconds
        $run.phases = @(Get-PhaseSummaries $run.eventsFile $samples)
        Save-Report
        $null = Read-ProbeReport $run.measurementReport $size 'measure'
        if (@($run.phases | Where-Object { $_.phase -in $requiredSampledPhases -and $_.coverage -ne 'sampled' }).Count -gt 0) {
            throw "Size $size has insufficient $Scenario sampling evidence for $($requiredSampledPhases -join ', ')."
        }
        $run.passed = $true
        Save-Report
    }
    $report.passed = $true
    $report.status = 'completed'
    $report.exitCode = 0
} catch {
    $report.status = 'failed'
    $report.exitCode = 1
    $report.error = $_.Exception.Message
    Write-Error -Message $report.error -ErrorAction Continue
} finally {
    if (-not $report.passed) {
        $report.status = 'failed'
        $report.exitCode = 1
        if (-not $report.error) { $report.error = 'Measurement ended before all requested sizes completed.' }
    }
    $report.completedAt = [DateTimeOffset]::UtcNow.ToString('o')
    Save-Report
}
Write-Output ($report | ConvertTo-Json -Depth 20)
exit $report.exitCode
