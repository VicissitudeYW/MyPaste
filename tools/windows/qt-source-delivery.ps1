# input: A completed Qt source collection, the selected Qt kit and its packaged supplier materials.
# output: A verified companion source ZIP, its manifest and the supplier association used by package.ps1.
# pos: Qt source delivery validation through the existing source-snapshot stream and ZIP helpers.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
. (Join-Path $PSScriptRoot 'source-snapshot.ps1')

function Export-MyPasteQtSourceDelivery {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory)][string]$CollectionRoot,
        [Parameter(Mandatory)][string]$QtRoot,
        [Parameter(Mandatory)][string]$PackageRoot,
        [Parameter(Mandatory)][string]$OutputRoot,
        [Parameter(Mandatory)][string]$QtVersion
    )
    if ($QtVersion -cne '6.11.2') { throw 'Qt source delivery requires the fixed Qt 6.11.2 module sources.' }
    $collection = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($CollectionRoot))
    $kit = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($QtRoot))
    $package = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($PackageRoot))
    $output = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($OutputRoot))
    foreach ($root in @($collection, $kit, $package, $output)) {
        Assert-MyPasteSnapshotUnlinkedPath $root
        if (-not (Test-Path -LiteralPath $root -PathType Container)) { throw "Qt source delivery directory is missing: $root" }
    }
    if ($output -eq $collection -or $output.StartsWith($collection + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Qt source delivery output must be outside its input collection.'
    }
    $resultPath = Resolve-MyPasteSnapshotPath $collection 'qt-source-result.json'
    $manifestPath = Resolve-MyPasteSnapshotPath $collection 'qt-source-files.json'
    $snapshotRoot = Resolve-MyPasteSnapshotPath $collection 'qt-source'
    $result = Get-Content -LiteralPath $resultPath -Raw | ConvertFrom-Json -Depth 30
    if ($result.schemaVersion -ne 1 -or $result.passed -isnot [bool] -or -not $result.passed -or
        $result.status -cne 'completed' -or $result.qtVersion -cne $QtVersion) {
        throw 'Qt source collection must have a completed, passed result for the selected Qt version.'
    }
    $manifestSha256 = (Get-FileHash -LiteralPath $manifestPath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($result.manifestSha256 -cne $manifestSha256) { throw 'Qt source collection manifest hash differs from its result.' }
    $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json -Depth 30
    if ($manifest.qtVersion -cne $QtVersion) { throw 'Qt source manifest version differs from the selected kit.' }
    $files = Assert-MyPasteSnapshotMatchesManifest $snapshotRoot $manifest
    if ($files.Count -ne 14) { throw 'Qt source collection must contain three sources, ten supplier materials and one origins index.' }
    $origins = Get-Content -LiteralPath (Resolve-MyPasteSnapshotPath $snapshotRoot 'qt-source-origins.json') -Raw | ConvertFrom-Json -Depth 30
    if ($origins.schemaVersion -ne 1 -or $origins.qtVersion -cne $QtVersion -or @($origins.modules).Count -ne 3) {
        throw 'Qt source origins must identify the three fixed modules and selected version.'
    }
    $fixedModules = @(
        @{ name = 'qtbase'; commit = 'ef55f427f2c8b410d34f8a7681020a3000cf6866'; sha256 = '5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22' },
        @{ name = 'qtdeclarative'; commit = '4e3399c26ec57246c08de019cfcbda8d23604cfa'; sha256 = '215b7b70517e380123eabc6b92243f3c47b6f016a91d126057dbe53551c6b430' },
        @{ name = 'qtsvg'; commit = '17ca512f903f935282ebeca496aac5d11ba4199a'; sha256 = 'd594337feca84c26fb67fe87b85e6a5c12fda404b611d905f9d138210c311876' }
    )
    $modules = [Collections.Generic.List[object]]::new()
    $supplierPaths = [Collections.Generic.List[string]]::new()
    foreach ($relative in @('config_qtbase.opt', 'config_qtbase.summary', 'config_qtdeclarative.opt',
        'config_qtdeclarative.summary', 'config_qtsvg.opt', 'config_qtsvg.summary', 'mkspecs/qconfig.pri')) {
        $supplierPaths.Add($relative)
    }
    foreach ($fixed in $fixedModules) {
        $module = @($origins.modules | Where-Object { $_.name -ceq $fixed.name })
        $archiveRelative = "sources/$($fixed.name)-everywhere-src-$QtVersion.tar.xz"
        $sbomRelative = "sbom/$($fixed.name)-$QtVersion.spdx.json"
        $url = "https://download.qt.io/archive/qt/6.11/$QtVersion/submodules/$($fixed.name)-everywhere-src-$QtVersion.tar.xz"
        if ($module.Count -ne 1 -or $module[0].version -cne $QtVersion -or $module[0].commit -cne $fixed.commit -or
            $module[0].publishedSha256 -cne $fixed.sha256 -or $module[0].archivePath -cne $archiveRelative -or
            $module[0].sbomPath -cne $sbomRelative -or $module[0].url -cne $url -or
            -not $files.ContainsKey($archiveRelative) -or $files[$archiveRelative].path -cne $archiveRelative -or
            $files[$archiveRelative].sha256 -cne $fixed.sha256) {
            throw "Qt source module provenance or archive hash differs from the fixed source: $($fixed.name)"
        }
        $sbom = Get-Content -LiteralPath (Resolve-MyPasteSnapshotPath $snapshotRoot $sbomRelative) -Raw | ConvertFrom-Json -Depth 100
        $sbomPackage = @($sbom.packages | Where-Object { $_.name -ceq $fixed.name })
        if ($sbom.name -cne "$($fixed.name)-$QtVersion" -or $sbomPackage.Count -ne 1 -or
            $sbomPackage[0].downloadLocation -cne "git://code.qt.io/qt/$($fixed.name).git@$($fixed.commit)") {
            throw "Qt source supplier SBOM differs from the fixed module commit: $($fixed.name)"
        }
        $supplierPaths.Add($sbomRelative)
        $modules.Add([pscustomobject]@{ name = $fixed.name; version = $QtVersion; commit = $fixed.commit;
            archivePath = $archiveRelative; sha256 = $fixed.sha256; url = $url; sbomPath = $sbomRelative })
    }
    $supplierMaterials = [Collections.Generic.List[object]]::new()
    foreach ($relative in $supplierPaths) {
        $isSbom = $relative.StartsWith('sbom/', [StringComparison]::Ordinal)
        $sourceRelative = if ($isSbom) { $relative } else { 'supplier-config/' + $relative }
        $packageRelative = 'licenses/qt/' + $(if ($isSbom) { $relative.Substring(5) } else { $relative })
        if (-not $files.ContainsKey($sourceRelative) -or $files[$sourceRelative].path -cne $sourceRelative) {
            throw "Qt source collection lacks a required supplier material: $sourceRelative"
        }
        $expected = $files[$sourceRelative]
        foreach ($path in @((Resolve-MyPasteSnapshotPath $kit $relative), (Resolve-MyPasteSnapshotPath $package $packageRelative))) {
            $stream = [IO.FileStream]::new($path, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
            try { $actual = Copy-MyPasteSnapshotStream $stream ([IO.Stream]::Null) } finally { $stream.Dispose() }
            if ($actual.bytes -ne $expected.bytes -or $actual.sha256 -ine $expected.sha256) {
                throw "Qt source supplier material differs from the kit or portable package: $relative"
            }
        }
        $supplierMaterials.Add([pscustomobject]@{ supplierRelativePath = $relative; qtSourceRelativePath = $sourceRelative;
            packageRelativePath = $packageRelative; bytes = $expected.bytes; sha256 = $expected.sha256 })
    }
    $qconfig = Resolve-MyPasteSnapshotPath $snapshotRoot 'supplier-config/mkspecs/qconfig.pri'
    $versions = [regex]::Matches([IO.File]::ReadAllText($qconfig), '(?m)^\s*QT_VERSION\s*=\s*([^\s#]+)\s*(?:#.*)?$')
    if ($versions.Count -ne 1 -or $versions[0].Groups[1].Value -cne $QtVersion) {
        throw 'Qt source supplier configuration must identify the selected Qt version exactly once.'
    }
    $targetManifest = Resolve-MyPasteSnapshotPath $output 'qt-source-files.json'
    $targetZip = Resolve-MyPasteSnapshotPath $output "MPaste-qt-$QtVersion-source.zip"
    foreach ($target in @($targetManifest, $targetZip)) {
        if (Test-Path -LiteralPath $target) { throw "Qt source delivery requires a new output file: $target" }
    }
    $archive = Export-MyPasteSourceArchive -SnapshotRoot $snapshotRoot -ManifestPath $manifestPath -ZipPath $targetZip
    $source = [IO.FileStream]::new($manifestPath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
    try {
        $destination = [IO.FileStream]::new($targetManifest, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try { $digest = Copy-MyPasteSnapshotStream $source $destination } finally { $destination.Dispose() }
    } finally { $source.Dispose() }
    if ($digest.sha256 -cne $manifestSha256) { throw 'Qt source manifest changed during delivery.' }
    return [pscustomobject]@{
        archive = $archive
        manifest = [pscustomobject]@{ path = $targetManifest; sha256 = $digest.sha256 }
        association = [pscustomobject]@{ version = $QtVersion; supplierMaterials = $supplierMaterials.ToArray(); modules = $modules.ToArray() }
    }
}
