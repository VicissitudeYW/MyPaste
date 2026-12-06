# input: Local Qt/MinGW manifest and real LinkPreviewPane/UrlTidy sources.
# output: Standalone QtTest executable and hidden offscreen artifacts in the selected build directory.
# pos: P04q component runner, independent of clipboard/profile services.
# update: Keep tst_linkPreviewWrapping.cpp and docs/verification/p04q-link-long-token.md in sync.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [string]$BuildDirectory = 'build/p04q/source-component',
    [string]$LinkPreviewSource = 'widget/LinkPreviewPane.cpp'
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$buildRoot = [IO.Path]::GetFullPath($BuildDirectory, $repoRoot)
if (-not $buildRoot.StartsWith($repoRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'BuildDirectory must stay inside this repository.'
}
$source = [IO.Path]::GetFullPath($LinkPreviewSource, $repoRoot)
$manifest = Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
$qt = $manifest.qtRoot
$compiler = Join-Path $manifest.mingwBin 'g++.exe'
$environmentKeys = @('PATH', 'QT_QPA_PLATFORM', 'QT_QPA_PLATFORM_PLUGIN_PATH', 'QT_QUICK_BACKEND', 'MPASTE_P04Q_ARTIFACT_DIR')
$originalEnvironment = @{}
foreach ($key in $environmentKeys) { $originalEnvironment[$key] = [Environment]::GetEnvironmentVariable($key, 'Process') }
$process = $null
try {
    New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null
    $env:PATH = "$($manifest.mingwBin);$qt\bin;$env:PATH"
    $env:QT_QPA_PLATFORM = 'offscreen'
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = "$qt/plugins/platforms"
    $env:QT_QUICK_BACKEND = 'software'
    $env:MPASTE_P04Q_ARTIFACT_DIR = $buildRoot
    & "$qt/bin/moc.exe" "$repoRoot/widget/LinkPreviewPane.h" -o "$buildRoot/moc_LinkPreviewPane.cpp"
    if ($LASTEXITCODE -ne 0) { throw 'LinkPreviewPane moc failed.' }
    & "$qt/bin/moc.exe" "$PSScriptRoot/tst_linkPreviewWrapping.cpp" -o "$buildRoot/tst_linkPreviewWrapping.moc"
    if ($LASTEXITCODE -ne 0) { throw 'Test moc failed.' }
    $arguments = @('-std=c++17', '-O0', '-g', '-DQT_WIDGETS_LIB', '-DQT_GUI_LIB', "-I$repoRoot", "-I$repoRoot/widget", "-I$buildRoot",
        "-I$qt/include", "-I$qt/include/QtCore", "-I$qt/include/QtGui", "-I$qt/include/QtWidgets", "-I$qt/include/QtTest",
        "$PSScriptRoot/tst_linkPreviewWrapping.cpp", $source, "$repoRoot/utils/UrlTidy.cpp", "$buildRoot/moc_LinkPreviewPane.cpp",
        "-L$qt/lib", '-lQt6Widgets', '-lQt6Gui', '-lQt6Test', '-lQt6Core', '-o', "$buildRoot/link_preview_wrapping.exe")
    & $compiler @arguments *> "$buildRoot/compile.log"
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed. See $buildRoot/compile.log" }
    $started = [DateTimeOffset]::Now
    $process = Start-Process -FilePath "$buildRoot/link_preview_wrapping.exe" -ArgumentList @('-o', "`"$buildRoot/contracts.txt,txt`"") `
        -WindowStyle Hidden -RedirectStandardOutput "$buildRoot/stdout.txt" -RedirectStandardError "$buildRoot/stderr.txt" -PassThru
    if (-not $process.WaitForExit(120000)) { throw 'P04q contracts exceeded 120 seconds.' }
    $result = [ordered]@{ pid = $process.Id; exitCode = $process.ExitCode; exited = $process.HasExited;
        started = $started.ToString('o'); finished = [DateTimeOffset]::Now.ToString('o');
        source = $source; sourceSha256 = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash;
        testSha256 = (Get-FileHash -LiteralPath "$PSScriptRoot/tst_linkPreviewWrapping.cpp" -Algorithm SHA256).Hash;
        binarySha256 = (Get-FileHash -LiteralPath "$buildRoot/link_preview_wrapping.exe" -Algorithm SHA256).Hash }
    $result | ConvertTo-Json | Set-Content -LiteralPath "$buildRoot/result.json" -Encoding utf8
    Get-Content -LiteralPath "$buildRoot/contracts.txt"
    $result | ConvertTo-Json
    if ($process.ExitCode -ne 0) { throw 'P04q contracts failed. See contracts.txt.' }
} finally {
    if ($process -and -not $process.HasExited) { Stop-Process -Id $process.Id; $process.WaitForExit() }
    foreach ($key in $environmentKeys) { [Environment]::SetEnvironmentVariable($key, $originalEnvironment[$key], 'Process') }
}
