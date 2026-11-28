# input: A toolchain prepared by bootstrap.ps1 and this source checkout.
# output: A Debug build under build/; modifies only this process's environment.
# pos: Reproducible Windows source build, independent of the root portable runtime.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [ValidateSet('Debug','Release')][string]$Configuration = 'Debug',
    [ValidateRange(1,64)][int]$Parallel = 4,
    [switch]$WithTests,
    [switch]$ConfigureOnly
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$manifest = Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
$previousPath = $env:PATH
$previousQt = $env:QT_ROOT_DIR
try {
    $env:QT_ROOT_DIR = $manifest.qtRoot
    $env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$([IO.Path]::GetDirectoryName($manifest.cmake));$previousPath"
    $tests = if ($WithTests) { 'ON' } else { 'OFF' }
    & $manifest.cmake -S $repoRoot -B (Join-Path $repoRoot 'build') -G 'MinGW Makefiles' "-DCMAKE_BUILD_TYPE=$Configuration" "-DMPASTE_QT_ROOT=$($manifest.qtRoot)" -DMPASTE_ENABLE_WINDOWS_DEPLOY=OFF "-DMPASTE_BUILD_TESTS=$tests"
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
    if (-not $ConfigureOnly) {
        & $manifest.cmake --build (Join-Path $repoRoot 'build') --parallel $Parallel
        if ($LASTEXITCODE -ne 0) { throw 'CMake build failed' }
    }
} finally {
    $env:PATH = $previousPath
    $env:QT_ROOT_DIR = $previousQt
}
