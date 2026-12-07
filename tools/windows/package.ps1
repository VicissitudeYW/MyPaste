# input: The bootstrap toolchain manifest, checked-in QtBase, QtDeclarative and QtSvg originals with module provenance and this source checkout with Qt Quick.
# output: Release portable, matching project-source and Qt-source ZIPs with verified supplier association and a delivery index.
# pos: Windows portable packaging through build.ps1 configuration and the CMake package target.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [ValidateRange(1,64)][int]$Parallel = 4,
    [string]$BuildDirectory = ('build/p15a-release-' + [DateTime]::Now.ToString('yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)),
    [string]$QtSourceRoot = ''
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'source-snapshot.ps1')
. (Join-Path $PSScriptRoot 'qt-source-delivery.ps1')

function Assert-UnlinkedPath {
    param([string]$Path)
    $ancestors = [Collections.Generic.List[string]]::new()
    $volumeRoot = [IO.Path]::GetPathRoot($Path)
    for ($current = $Path; $current; $current = [IO.Path]::GetDirectoryName($current)) {
        $ancestors.Add($current)
        if ($current.Length -le $volumeRoot.Length) { break }
    }
    for ($index = $ancestors.Count - 1; $index -ge 0; $index--) {
        $current = $ancestors[$index]
        try { $entry = Get-Item -LiteralPath $current -Force -ErrorAction Stop }
        catch [System.Management.Automation.ItemNotFoundException] { return }
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Linked licensing path is not allowed: $current"
        }
        if ($index -gt 0 -and -not $entry.PSIsContainer) {
            throw "Licensing path ancestor is not a directory: $current"
        }
    }
}

