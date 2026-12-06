# input: The bootstrap Qt kit manifest and the fixed official Qt 6.11.2 module source archives.
# output: Original supplier configuration/SBOM files, verified source archives, a file manifest and a companion ZIP.
# pos: Standalone Qt source delivery using the Windows source-snapshot path, stream and ZIP helpers.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [Parameter(Mandatory)][string]$OutputRoot
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'source-snapshot.ps1')

function Write-MyPasteQtSourceJson {
    param([string]$Path, [object]$Value, [switch]$Update)
    Assert-MyPasteSnapshotUnlinkedPath $Path
    $bytes = [Text.UTF8Encoding]::new($false).GetBytes(($Value | ConvertTo-Json -Depth 20) + "`n")
    $mode = if ($Update) { [IO.FileMode]::Create } else { [IO.FileMode]::CreateNew }
    $source = [IO.MemoryStream]::new($bytes, $false)
    try {
        $destination = [IO.FileStream]::new($Path, $mode, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try { return Copy-MyPasteSnapshotStream $source $destination } finally { $destination.Dispose() }
    } finally { $source.Dispose() }
}

$repoRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..')))
Assert-MyPasteSnapshotUnlinkedPath $repoRoot
if ([string]::IsNullOrWhiteSpace($OutputRoot)) { throw 'OutputRoot must name a new directory inside the repository.' }
$outputPath = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($OutputRoot, $repoRoot))
$outputRelative = [IO.Path]::GetRelativePath($repoRoot, $outputPath).Replace('\', '/')
$outputPath = Resolve-MyPasteSnapshotPath $repoRoot $outputRelative
if (Test-Path -LiteralPath $outputPath) { throw "Qt source collection requires a new OutputRoot: $outputPath" }
$null = New-Item -ItemType Directory -Path $outputPath -ErrorAction Stop
Assert-MyPasteSnapshotUnlinkedPath $outputPath

$qtVersion = '6.11.2'
$archiveBase = 'https://download.qt.io/archive/qt/6.11/6.11.2/submodules/'
$modules = @(
    [ordered]@{
        name = 'qtbase'
        version = $qtVersion
        commit = 'ef55f427f2c8b410d34f8a7681020a3000cf6866'
        publishedSha256 = '5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22'
    },
    [ordered]@{
        name = 'qtdeclarative'
        version = $qtVersion
        commit = '4e3399c26ec57246c08de019cfcbda8d23604cfa'
        publishedSha256 = '215b7b70517e380123eabc6b92243f3c47b6f016a91d126057dbe53551c6b430'
    },
    [ordered]@{
        name = 'qtsvg'
        version = $qtVersion
        commit = '17ca512f903f935282ebeca496aac5d11ba4199a'
        publishedSha256 = 'd594337feca84c26fb67fe87b85e6a5c12fda404b611d905f9d138210c311876'
    }
)
foreach ($module in $modules) {
    $archiveName = "$($module.name)-everywhere-src-$qtVersion.tar.xz"
    $module.archivePath = 'sources/' + $archiveName
    $module.url = $archiveBase + $archiveName
    $module.publishedSha256Url = $module.url + '.mirrorlist'
    $module.commitUrl = "https://code.qt.io/cgit/qt/$($module.name).git/commit/?id=$($module.commit)"
    $module.sbomPath = "sbom/$($module.name)-$qtVersion.spdx.json"
}
$snapshotRoot = Resolve-MyPasteSnapshotPath $outputPath 'qt-source'
$manifestPath = Resolve-MyPasteSnapshotPath $outputPath 'qt-source-files.json'
$zipPath = Resolve-MyPasteSnapshotPath $outputPath "MPaste-qt-$qtVersion-source.zip"
$reportPath = Resolve-MyPasteSnapshotPath $outputPath 'qt-source-result.json'
$files = [Collections.Generic.List[object]]::new()
$downloads = [Collections.Generic.List[object]]::new()
$report = [ordered]@{
    schemaVersion = 1
    status = 'running'
    passed = $false
    startedAt = [DateTimeOffset]::UtcNow.ToString('o')
    completedAt = $null
    qtVersion = $qtVersion
    qtRoot = $null
    snapshotRoot = $snapshotRoot
    manifestPath = $manifestPath
    manifestSha256 = $null
    zipPath = $zipPath
    zipSha256 = $null
    zipFileCount = $null
    collectedFiles = @()
    downloads = $downloads
    error = $null
}
$null = Write-MyPasteQtSourceJson $reportPath $report
$client = $null
$activeDownload = $null
try {
    if (-not $IsWindows) { throw 'Qt source collection requires Windows and PowerShell 7.' }
    $ToolchainRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($ToolchainRoot, $repoRoot))
    Assert-MyPasteSnapshotUnlinkedPath $ToolchainRoot
    $toolchainManifestPath = Resolve-MyPasteSnapshotPath $ToolchainRoot 'mypaste-toolchain.json'
    $toolchain = Get-Content -LiteralPath $toolchainManifestPath -Raw | ConvertFrom-Json -Depth 20
    if ($toolchain.qtVersion -cne $qtVersion) { throw "Toolchain manifest must identify Qt $qtVersion." }
    $qtRoot = [string]$toolchain.qtRoot
    if (-not [IO.Path]::IsPathFullyQualified($qtRoot)) { throw 'The toolchain qtRoot must be absolute.' }
    $qtRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($qtRoot))
    Assert-MyPasteSnapshotUnlinkedPath $qtRoot
    if (-not (Test-Path -LiteralPath $qtRoot -PathType Container)) { throw "Qt kit root is missing: $qtRoot" }
    $report.qtRoot = $qtRoot
    $null = New-Item -ItemType Directory -Path $snapshotRoot -ErrorAction Stop

    $supplierPaths = @('config_qtbase.opt', 'config_qtbase.summary',
        'config_qtdeclarative.opt', 'config_qtdeclarative.summary',
        'config_qtsvg.opt', 'config_qtsvg.summary', 'mkspecs/qconfig.pri')
    $materialPaths = $supplierPaths + @($modules | ForEach-Object { $_.sbomPath })
    foreach ($relative in $materialPaths) {
        $sourcePath = Resolve-MyPasteSnapshotPath $qtRoot $relative
        if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) { throw "Required Qt supplier material is missing: $relative" }
        $targetRelative = if ($relative.StartsWith('sbom/', [StringComparison]::Ordinal)) { $relative } else { 'supplier-config/' + $relative }
        $targetPath = Resolve-MyPasteSnapshotPath $snapshotRoot $targetRelative
        $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($targetPath))
        $source = [IO.FileStream]::new($sourcePath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
        try {
            Assert-MyPasteSnapshotUnlinkedPath $sourcePath
            $destination = [IO.FileStream]::new($targetPath, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
            try { $digest = Copy-MyPasteSnapshotStream $source $destination } finally { $destination.Dispose() }
            Assert-MyPasteSnapshotUnlinkedPath $sourcePath
            if ($source.Length -ne $digest.bytes) { throw "Qt supplier material changed during capture: $relative" }
        } finally { $source.Dispose() }
        $files.Add([pscustomobject]@{ path = $targetRelative; bytes = $digest.bytes; sha256 = $digest.sha256; sourceRelativePath = $relative; origin = 'qt-kit' })
    }
    $qconfigPath = Resolve-MyPasteSnapshotPath $snapshotRoot 'supplier-config/mkspecs/qconfig.pri'
    $versions = [regex]::Matches([IO.File]::ReadAllText($qconfigPath), '(?m)^\s*QT_VERSION\s*=\s*([^\s#]+)\s*(?:#.*)?$')
    if ($versions.Count -ne 1 -or $versions[0].Groups[1].Value -cne $qtVersion) {
        throw "The captured qconfig.pri must contain exactly one QT_VERSION = $qtVersion assignment."
    }
    foreach ($module in $modules) {
        $sbomPath = Resolve-MyPasteSnapshotPath $snapshotRoot $module.sbomPath
        $sbom = Get-Content -LiteralPath $sbomPath -Raw | ConvertFrom-Json -Depth 100
        $package = @($sbom.packages | Where-Object { $_.name -ceq $module.name })
        $expectedLocation = "git://code.qt.io/qt/$($module.name).git@$($module.commit)"
        if ($sbom.name -cne "$($module.name)-$qtVersion" -or $package.Count -ne 1 -or
            $package[0].downloadLocation -cne $expectedLocation) {
            throw "Qt supplier SBOM does not match the fixed module version/commit: $($module.name)"
        }
    }
    $origins = [ordered]@{
        schemaVersion = 1
        qtVersion = $qtVersion
        capturedAt = [DateTimeOffset]::UtcNow.ToString('o')
        qtKitRoot = $qtRoot
        supplierMaterials = $files.ToArray()
        modules = $modules
    }
    $originsPath = Resolve-MyPasteSnapshotPath $snapshotRoot 'qt-source-origins.json'
    $digest = Write-MyPasteQtSourceJson $originsPath $origins
    $files.Add([pscustomobject]@{ path = 'qt-source-origins.json'; bytes = $digest.bytes; sha256 = $digest.sha256; origin = 'source-index' })

    $client = [Net.Http.HttpClient]::new()
    $client.Timeout = [TimeSpan]::FromMinutes(30)
    foreach ($module in $modules) {
        $activeDownload = [ordered]@{
            module = $module.name
            path = $module.archivePath
            url = $module.url
            responseUrl = $null
            expectedSha256 = $module.publishedSha256
            bytes = $null
            sha256 = $null
            status = 'downloading'
            error = $null
        }
        $downloads.Add($activeDownload)
        $null = Write-MyPasteQtSourceJson $reportPath $report -Update
        Write-Host "Downloading Qt source archive: $($module.url)"
        $targetPath = Resolve-MyPasteSnapshotPath $snapshotRoot $module.archivePath
        $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($targetPath))
        $response = $client.GetAsync($module.url, [Net.Http.HttpCompletionOption]::ResponseHeadersRead).GetAwaiter().GetResult()
        try {
            $null = $response.EnsureSuccessStatusCode()
            $activeDownload.responseUrl = $response.RequestMessage.RequestUri.AbsoluteUri
            $source = $response.Content.ReadAsStreamAsync().GetAwaiter().GetResult()
            try {
                $destination = [IO.FileStream]::new($targetPath, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
                try { $digest = Copy-MyPasteSnapshotStream $source $destination } finally { $destination.Dispose() }
            } finally { $source.Dispose() }
            $activeDownload.bytes = $digest.bytes
            $activeDownload.sha256 = $digest.sha256
            if ($null -ne $response.Content.Headers.ContentLength -and $digest.bytes -ne $response.Content.Headers.ContentLength) {
                throw "Qt source response length mismatch: $($module.name)"
            }
            if ($digest.sha256 -cne $module.publishedSha256) { throw "Qt source archive SHA-256 mismatch: $($module.name)" }
        } finally { $response.Dispose() }
        $files.Add([pscustomobject]@{ path = $module.archivePath; bytes = $digest.bytes; sha256 = $digest.sha256; origin = $module.url })
        $activeDownload.status = 'verified'
        $activeDownload = $null
        $null = Write-MyPasteQtSourceJson $reportPath $report -Update
    }
    $sourceManifest = [ordered]@{
        schemaVersion = 1
        qtVersion = $qtVersion
        files = @($files | Sort-Object -Property path -CaseSensitive)
    }
    $inventory = Get-MyPasteSnapshotInventory $snapshotRoot
    if ($inventory.Count -ne $files.Count) { throw 'Qt source file set changed during collection.' }
    $manifestDigest = Write-MyPasteQtSourceJson $manifestPath $sourceManifest
    $report.manifestSha256 = $manifestDigest.sha256
    $archive = Export-MyPasteSourceArchive -SnapshotRoot $snapshotRoot -ManifestPath $manifestPath -ZipPath $zipPath
    $report.zipSha256 = $archive.sha256
    $report.zipFileCount = $archive.fileCount
    $report.status = 'completed'
    $report.passed = $true
} catch {
    $report.status = 'failed'
    $report.error = $_.Exception.Message
    if ($null -ne $activeDownload) {
        $activeDownload.status = 'failed'
        $activeDownload.error = $report.error
    }
    throw
} finally {
    if ($null -ne $client) { $client.Dispose() }
    $report.collectedFiles = $files.ToArray()
    $report.completedAt = [DateTimeOffset]::UtcNow.ToString('o')
    $null = Write-MyPasteQtSourceJson $reportPath $report -Update
}
[pscustomobject]@{
    root = $outputPath
    reportPath = $reportPath
    manifestPath = $manifestPath
    zipPath = $zipPath
    zipSha256 = $report.zipSha256
    zipFileCount = $report.zipFileCount
}
