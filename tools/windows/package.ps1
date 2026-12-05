# input: The bootstrap toolchain manifest and this source checkout with Qt Quick available.
# output: A new repository-local Release portable ZIP and package-result.json with packaged binary hashes.
# pos: Windows portable packaging through build.ps1 configuration and the CMake package target.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [ValidateRange(1,64)][int]$Parallel = 4,
    [string]$BuildDirectory = ('build/p15a-release-' + [DateTime]::Now.ToString('yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8))
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
if ([string]::IsNullOrWhiteSpace($BuildDirectory)) { throw 'BuildDirectory must name a new directory inside the repository.' }
$buildRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($BuildDirectory, $repoRoot))
if (-not $buildRoot.StartsWith($repoRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'BuildDirectory must be inside the repository and cannot be the repository root.'
}
# Match build.ps1's path checks before creating the new deployment directory.
for ($ancestor = $buildRoot; $ancestor -ne $repoRoot; $ancestor = [IO.Path]::GetDirectoryName($ancestor)) {
    if (Test-Path -LiteralPath $ancestor) {
        $entry = Get-Item -LiteralPath $ancestor -Force
        if (-not $entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw 'BuildDirectory cannot contain a file or linked directory in its path.'
        }
    }
}
if (Test-Path -LiteralPath $buildRoot) { throw "Packaging requires a new BuildDirectory: $buildRoot" }
New-Item -ItemType Directory -Path $buildRoot | Out-Null

$packageRoot = Join-Path $buildRoot 'package\MPaste'
$reportFile = Join-Path $buildRoot 'package-result.json'
$report = [ordered]@{
    schemaVersion = 1
    status = 'running'
    passed = $false
    startedAt = [DateTimeOffset]::Now.ToString('o')
    completedAt = $null
    sourceHead = $null
    sourceDirty = $null
    sourceChanges = @()
    configuration = 'Release'
    quickEnabled = $true
    testsEnabled = $false
    buildDirectory = $buildRoot
    packageDirectory = $packageRoot
    zipPath = $null
    binarySha256 = $null
    bridgeSha256 = $null
    zipSha256 = $null
    desktopAcceptance = 'not_run'
    error = $null
}
$report | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $reportFile -Encoding utf8
$previousPath = $env:PATH
$previousQt = $env:QT_ROOT_DIR
try {
    if (-not $IsWindows) { throw 'Windows packaging requires Windows and PowerShell 7.' }
    $revision = & git -C $repoRoot rev-parse HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Cannot record source revision.' }
    $report.sourceHead = "$revision".Trim()
    $report.sourceChanges = @(& git -C $repoRoot status --short --untracked-files=normal)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot record source status.' }
    $report.sourceDirty = $report.sourceChanges.Count -gt 0

    $ToolchainRoot = [IO.Path]::GetFullPath($ToolchainRoot, $repoRoot)
    $manifest = Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
    foreach ($required in @($manifest.cmake,
        (Join-Path $manifest.qtRoot 'bin\windeployqt.exe'),
        (Join-Path $manifest.qtRoot 'lib\cmake\Qt6Quick\Qt6QuickConfig.cmake'),
        (Join-Path $manifest.qtRoot 'plugins\platforms\qoffscreen.dll'),
        (Join-Path $manifest.mingwBin 'g++.exe'),
        (Join-Path $manifest.mingwBin 'libgcc_s_seh-1.dll'),
        (Join-Path $manifest.mingwBin 'libstdc++-6.dll'),
        (Join-Path $manifest.mingwBin 'libwinpthread-1.dll'))) {
        if (-not (Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing toolchain file: $required" }
    }

    # Reuse the normal configuration entry, including its toolchain and path validation.
    & (Join-Path $PSScriptRoot 'build.ps1') -ToolchainRoot $ToolchainRoot -Configuration Release -WithQuick -ConfigureOnly -BuildDirectory $buildRoot -Parallel $Parallel
    $env:QT_ROOT_DIR = $manifest.qtRoot
    $env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$([IO.Path]::GetDirectoryName($manifest.cmake));$previousPath"
    & $manifest.cmake -S $repoRoot -B $buildRoot -DMPASTE_ENABLE_WINDOWS_DEPLOY=ON "-DMPASTE_MINGW_BIN_DIR=$($manifest.mingwBin)"
    if ($LASTEXITCODE -ne 0) { throw 'CMake deployment configure failed.' }
    & $manifest.cmake --build $buildRoot --target package --parallel $Parallel
    if ($LASTEXITCODE -ne 0) { throw 'CMake package build failed.' }

    foreach ($relativePath in @('MPaste.exe', 'MPasteMcpBridge.exe', 'Qt6Core.dll', 'Qt6Gui.dll',
        'Qt6Widgets.dll', 'Qt6Network.dll', 'Qt6Qml.dll', 'Qt6Quick.dll', 'Qt6QuickControls2.dll',
        'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll',
        'platforms\qwindows.dll', 'platforms\qoffscreen.dll', 'translations\MPaste_zh_CN.qm',
        'qt.conf', 'LICENSE', 'README.md', 'README.txt')) {
        if (-not (Test-Path -LiteralPath (Join-Path $packageRoot $relativePath) -PathType Leaf)) {
            throw "Missing packaged file: $relativePath"
        }
    }
    foreach ($relativePath in @('imageformats', 'qml\QtQuick\Controls\Basic', 'qml\QtQuick\Layouts', 'qml\QtQuick\Effects')) {
        if (-not (Test-Path -LiteralPath (Join-Path $packageRoot $relativePath) -PathType Container)) {
            throw "Missing packaged directory: $relativePath"
        }
    }
    $archives = @(Get-ChildItem -LiteralPath $buildRoot -Filter 'MPaste-*-win64.zip' -File)
    if ($archives.Count -ne 1) { throw 'Expected exactly one Windows portable ZIP in the new build directory.' }
    $report.zipPath = $archives[0].FullName
    # CMake strips the packaged executable, so hash that file rather than the build executable.
    $report.binarySha256 = (Get-FileHash -LiteralPath (Join-Path $packageRoot 'MPaste.exe') -Algorithm SHA256).Hash
    $report.bridgeSha256 = (Get-FileHash -LiteralPath (Join-Path $packageRoot 'MPasteMcpBridge.exe') -Algorithm SHA256).Hash
    $report.zipSha256 = (Get-FileHash -LiteralPath $report.zipPath -Algorithm SHA256).Hash
    $report.status = 'completed'
    $report.passed = $true
} catch {
    $report.status = 'failed'
    $report.error = $_.Exception.Message
    throw
} finally {
    $env:PATH = $previousPath
    $env:QT_ROOT_DIR = $previousQt
    $report.completedAt = [DateTimeOffset]::Now.ToString('o')
    $report | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $reportFile -Encoding utf8
}
Write-Host "Portable ZIP: $($report.zipPath)"
Write-Host "Package result: $reportFile"
