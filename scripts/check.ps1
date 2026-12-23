# input: Local MyPaste checkout and private Windows toolchain manifest.
# output: Unified Windows aggregate check (incremental build + CTest + git diff --check).
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$BuildDirectory = 'build/visual-contract-release-20261219',
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [ValidateRange(1, 64)][int]$Parallel = 1,
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains')
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$buildRoot = [IO.Path]::GetFullPath($BuildDirectory, $repoRoot)

$manifestPath = Join-Path $ToolchainRoot 'mypaste-toolchain.json'
if (-not (Test-Path -LiteralPath $manifestPath)) {
    throw "Missing toolchain manifest: $manifestPath"
}
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
$cmakeDir = [IO.Path]::GetDirectoryName($manifest.cmake)
$ctest = Join-Path $cmakeDir 'ctest.exe'

$previousPath = $env:PATH
$previousQt = $env:QT_ROOT_DIR
try {
    $env:QT_ROOT_DIR = $manifest.qtRoot
    $env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$cmakeDir;$previousPath"

    if (Test-Path -LiteralPath (Join-Path $buildRoot 'CMakeCache.txt')) {
        & $manifest.cmake --build $buildRoot --parallel $Parallel
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } else {
        & (Join-Path $repoRoot 'tools\windows\build.ps1') `
            -Configuration $Configuration -WithTests -WithQuick `
            -Parallel $Parallel -BuildDirectory $BuildDirectory
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    & $ctest --test-dir $buildRoot --output-on-failure --parallel
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    & git -C $repoRoot diff --check
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
    $env:PATH = $previousPath
    $env:QT_ROOT_DIR = $previousQt
}
