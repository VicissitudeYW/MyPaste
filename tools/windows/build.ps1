# input: A toolchain prepared by bootstrap.ps1 and this source checkout.
# output: A repository-local Widgets or opt-in Quick build; modifies only this process's environment.
# pos: Reproducible Windows source build, independent of the root portable runtime.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [ValidateSet('Debug','Release')][string]$Configuration = 'Debug',
    [ValidateRange(1,64)][int]$Parallel = 4,
    [switch]$WithTests,
    [switch]$WithQuick,
    [switch]$ConfigureOnly,
    [string]$BuildDirectory = 'build'
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
if ([string]::IsNullOrWhiteSpace($BuildDirectory)) { throw 'BuildDirectory must name a directory inside the repository.' }
$buildRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($BuildDirectory, $repoRoot))
if (-not $buildRoot.StartsWith($repoRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'BuildDirectory must be inside the repository and cannot be the repository root.'
}
# Reject linked ancestors before CMake can write through a repository-local alias.
for ($ancestor = $buildRoot; $ancestor -ne $repoRoot; $ancestor = [IO.Path]::GetDirectoryName($ancestor)) {
    if (Test-Path -LiteralPath $ancestor) {
        $entry = Get-Item -LiteralPath $ancestor -Force
        if (-not $entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw 'BuildDirectory cannot contain a file or linked directory in its path.'
        }
    }
}
$manifest = Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
$previousPath = $env:PATH
$previousQt = $env:QT_ROOT_DIR
try {
    $env:QT_ROOT_DIR = $manifest.qtRoot
    $env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$([IO.Path]::GetDirectoryName($manifest.cmake));$previousPath"
    $tests = if ($WithTests) { 'ON' } else { 'OFF' }
    $quick = if ($WithQuick) { 'ON' } else { 'OFF' }
    & $manifest.cmake -S $repoRoot -B $buildRoot -G 'MinGW Makefiles' "-DCMAKE_BUILD_TYPE=$Configuration" "-DMPASTE_QT_ROOT=$($manifest.qtRoot)" -DMPASTE_ENABLE_WINDOWS_DEPLOY=OFF "-DMPASTE_BUILD_TESTS=$tests" "-DMPASTE_ENABLE_QUICK_UI=$quick"
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
    if (-not $ConfigureOnly) {
        & $manifest.cmake --build $buildRoot --parallel $Parallel
        if ($LASTEXITCODE -ne 0) { throw 'CMake build failed' }
    }
} finally {
    $env:PATH = $previousPath
    $env:QT_ROOT_DIR = $previousQt
}
