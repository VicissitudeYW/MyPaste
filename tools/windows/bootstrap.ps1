# input: Official Qt/CMake archives, an existing 7z-compatible extractor, and a local toolchain directory.
# output: Pinned Qt/MinGW/CMake with opt-in QML/Quick components and a verified archive manifest.
# pos: Windows development toolchain preparation; never writes application configuration or the repository runtime.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [string]$SevenZip = '7z',
    [switch]$KeepDownloads,
    [switch]$WithQuick
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$ToolchainRoot = [IO.Path]::GetFullPath($ToolchainRoot)
$downloadRoot = Join-Path $ToolchainRoot 'downloads'
$downloadMarker = Join-Path $downloadRoot '.mypaste-owned-cache'
$qtRoot = Join-Path $ToolchainRoot 'Qt'
$qtPrefix = Join-Path $qtRoot '6.11.2\mingw_64'
$mingwBin = Join-Path $qtRoot 'Tools\mingw1310_64\bin'
$cmakeRoot = Join-Path $ToolchainRoot 'cmake-3.31.6-windows-x86_64'
$manifestPath = Join-Path $ToolchainRoot 'mypaste-toolchain.json'

$extractor = (Get-Command $SevenZip -ErrorAction Stop).Source
if ((Test-Path -LiteralPath $downloadRoot) -and -not (Test-Path -LiteralPath $downloadMarker)) {
    throw "Refusing to use an existing download directory without MyPaste ownership: $downloadRoot"
}
New-Item -ItemType Directory -Force $ToolchainRoot,$downloadRoot | Out-Null
Set-Content -LiteralPath $downloadMarker -Value 'MyPaste toolchain archive cache; disposable after a successful bootstrap.' -Encoding utf8

function Read-RemoteText([string]$Uri) {
    $response = Invoke-WebRequest -Uri $Uri -MaximumRetryCount 3 -RetryIntervalSec 3
    if ($response.Content -is [byte[]]) { return [Text.Encoding]::UTF8.GetString($response.Content) }
    return [string]$response.Content
}

function Get-VerifiedArchive([string]$Uri, [string]$Algorithm, [string]$Expected) {
    $archivePath = Join-Path $downloadRoot ([IO.Path]::GetFileName($Uri))
    $Expected = $Expected.Trim().Split(' ')[0].ToLowerInvariant()
    $cachedValid = (Test-Path -LiteralPath $archivePath) -and
        ((Get-FileHash -LiteralPath $archivePath -Algorithm $Algorithm).Hash.ToLowerInvariant() -eq $Expected)
    if (-not $cachedValid) {
        Write-Host "Downloading $([IO.Path]::GetFileName($Uri))"
        Invoke-WebRequest -Uri $Uri -OutFile $archivePath -MaximumRetryCount 3 -RetryIntervalSec 3
    }
    $actual = (Get-FileHash -LiteralPath $archivePath -Algorithm $Algorithm).Hash.ToLowerInvariant()
    if ($actual -ne $Expected) { throw "$Algorithm mismatch for $archivePath" }
    return $archivePath
}

$qtRepository = 'https://download.qt.io/online/qtsdkrepository/windows_x86/desktop'
$qtPackage = "$qtRepository/qt6_6112/qt6_6112_mingw/qt.qt6.6112.win64_mingw"
$stamp = '6.11.2-0-202608131017'
$suffix = 'Windows-Windows_11_24H2-Mingw-Windows-Windows_11_24H2-X86_64.7z'
$packages = @(
    @{ Uri = "$qtPackage/${stamp}qtbase-$suffix"; Destination = $qtPrefix; Probe = 'lib\cmake\Qt6\Qt6Config.cmake' },
    @{ Uri = "$qtPackage/${stamp}qtsvg-$suffix"; Destination = $qtPrefix; Probe = 'lib\cmake\Qt6Svg\Qt6SvgConfig.cmake' },
    @{ Uri = "$qtPackage/${stamp}qttools-$suffix"; Destination = $qtPrefix; Probe = 'bin\lrelease.exe' },
    @{ Uri = "$qtPackage/${stamp}qttranslations-$suffix"; Destination = $qtPrefix; Probe = 'translations\qtbase_zh_CN.qm' },
    @{ Uri = "$qtPackage/${stamp}MinGW-w64-x86_64-13.1.0-release-posix-seh-msvcrt-rt_v11-rev1-runtime.7z"; Destination = "$qtPrefix\bin"; Probe = 'libstdc++-6.dll' },
    @{ Uri = "$qtPackage/${stamp}d3dcompiler_47-x64.7z"; Destination = "$qtPrefix\bin"; Probe = 'd3dcompiler_47.dll' },
    @{ Uri = "$qtPackage/${stamp}opengl32sw-64-mesa_11_2_2-signed_sha256.7z"; Destination = "$qtPrefix\bin"; Probe = 'opengl32sw.dll' },
    @{ Uri = "$qtRepository/tools_mingw1310/qt.tools.win64_mingw1310/13.1.0-202407240918mingw1310.7z"; Destination = $qtRoot; Probe = 'Tools\mingw1310_64\bin\g++.exe' }
)