function Resolve-LicensingPath {
    param([string]$Root, [string]$RelativePath)
    if ([string]::IsNullOrEmpty($RelativePath) -or $RelativePath -match '[\\:\t\r\n]') {
        throw "Invalid licensing relative path: $RelativePath"
    }
    foreach ($segment in $RelativePath.Split('/')) {
        if (-not $segment -or $segment -in @('.', '..') -or $segment.EndsWith('.') -or
            $segment.EndsWith(' ') -or $segment.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0) {
            throw "Invalid licensing path segment: $RelativePath"
        }
    }
    $resolved = [IO.Path]::GetFullPath((Join-Path $Root $RelativePath))
    if (-not $resolved.StartsWith($Root + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Licensing path escapes its declared root: $RelativePath"
    }
    Assert-UnlinkedPath $resolved
    return $resolved
}

function Get-UnlinkedFileInventory {
    param([string]$Directory)
    Assert-UnlinkedPath $Directory
    if (-not (Test-Path -LiteralPath $Directory -PathType Container)) {
        throw "Licensing inventory root is not a directory: $Directory"
    }
    $files = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::OrdinalIgnoreCase)
    $pending = [Collections.Generic.Stack[string]]::new()
    $pending.Push($Directory)
    while ($pending.Count -gt 0) {
        foreach ($entry in Get-ChildItem -LiteralPath $pending.Pop() -Force) {
            if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw "Linked licensing inventory entry is not allowed: $($entry.FullName)"
            }
            if ($entry.PSIsContainer) { $pending.Push($entry.FullName); continue }
            $relativePath = [IO.Path]::GetRelativePath($Directory, $entry.FullName).Replace('\', '/')
            if (-not $files.TryAdd($relativePath, $entry.FullName)) {
                throw "Duplicate licensing inventory path: $relativePath"
            }
        }
    }
    return ,$files
}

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
$projectSourceRoot = Join-Path $buildRoot 'source/MPaste'
$actualBuildRoot = Join-Path $projectSourceRoot 'build'
$sourceManifestPath = Join-Path $buildRoot 'source-files.json'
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
    actualBuildDirectory = $actualBuildRoot
    sourceSnapshotDirectory = $projectSourceRoot
    sourceManifestPath = $sourceManifestPath
    sourceManifestSha256 = $null
    sourceArchivePath = $null
    sourceArchiveSha256 = $null
    sourceBindingPath = $null
    sourceBindingSha256 = $null
    qtSourceCollectionDirectory = $null
    qtSourceArchivePath = $null
    qtSourceArchiveSha256 = $null
    qtSourceManifestPath = $null
    qtSourceManifestSha256 = $null
    deliveryIndexPath = $null
    deliveryIndexSha256 = $null
    packageDirectory = $packageRoot
    zipPath = $null
    binarySha256 = $null
    bridgeSha256 = $null
    zipSha256 = $null
    licensingMaterialsStatus = $null
    licensingMaterialCount = $null
    licensingPayloadCount = $null
    licensingMissingMaterials = @()
    licensingMaterialsManifestSha256 = $null
    desktopAcceptance = 'not_run'
    error = $null
}
$report | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $reportFile -Encoding utf8
$previousPath = $env:PATH
$previousQt = $env:QT_ROOT_DIR
try {
    if (-not $IsWindows) { throw 'Windows packaging requires Windows and PowerShell 7.' }
    $snapshot = New-MyPasteSourceSnapshot -RepositoryRoot $repoRoot -DestinationRoot $projectSourceRoot -ManifestPath $sourceManifestPath
    $report.sourceHead = $snapshot.head
    $report.sourceChanges = @($snapshot.changes)
    $report.sourceDirty = $snapshot.dirty
    $report.sourceManifestSha256 = (Get-FileHash -LiteralPath $sourceManifestPath -Algorithm SHA256).Hash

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

    # Build only the captured sources through their unchanged normal build entry.
    & (Join-Path $projectSourceRoot 'tools/windows/build.ps1') -ToolchainRoot $ToolchainRoot -Configuration Release -WithQuick -ConfigureOnly -BuildDirectory $actualBuildRoot -Parallel $Parallel
    $env:QT_ROOT_DIR = $manifest.qtRoot
    $env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$([IO.Path]::GetDirectoryName($manifest.cmake));$previousPath"
    & $manifest.cmake -S $projectSourceRoot -B $actualBuildRoot -DMPASTE_ENABLE_WINDOWS_DEPLOY=ON "-DMPASTE_MINGW_BIN_DIR=$($manifest.mingwBin)"
    if ($LASTEXITCODE -ne 0) { throw 'CMake deployment configure failed.' }
    & $manifest.cmake --build $actualBuildRoot --target package --parallel $Parallel
    if ($LASTEXITCODE -ne 0) { throw 'CMake package build failed.' }

    $null = Get-UnlinkedFileInventory (Join-Path $actualBuildRoot 'package/MPaste')
    Copy-Item -LiteralPath (Join-Path $actualBuildRoot 'package') -Destination $buildRoot -Recurse
    Copy-Item -LiteralPath (Join-Path $actualBuildRoot 'CMakeCache.txt') -Destination (Join-Path $buildRoot 'CMakeCache.txt')
    $builtArchives = @(Get-ChildItem -LiteralPath $actualBuildRoot -Filter 'MPaste-*-win64.zip' -File)
    if ($builtArchives.Count -ne 1) { throw 'Expected exactly one portable ZIP from the captured source build.' }
    Copy-Item -LiteralPath $builtArchives[0].FullName -Destination $buildRoot

    $packageFiles = Get-UnlinkedFileInventory $packageRoot
    foreach ($relativePath in @('MPaste.exe', 'MPasteMcpBridge.exe', 'Qt6Core.dll', 'Qt6Gui.dll',
        'Qt6Widgets.dll', 'Qt6Network.dll', 'Qt6Qml.dll', 'Qt6Quick.dll', 'Qt6QuickControls2.dll',
        'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll',
        'platforms\qwindows.dll', 'platforms\qoffscreen.dll', 'translations\MPaste_zh_CN.qm',
        'qt.conf', 'LICENSE', 'README.md', 'README.txt', 'THIRD_PARTY_NOTICES.md',
        'licenses/STATUS.md', 'licenses/materials.tsv', 'licenses/payload-sha256.tsv')) {
        if (-not (Test-Path -LiteralPath (Join-Path $packageRoot $relativePath) -PathType Leaf)) {
            throw "Missing packaged file: $relativePath"
        }
    }
    foreach ($relativePath in @('imageformats', 'qml\QtQuick\Controls\Basic', 'qml\QtQuick\Layouts', 'qml\QtQuick\Effects')) {
        if (-not (Test-Path -LiteralPath (Join-Path $packageRoot $relativePath) -PathType Container)) {
            throw "Missing packaged directory: $relativePath"
        }
    }

    $qtRoot = [string]$manifest.qtRoot
    $mingwBin = [string]$manifest.mingwBin
    foreach ($root in @($qtRoot, $mingwBin)) {
        if (-not [IO.Path]::IsPathFullyQualified($root)) { throw 'Licensing source roots must be absolute.' }
        Assert-UnlinkedPath $root
        if (-not (Test-Path -LiteralPath $root -PathType Container)) { throw "Missing licensing source root: $root" }
    }
    $qtRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($qtRoot))
    $mingwRoot = [IO.Path]::GetDirectoryName([IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($mingwBin)))
    $expectedSources = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::OrdinalIgnoreCase)
    $expectedMissing = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $qtMaterialSources = @('sbom/qtbase-6.11.2.spdx.json', 'sbom/qtdeclarative-6.11.2.spdx.json',
        'sbom/qtsvg-6.11.2.spdx.json', 'config_qtbase.opt', 'config_qtbase.summary',
        'config_qtdeclarative.opt', 'config_qtdeclarative.summary',
        'config_qtsvg.opt', 'config_qtsvg.summary', 'mkspecs/qconfig.pri',
        'include/QtZlib/zlib.h', 'include/QtPng/png.h')
    foreach ($sourceRelativePath in $qtMaterialSources) {
        $sourcePath = Resolve-LicensingPath $qtRoot $sourceRelativePath
        if (Test-Path -LiteralPath $sourcePath -PathType Leaf) {
            $expectedSources.Add("qt/$sourceRelativePath", $sourcePath)
        } elseif (Test-Path -LiteralPath $sourcePath) {
            throw "Expected Qt material is not a file: $sourceRelativePath"
        } else { [void]$expectedMissing.Add("qt/$sourceRelativePath") }
    }
    foreach ($sourceDirectory in @('licenses/gcc', 'licenses/winpthreads', 'licenses/mingw-w64')) {
        $sourcePath = Resolve-LicensingPath $mingwRoot $sourceDirectory
        if (Test-Path -LiteralPath $sourcePath -PathType Container) {
            $sourceFiles = Get-UnlinkedFileInventory $sourcePath
            foreach ($entry in $sourceFiles.GetEnumerator()) {
                $expectedSources.Add("mingw/$sourceDirectory/$($entry.Key)", $entry.Value)
            }
        } elseif (Test-Path -LiteralPath $sourcePath) {
            throw "Expected MinGW material source is not a directory: $sourceDirectory"
        } else { [void]$expectedMissing.Add("mingw/$sourceDirectory") }
    }

    $qtbaseSourcePrefix = 'third_party/licenses/qtbase-6.11.2/'
    $qtbaseCommit = 'ef55f427f2c8b410d34f8a7681020a3000cf6866'
    $qtbaseLicensePaths = @(
        'LICENSES/GPL-2.0-only.txt',
        'LICENSES/GPL-3.0-only.txt',
        'LICENSES/LGPL-3.0-only.txt',
        'src/3rdparty/libjpeg/LICENSE',
        'src/3rdparty/libjpeg/ijg-license.txt',
        'src/3rdparty/libjpeg/README.ijg',
        'src/3rdparty/libjpeg/COPYRIGHT.txt',
        'src/3rdparty/libjpeg/qt_attribution.json',
        'LICENSES/Apache-2.0.txt',
        'LICENSES/CC0-1.0.txt',
        'LICENSES/LicenseRef-SHA1-Public-Domain.txt',
        'LICENSES/Unicode-3.0.txt',
        'src/3rdparty/D3D12MemoryAllocator/LICENSE.txt',
        'src/3rdparty/D3D12MemoryAllocator/qt_attribution.json',
        'src/3rdparty/VulkanMemoryAllocator/LICENSE.txt',
        'src/3rdparty/VulkanMemoryAllocator/qt_attribution.json',
        'src/3rdparty/blake2/COPYING',
        'src/3rdparty/blake2/qt_attribution.json',
        'src/3rdparty/double-conversion/LICENSE',
        'src/3rdparty/double-conversion/qt_attribution.json',
        'src/3rdparty/easing/LICENSE',
        'src/3rdparty/easing/qt_attribution.json',
        'src/3rdparty/emoji-segmenter/emoji_presentation_scanner.c',
        'src/3rdparty/emoji-segmenter/qt_attribution.json',
        'src/3rdparty/freetype/BDF-LICENSE.txt',
        'src/3rdparty/freetype/LICENSE.txt',
        'src/3rdparty/freetype/PCF-LICENSE.txt',
        'src/3rdparty/freetype/ZLIB-LICENSE.txt',
        'src/3rdparty/freetype/docs/FTL.TXT',
        'src/3rdparty/freetype/docs/GPLv2.TXT',
        'src/3rdparty/freetype/include/freetype/internal/fthash.h',
        'src/3rdparty/freetype/qt_attribution.json',
        'src/3rdparty/freetype/src/base/fthash.c',
        'src/3rdparty/freetype/src/bdf/README',
        'src/3rdparty/freetype/src/gzip/zlib.h',
        'src/3rdparty/freetype/src/pcf/README',
        'src/3rdparty/harfbuzz-ng/AUTHORS',
        'src/3rdparty/harfbuzz-ng/COPYING',
        'src/3rdparty/harfbuzz-ng/config.h',
        'src/3rdparty/harfbuzz-ng/qt_attribution.json',
        'src/3rdparty/harfbuzz-ng/src/OT/Color/COLR/colrv1-depend.hh',
        'src/3rdparty/icc/LICENSE.txt',
        'src/3rdparty/icc/qt_attribution.json',
        'src/3rdparty/libpng/LICENSE',
        'src/3rdparty/libpng/qt_attribution.json',
        'src/3rdparty/libpsl/PSL-LICENSE.txt',
        'src/3rdparty/libpsl/qt_attribution.json',
        'src/3rdparty/libpsl/src/LICENSE.chromium',
        'src/3rdparty/md4/md4.cpp',
        'src/3rdparty/md4/md4.h',
        'src/3rdparty/md4/qt_attribution.json',
        'src/3rdparty/md4c/LICENSE.md',
        'src/3rdparty/md4c/qt_attribution.json',
        'src/3rdparty/md5/md5.cpp',
        'src/3rdparty/md5/md5.h',
        'src/3rdparty/md5/qt_attribution.json',
        'src/3rdparty/pcre2/AUTHORS.md',
        'src/3rdparty/pcre2/LICENCE.md',
        'src/3rdparty/pcre2/LICENSE-SLJIT',
        'src/3rdparty/pcre2/qt_attribution.json',
        'src/3rdparty/rfc6234/LICENSE',
        'src/3rdparty/rfc6234/qt_attribution.json',
        'src/3rdparty/sha1/qt_attribution.json',
        'src/3rdparty/sha1/sha1.cpp',
        'src/3rdparty/sha3/BRG_ENDIAN_LICENSE',
        'src/3rdparty/sha3/CC0_LICENSE',
        'src/3rdparty/sha3/qt_attribution.json',
        'src/3rdparty/siphash/qt_attribution.json',
        'src/3rdparty/siphash/siphash.cpp',
        'src/3rdparty/tinycbor/LICENSE',
        'src/3rdparty/tinycbor/qt_attribution.json',
        'src/3rdparty/wintab/pktdef.h',
        'src/3rdparty/wintab/qt_attribution.json',
        'src/3rdparty/wintab/wintab.h',
        'src/3rdparty/zlib/LICENSE',
        'src/3rdparty/zlib/qt_attribution.json',
        'src/corelib/global/qexpected_p.h',
        'src/corelib/global/qt_attribution.json',
        'src/corelib/mimetypes/3rdparty/qt_attribution.json',
        'src/corelib/text/qt_attribution.json',
        'src/gui/opengl/LICENSE.KHRONOS.txt',
        'src/gui/opengl/qt_attribution.json',
        'src/gui/painting/LICENSE.QIMAGETRANSFORM.txt',
        'src/gui/painting/LICENSE.XCONSORTIUM.txt',
        'src/gui/painting/qt_attribution.json',
        'src/gui/painting/qimagescale.cpp',
        'src/gui/rhi/LICENSE.MiniEngine.txt',
        'src/gui/rhi/qt_attribution.json',
        'src/gui/text/LICENSE.AGLFN.txt',
        'src/gui/text/qt_attribution.json',
        'src/gui/vulkan/LICENSE.txt',
        'src/gui/vulkan/qt_attribution.json',
        'util/gradientgen/LICENSE.WEBGRADIENTS.txt',
        'util/gradientgen/qt_attribution.json'
    )
    $qtdeclarativeLicensePaths = @(
        'LICENSES/Unlicense.txt',
        'src/3rdparty/masm/assembler/MacroAssemblerX86_64.h',
        'src/3rdparty/masm/disassembler/udis86/udis86.h',
        'src/3rdparty/masm/LICENSE',
        'src/3rdparty/masm/qt_attribution.json',
        'src/3rdparty/masm/REUSE.toml',
        'src/3rdparty/masm/yarr/YarrErrorCode.cpp',
        'src/3rdparty/yoga/LICENSE',
        'src/3rdparty/yoga/qt_attribution.json',
        'src/3rdparty/yoga/REUSE.toml',
        'src/3rdparty/yoga/Yoga.h'
    )
    $qtsvgLicensePaths = @(
        'src/svg/LICENSE.XSVG.txt',
        'src/svg/qt_attribution.json',
        'src/svg/REUSE.toml'
    )
    $repoModules = @(
        @{ name = 'qtbase'; label = 'QtBase'; sourcePrefix = $qtbaseSourcePrefix; commit = $qtbaseCommit; paths = $qtbaseLicensePaths },
        @{ name = 'qtdeclarative'; label = 'QtDeclarative'; sourcePrefix = 'third_party/licenses/qtdeclarative-6.11.2/'; commit = '4e3399c26ec57246c08de019cfcbda8d23604cfa'; paths = $qtdeclarativeLicensePaths },
        @{ name = 'qtsvg'; label = 'QtSvg'; sourcePrefix = 'third_party/licenses/qtsvg-6.11.2/'; commit = '17ca512f903f935282ebeca496aac5d11ba4199a'; paths = $qtsvgLicensePaths }
    )
    $repoMaterialSources = @()
    foreach ($module in $repoModules) {
        $moduleMaterialSources = @($module.paths + 'SOURCES.tsv' | ForEach-Object { $module.sourcePrefix + $_ })
        $repoMaterialSources += $moduleMaterialSources
        foreach ($sourceRelativePath in $moduleMaterialSources) {
            $sourcePath = Resolve-LicensingPath $projectSourceRoot $sourceRelativePath
            if (Test-Path -LiteralPath $sourcePath -PathType Leaf) {
                $expectedSources.Add("repo/$sourceRelativePath", $sourcePath)
            } elseif (Test-Path -LiteralPath $sourcePath) {
                throw "Expected repository material is not a file: $sourceRelativePath"
            } else { [void]$expectedMissing.Add("repo/$sourceRelativePath") }
        }
        $provenancePath = Resolve-LicensingPath $projectSourceRoot ($module.sourcePrefix + 'SOURCES.tsv')
        if (Test-Path -LiteralPath $provenancePath -PathType Leaf) {
            $provenanceLines = @(Get-Content -LiteralPath $provenancePath -Encoding utf8)
            if ($provenanceLines.Count -ne ($module.paths.Count + 1) -or $provenanceLines[0] -cne "Path`tCommit`tUrl`tBytes`tSha256") {
                throw "Invalid $($module.label) provenance TSV header or record count."
            }
            $provenancePaths = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
            foreach ($line in $provenanceLines | Select-Object -Skip 1) {
                $fields = $line.Split("`t")
                if ($fields.Count -ne 5) { throw "Malformed $($module.label) provenance row." }
                $relativePath, $commit, $url, $bytes, $sha256 = $fields
                $expectedUrl = "https://code.qt.io/cgit/qt/$($module.name).git/plain/${relativePath}?id=$($module.commit)"
                if ($relativePath -cnotin $module.paths -or -not $provenancePaths.Add($relativePath) -or
                    $commit -cne $module.commit -or $url -cne $expectedUrl -or
                    $bytes -cnotmatch '^[0-9]+$' -or $sha256 -cnotmatch '^[0-9a-f]{64}$') {
                    throw "Invalid $($module.label) provenance record: $relativePath"
                }
                $sourcePath = Resolve-LicensingPath $projectSourceRoot ($module.sourcePrefix + $relativePath)
                if (Test-Path -LiteralPath $sourcePath -PathType Leaf) {
                    if ((Get-Item -LiteralPath $sourcePath).Length.ToString([Globalization.CultureInfo]::InvariantCulture) -cne $bytes -or
                        (Get-FileHash -LiteralPath $sourcePath -Algorithm SHA256).Hash -ine $sha256) {
                        throw "$($module.label) material differs from provenance: $relativePath"
                    }
                }
            }
        }
    }

    $materialsPath = Resolve-LicensingPath $packageRoot 'licenses/materials.tsv'
    $materialsLines = @(Get-Content -LiteralPath $materialsPath -Encoding utf8)
    if ($materialsLines.Count -eq 0 -or $materialsLines[0] -cne "Kind`tSourceRelativePath`tPackageRelativePath`tSha256") {
        throw 'Invalid licensing materials TSV header.'
    }
    $materialTargets = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $materialSources = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($line in $materialsLines | Select-Object -Skip 1) {
        $fields = $line.Split("`t")
        if ($fields.Count -ne 4 -or $fields[3] -notmatch '^[a-fA-F0-9]{64}$') { throw 'Malformed licensing materials TSV row.' }
        $kind, $sourceRelativePath, $targetRelativePath, $sha256 = $fields
        switch -CaseSensitive ($kind) {
            'qt' {
                if ($sourceRelativePath -cnotin $qtMaterialSources) {
                    throw "Unexpected Qt material source: $sourceRelativePath"
                }
                $sourcePath = Resolve-LicensingPath $qtRoot $sourceRelativePath
                $expectedTarget = if ($sourceRelativePath.StartsWith('sbom/', [StringComparison]::Ordinal)) {
                    'licenses/qt/' + $sourceRelativePath.Substring('sbom/'.Length)
                } else { 'licenses/qt/' + $sourceRelativePath }
            }
            'mingw' {
                if ($sourceRelativePath -cnotmatch '^licenses/(gcc|winpthreads|mingw-w64)/.+$') {
                    throw "Unexpected MinGW material source: $sourceRelativePath"
                }
                $sourcePath = Resolve-LicensingPath $mingwRoot $sourceRelativePath
                $expectedTarget = 'licenses/mingw/' + $sourceRelativePath.Substring('licenses/'.Length)
            }
            'repo' {
                if ($sourceRelativePath -cnotin $repoMaterialSources) {
                    throw "Unexpected repository material source: $sourceRelativePath"
                }
                $sourcePath = Resolve-LicensingPath $projectSourceRoot $sourceRelativePath
                $expectedTarget = 'licenses/qt/' + $sourceRelativePath.Substring('third_party/licenses/'.Length)
            }
            default { throw "Unexpected licensing material kind: $kind" }
        }
        if ($targetRelativePath -cne $expectedTarget) { throw "Unexpected licensing material target: $targetRelativePath" }
        $targetPath = Resolve-LicensingPath $packageRoot $targetRelativePath
        $sourceKey = "$kind/$sourceRelativePath"
        if (-not $materialTargets.Add($targetRelativePath) -or -not $materialSources.Add($sourceKey)) {
            throw "Duplicate licensing material source or target: $targetRelativePath"
        }
        if (-not $expectedSources.ContainsKey($sourceKey) -or -not $packageFiles.ContainsKey($targetRelativePath)) {
            throw "Missing licensing material source or packaged file: $targetRelativePath"
        }
        if ((Get-FileHash -LiteralPath $sourcePath -Algorithm SHA256).Hash -ne $sha256 -or
            (Get-FileHash -LiteralPath $targetPath -Algorithm SHA256).Hash -ne $sha256) {
            throw "Licensing material SHA-256 mismatch: $targetRelativePath"
        }
    }
    foreach ($sourceKey in $expectedSources.Keys) {
        if (-not $materialSources.Contains($sourceKey)) { throw "Available licensing material is not indexed: $sourceKey" }
    }

    $statusLines = @(Get-Content -LiteralPath (Resolve-LicensingPath $packageRoot 'licenses/STATUS.md') -Encoding utf8)
    $textBlock = 0
    $inTextBlock = $false
    $statusBlock = 0
    $missingBlocks = [Collections.Generic.HashSet[int]]::new()
    $missingSources = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $missingMaterials = [Collections.Generic.List[object]]::new()
    foreach ($line in $statusLines) {
        if ($line -ceq '```text') { $textBlock++; $inTextBlock = $true; continue }
        if ($line -ceq '```') { $inTextBlock = $false; continue }
        if ($line.StartsWith('MaterialsStatus', [StringComparison]::Ordinal)) {
            if (-not $inTextBlock -or $statusBlock -ne 0 -or $line -cne 'MaterialsStatus=partial') {
                throw 'Invalid or repeated licensing MaterialsStatus line.'
            }
            $statusBlock = $textBlock
        }
        if ($line.StartsWith('MissingMaterial', [StringComparison]::Ordinal)) {
            $fields = $line.Split("`t")
            if (-not $inTextBlock -or $fields.Count -ne 3 -or $fields[0] -cne 'MissingMaterial') {
                throw 'Malformed licensing MissingMaterial line.'
            }
            $kind, $sourceRelativePath = $fields[1], $fields[2]
            $missingSourceRoot = switch -CaseSensitive ($kind) {
                'qt' { $qtRoot }
                'mingw' { $mingwRoot }
                'repo' { $projectSourceRoot }
                default { throw "Invalid missing licensing material kind: $kind" }
            }
            $null = Resolve-LicensingPath $missingSourceRoot $sourceRelativePath
            $sourceKey = "$kind/$sourceRelativePath"
            if (-not $expectedMissing.Contains($sourceKey) -or -not $missingSources.Add($sourceKey)) {
                throw "Unexpected or repeated missing licensing material: $sourceKey"
            }
            [void]$missingBlocks.Add($textBlock)
            $missingMaterials.Add([ordered]@{ kind = $kind; sourceRelativePath = $sourceRelativePath })
        }
    }
    if ($inTextBlock -or $statusBlock -eq 0 -or $missingSources.Count -ne $expectedMissing.Count -or
        @($missingBlocks | Where-Object { $_ -ne $statusBlock }).Count -ne 0) {
        throw 'Licensing status block or missing-material coverage is incomplete.'
    }

    $payloadLines = @(Get-Content -LiteralPath (Resolve-LicensingPath $packageRoot 'licenses/payload-sha256.tsv') -Encoding utf8)
    if ($payloadLines.Count -eq 0 -or $payloadLines[0] -cne "PackageRelativePath`tSha256") {
        throw 'Invalid licensing payload TSV header.'
    }
    $payloadTargets = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($line in $payloadLines | Select-Object -Skip 1) {
        $fields = $line.Split("`t")
        if ($fields.Count -ne 2 -or $fields[1] -notmatch '^[a-fA-F0-9]{64}$') { throw 'Malformed licensing payload TSV row.' }
        $relativePath, $sha256 = $fields
        $payloadPath = Resolve-LicensingPath $packageRoot $relativePath
        if ($relativePath.StartsWith('licenses/', [StringComparison]::OrdinalIgnoreCase) -or
            $relativePath -ieq 'THIRD_PARTY_NOTICES.md' -or -not $payloadTargets.Add($relativePath)) {
            throw "Excluded or repeated licensing payload path: $relativePath"
        }
        if (-not $packageFiles.ContainsKey($relativePath) -or (Get-FileHash -LiteralPath $payloadPath -Algorithm SHA256).Hash -ne $sha256) {
            throw "Licensing payload file missing or SHA-256 mismatch: $relativePath"
        }
    }
    foreach ($relativePath in $packageFiles.Keys) {
        if ($relativePath.StartsWith('licenses/', [StringComparison]::OrdinalIgnoreCase)) {
            if ($relativePath -in @('licenses/STATUS.md', 'licenses/materials.tsv', 'licenses/payload-sha256.tsv') -or
                $materialTargets.Contains($relativePath)) { continue }
            throw "Unindexed licensing material remains in package: $relativePath"
        }
        if ($relativePath -ieq 'THIRD_PARTY_NOTICES.md') { continue }
        if (-not $payloadTargets.Contains($relativePath)) { throw "Unindexed package payload file: $relativePath" }
    }
    $sourceNotices = Resolve-LicensingPath $projectSourceRoot 'THIRD_PARTY_NOTICES.md'
    $packageNotices = Resolve-LicensingPath $packageRoot 'THIRD_PARTY_NOTICES.md'
    if ((Get-FileHash -LiteralPath $sourceNotices -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $packageNotices -Algorithm SHA256).Hash) {
        throw 'Packaged THIRD_PARTY_NOTICES.md differs from the source file.'
    }
    $report.licensingMaterialsStatus = 'partial'
    $report.licensingMaterialCount = $materialTargets.Count
    $report.licensingPayloadCount = $payloadTargets.Count
    $report.licensingMissingMaterials = @($missingMaterials.ToArray())
    $report.licensingMaterialsManifestSha256 = (Get-FileHash -LiteralPath $materialsPath -Algorithm SHA256).Hash

    $archives = @(Get-ChildItem -LiteralPath $buildRoot -Filter 'MPaste-*-win64.zip' -File)
    if ($archives.Count -ne 1) { throw 'Expected exactly one Windows portable ZIP in the new build directory.' }
    $report.zipPath = $archives[0].FullName
    # CMake strips the packaged executable, so hash that file rather than the build executable.
    $report.binarySha256 = (Get-FileHash -LiteralPath (Join-Path $packageRoot 'MPaste.exe') -Algorithm SHA256).Hash
    $report.bridgeSha256 = (Get-FileHash -LiteralPath (Join-Path $packageRoot 'MPasteMcpBridge.exe') -Algorithm SHA256).Hash
    $report.zipSha256 = (Get-FileHash -LiteralPath $report.zipPath -Algorithm SHA256).Hash
    $sourceArchivePath = Join-Path $buildRoot ($archives[0].Name -replace '-win64\.zip$', '-source.zip')
    $sourceArchive = Export-MyPasteSourceArchive -SnapshotRoot $projectSourceRoot -ManifestPath $sourceManifestPath -ZipPath $sourceArchivePath
    $report.sourceArchivePath = $sourceArchive.path
    $report.sourceArchiveSha256 = $sourceArchive.sha256
    if ([string]::IsNullOrWhiteSpace($QtSourceRoot)) {
        $QtSourceRoot = Join-Path $actualBuildRoot 'qt-source-collection'
        & (Join-Path $projectSourceRoot 'tools/windows/collect-qt-sources.ps1') -ToolchainRoot $ToolchainRoot -OutputRoot $QtSourceRoot | Out-Null
    } else {
        $QtSourceRoot = [IO.Path]::GetFullPath($QtSourceRoot, $repoRoot)
    }
    $report.qtSourceCollectionDirectory = $QtSourceRoot
    $qtDelivery = Export-MyPasteQtSourceDelivery -CollectionRoot $QtSourceRoot -QtRoot $qtRoot -PackageRoot $packageRoot -OutputRoot $buildRoot -QtVersion $manifest.qtVersion
    $report.qtSourceArchivePath = $qtDelivery.archive.path
    $report.qtSourceArchiveSha256 = $qtDelivery.archive.sha256
    $report.qtSourceManifestPath = $qtDelivery.manifest.path
    $report.qtSourceManifestSha256 = $qtDelivery.manifest.sha256
    $report.sourceBindingPath = Join-Path $buildRoot ($archives[0].Name -replace '-win64\.zip$', '-source-binding.json')
    $cachePath = Join-Path $buildRoot 'CMakeCache.txt'
    $cacheEntries = @(Get-Content -LiteralPath $cachePath | Where-Object {
        $_ -match '^(CMAKE_(BUILD_TYPE|CXX_COMPILER|CXX_FLAGS[^:]*|RC_COMPILER)|MPASTE_[^:]+):'
    })
    $binding = [ordered]@{
        schemaVersion = 1
        project = 'MPaste'
        sourceHead = $report.sourceHead
        sourceDirty = $report.sourceDirty
        sourceManifestSha256 = $report.sourceManifestSha256
        sourceArchive = [ordered]@{ name = [IO.Path]::GetFileName($report.sourceArchivePath); sha256 = $report.sourceArchiveSha256; fileCount = $sourceArchive.fileCount }
        portableArchive = [ordered]@{ name = $archives[0].Name; sha256 = $report.zipSha256 }
        qtSourceArchive = [ordered]@{
            name = [IO.Path]::GetFileName($report.qtSourceArchivePath)
            sha256 = $report.qtSourceArchiveSha256
            fileCount = $qtDelivery.archive.fileCount
            manifestSha256 = $report.qtSourceManifestSha256
        }
        qtSupplierAssociation = $qtDelivery.association
        binaries = [ordered]@{ 'MPaste.exe' = $report.binarySha256; 'MPasteMcpBridge.exe' = $report.bridgeSha256 }
        build = [ordered]@{
            configuration = 'Release'
            quickEnabled = $true
            testsEnabled = $false
            sourceDirectory = $projectSourceRoot
            actualBuildDirectory = $actualBuildRoot
            cmakeCacheSha256 = (Get-FileHash -LiteralPath $cachePath -Algorithm SHA256).Hash
            cacheEntries = $cacheEntries
            qtVersion = $manifest.qtVersion
            mingwVersion = $manifest.mingwVersion
            cmakeVersion = $manifest.cmakeVersion
        }
        licensingMaterialsStatus = $report.licensingMaterialsStatus
    }
    $binding | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath $report.sourceBindingPath -Encoding utf8
    $report.sourceBindingSha256 = (Get-FileHash -LiteralPath $report.sourceBindingPath -Algorithm SHA256).Hash
    $deliveredFiles = foreach ($artifact in @(
        @{ role = 'portableArchive'; path = $report.zipPath; sha256 = $report.zipSha256 },
        @{ role = 'projectSourceArchive'; path = $report.sourceArchivePath; sha256 = $report.sourceArchiveSha256 },
        @{ role = 'qtSourceArchive'; path = $report.qtSourceArchivePath; sha256 = $report.qtSourceArchiveSha256 },
        @{ role = 'projectSourceBinding'; path = $report.sourceBindingPath; sha256 = $report.sourceBindingSha256 },
        @{ role = 'projectSourceManifest'; path = $report.sourceManifestPath; sha256 = $report.sourceManifestSha256 },
        @{ role = 'qtSourceManifest'; path = $report.qtSourceManifestPath; sha256 = $report.qtSourceManifestSha256 }
    )) {
        Assert-MyPasteSnapshotUnlinkedPath $artifact.path
        if ((Get-FileHash -LiteralPath $artifact.path -Algorithm SHA256).Hash -ine $artifact.sha256) {
            throw "Delivery artifact changed before indexing: $($artifact.role)"
        }
        [ordered]@{ role = $artifact.role; relativePath = [IO.Path]::GetFileName($artifact.path);
            bytes = (Get-Item -LiteralPath $artifact.path).Length; sha256 = $artifact.sha256.ToLowerInvariant() }
    }
    $deliveryIndex = [ordered]@{
        schemaVersion = 1
        status = 'completed'
        passed = $true
        createdAt = [DateTimeOffset]::UtcNow.ToString('o')
        relativePathBase = 'directory containing release-delivery.json'
        sourceHead = $report.sourceHead
        sourceDirty = $report.sourceDirty
        files = @($deliveredFiles)
        zipRoles = @('portableArchive', 'projectSourceArchive', 'qtSourceArchive')
        qtSupplierAssociation = $qtDelivery.association
        licensingMaterialsStatus = $report.licensingMaterialsStatus
        desktopAcceptance = 'not_run'
    }
    $report.deliveryIndexPath = Join-Path $buildRoot 'release-delivery.json'
    $deliveryIndex | ConvertTo-Json -Depth 12 | Set-Content -LiteralPath $report.deliveryIndexPath -Encoding utf8
    $report.deliveryIndexSha256 = (Get-FileHash -LiteralPath $report.deliveryIndexPath -Algorithm SHA256).Hash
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
Write-Host "Project source ZIP: $($report.sourceArchivePath)"
Write-Host "Qt source ZIP: $($report.qtSourceArchivePath)"
Write-Host "Source binding: $($report.sourceBindingPath)"
Write-Host "Delivery index: $($report.deliveryIndexPath)"
Write-Host "Package result: $reportFile"