# Qt Declarative contains Qml, Quick, QuickControls2 and their QML modules.
# This opt-in only extends the pinned developer toolchain, not the root runtime.
if ($WithQuick) {
    $packages += @{ Uri = "$qtPackage/${stamp}qtdeclarative-$suffix"; Destination = $qtPrefix; Probe = 'lib\cmake\Qt6Quick\Qt6QuickConfig.cmake' }
}
$previous = @{}
if (Test-Path -LiteralPath $manifestPath) {
    $existingManifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    foreach ($entry in $existingManifest.archives) { $previous[$entry.uri] = $entry }
}
$archiveRecords = @()
foreach ($package in $packages) {
    $probePath = Join-Path $package.Destination $package.Probe
    if ($previous.ContainsKey($package.Uri) -and (Test-Path -LiteralPath $probePath)) {
        Write-Host "Reusing $($package.Probe)"
        $archiveRecords += $previous[$package.Uri]
        continue
    }
    $expected = Read-RemoteText ($package.Uri + '.sha1')
    $archivePath = Get-VerifiedArchive $package.Uri 'SHA1' $expected
    New-Item -ItemType Directory -Force $package.Destination | Out-Null
    & $extractor x $archivePath "-o$($package.Destination)" -y -bso0 -bsp0
    if ($LASTEXITCODE -ne 0) { throw "Archive extraction failed: $archivePath" }
    if (-not (Test-Path -LiteralPath $probePath)) { throw "Missing expected installed file: $probePath" }
    $archiveRecords += [pscustomobject]@{
        uri = $package.Uri
        sha1 = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA1).Hash.ToLowerInvariant()
        sha256 = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    # Keep completed archive records even if a later download fails.
    @{ archives = $archiveRecords } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $manifestPath -Encoding utf8
}

$cmakeUri = 'https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-windows-x86_64.zip'
$cmakeSha256 = 'd163cd3ab4959b0a53fa8988f2ddbd2e6c501658201e6a154386bad9dbe4f836'
if (-not (Test-Path -LiteralPath (Join-Path $cmakeRoot 'bin\cmake.exe'))) {
    $cmakeArchive = Get-VerifiedArchive $cmakeUri 'SHA256' $cmakeSha256
    & $extractor x $cmakeArchive "-o$ToolchainRoot" -y -bso0 -bsp0
    if ($LASTEXITCODE -ne 0) { throw 'CMake extraction failed' }
    if (-not (Test-Path -LiteralPath (Join-Path $cmakeRoot 'bin\cmake.exe'))) { throw 'CMake executable is missing after extraction' }
}
$archiveRecords += [pscustomobject]@{ uri = $cmakeUri; sha256 = $cmakeSha256 }
# Preserve verified optional component records when later running the base bootstrap.
$recordedUris = @($archiveRecords | ForEach-Object { $_.uri })
foreach ($entry in $previous.Values) {
    if ($entry.uri -notin $recordedUris -and $entry.uri -ne $cmakeUri) { $archiveRecords += $entry }
}
$manifest = [ordered]@{
    qtVersion = '6.11.2'
    mingwVersion = '13.1.0'
    cmakeVersion = '3.31.6'
    qtRoot = $qtPrefix
    mingwBin = $mingwBin
    cmake = (Join-Path $cmakeRoot 'bin\cmake.exe')
    archives = $archiveRecords
}
$manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $manifestPath -Encoding utf8

& (Join-Path $mingwBin 'g++.exe') --version | Select-Object -First 1
if ($LASTEXITCODE -ne 0) { throw 'MinGW compiler version check failed' }
& $manifest.cmake --version | Select-Object -First 1
if ($LASTEXITCODE -ne 0) { throw 'CMake version check failed' }
$previousBootstrapPath = $env:PATH
try {
    $env:PATH = "$mingwBin;$qtPrefix\bin;$previousBootstrapPath"
    & (Join-Path $qtPrefix 'bin\qmake.exe') -query QT_VERSION
    if ($LASTEXITCODE -ne 0) { throw 'Qt version check failed' }
} finally {
    $env:PATH = $previousBootstrapPath
}
if (-not $KeepDownloads) {
    $expectedDownloadPath = [IO.Path]::GetFullPath((Join-Path $ToolchainRoot 'downloads'))
    $downloadDirectory = Get-Item -LiteralPath $downloadRoot
    if ($downloadRoot -ne $expectedDownloadPath -or
        -not $downloadRoot.StartsWith($ToolchainRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) -or
        $downloadDirectory.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint) -or
        -not (Test-Path -LiteralPath $downloadMarker)) {
        throw 'Refusing to clean a download directory outside the toolchain root'
    }
    Remove-Item -LiteralPath $downloadRoot -Recurse -Force
}
Write-Host "Toolchain ready: $manifestPath"
