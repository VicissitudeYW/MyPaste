# input: Current Git worktree bytes and the explicit Windows CMake/resource inputs.
# output: A fixed project-source snapshot, file manifest and verified companion source ZIP.
# pos: Source capture and archive helpers used by the Windows portable package entry.
# update: When changing this script, update tools/windows/README.md.
#requires -Version 7.0

function Assert-MyPasteSnapshotUnlinkedPath {
    param([Parameter(Mandatory)][string]$Path)
    $ancestors = [Collections.Generic.List[string]]::new()
    $volumeRoot = [IO.Path]::GetPathRoot($Path)
    for ($current = $Path; $current; $current = [IO.Path]::GetDirectoryName($current)) {
        $ancestors.Add($current)
        if ($current.Length -le $volumeRoot.Length) { break }
    }
    for ($index = $ancestors.Count - 1; $index -ge 0; $index--) {
        try { $entry = Get-Item -LiteralPath $ancestors[$index] -Force -ErrorAction Stop }
        catch [System.Management.Automation.ItemNotFoundException] { return }
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Linked source snapshot path is not allowed: $($ancestors[$index])"
        }
        if ($index -gt 0 -and -not $entry.PSIsContainer) {
            throw "Source snapshot path ancestor is not a directory: $($ancestors[$index])"
        }
    }
}

function Resolve-MyPasteSnapshotPath {
    param([string]$Root, [string]$RelativePath)
    if ([string]::IsNullOrWhiteSpace($RelativePath) -or $RelativePath -match '[\\:\t\r\n]') {
        throw "Invalid source snapshot relative path: $RelativePath"
    }
    foreach ($segment in $RelativePath.Split('/')) {
        if (-not $segment -or $segment -in @('.', '..') -or $segment.EndsWith('.') -or
            $segment.EndsWith(' ') -or $segment.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0) {
            throw "Invalid source snapshot relative path segment: $RelativePath"
        }
    }
    $resolved = [IO.Path]::GetFullPath((Join-Path $Root $RelativePath))
    if (-not $resolved.StartsWith($Root + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Source snapshot path escapes its root: $RelativePath"
    }
    Assert-MyPasteSnapshotUnlinkedPath $resolved
    return $resolved
}

function Test-MyPasteSnapshotExcluded {
    param([string]$RelativePath)
    $parts = $RelativePath.Split('/')
    if ($parts[0] -in @('build', '.git', '.vs', '.idea', '.vscode') -or
        $parts[0] -like 'cmake-build-*' -or $parts[0] -like 'build-*') { return $true }
    if ($parts -contains '.git' -or $parts -contains '__pycache__' -or $parts -contains 'CMakeFiles') { return $true }
    $name = $parts[-1]
    if ($name -like '*.pyc' -or $name -like '*.pyo' -or $name -like '*.user' -or
        $name -eq 'CMakeCache.txt') { return $true }
    return ($parts.Count -eq 1 -and $name -like '* TO DO list.csv')
}

function Invoke-MyPasteSnapshotGit {
    param([string]$RepositoryRoot, [string[]]$Arguments)
    $start = [Diagnostics.ProcessStartInfo]::new()
    $start.FileName = 'git'
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $start.ArgumentList.Add('-C')
    $start.ArgumentList.Add($RepositoryRoot)
    foreach ($argument in $Arguments) { $start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $start
    $output = [IO.MemoryStream]::new()
    try {
        if (-not $process.Start()) { throw 'Cannot start Git for source snapshot capture.' }
        $errorTask = $process.StandardError.ReadToEndAsync()
        $outputTask = $process.StandardOutput.BaseStream.CopyToAsync($output)
        $process.WaitForExit()
        $null = $outputTask.GetAwaiter().GetResult()
        $errorText = $errorTask.GetAwaiter().GetResult()
        if ($process.ExitCode -ne 0) { throw "Git source snapshot query failed: $errorText" }
        return [Text.UTF8Encoding]::new($false, $true).GetString($output.ToArray())
    } finally {
        $output.Dispose()
        $process.Dispose()
    }
}

function Copy-MyPasteSnapshotStream {
    param([IO.Stream]$Source, [IO.Stream]$Destination)
    $hash = [Security.Cryptography.IncrementalHash]::CreateHash([Security.Cryptography.HashAlgorithmName]::SHA256)
    $buffer = [byte[]]::new(131072)
    $length = [long]0
    try {
        while (($read = $Source.Read($buffer, 0, $buffer.Length)) -gt 0) {
            $Destination.Write($buffer, 0, $read)
            $hash.AppendData($buffer, 0, $read)
            $length += $read
        }
        return [pscustomobject]@{
            bytes = $length
            sha256 = [BitConverter]::ToString($hash.GetHashAndReset()).Replace('-', '').ToLowerInvariant()
        }
    } finally { $hash.Dispose() }
}

function Get-MyPasteSnapshotResourceReferences {
    param([string]$Path, [string]$Extension)
    $references = [Collections.Generic.List[string]]::new()
    $stream = [IO.FileStream]::new($Path, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
    try {
        if ($Extension -eq '.qrc') {
            $settings = [Xml.XmlReaderSettings]::new()
            $settings.DtdProcessing = [Xml.DtdProcessing]::Prohibit
            $settings.XmlResolver = $null
            $reader = [Xml.XmlReader]::Create($stream, $settings)
            try {
                $document = [Xml.XmlDocument]::new()
                $document.XmlResolver = $null
                $document.Load($reader)
                foreach ($file in $document.SelectNodes('//file')) { $references.Add($file.InnerText.Trim()) }
            } finally { $reader.Dispose() }
        } else {
            $reader = [IO.StreamReader]::new($stream, [Text.Encoding]::UTF8, $true, 4096, $true)
            try { $text = $reader.ReadToEnd() } finally { $reader.Dispose() }
            foreach ($line in ($text -split '\r?\n')) {
                if ($line -match '^\s*#\s*include\s+"(?<file>[^"]+)"') {
                    $references.Add($Matches.file)
                    continue
                }
                if ($line -notmatch '^\s*\S+\s+(?:ICON|BITMAP|CURSOR|RCDATA|HTML|MANIFEST|FONT|MESSAGETABLE|TYPELIB|AVI|ANICURSOR|ANIICON)\s+(?<value>.+?)\s*(?://.*)?$') { continue }
                $value = $Matches.value.Trim()
                $value = $value -replace '^(?:(?:DISCARDABLE|PRELOAD|LOADONCALL|FIXED|MOVEABLE|PURE|IMPURE)\s+)+', ''
                if ($value -match '^(?:BEGIN|\{)\s*$') { continue }
                if ($value -match '^"(?<file>[^"]+)"\s*$' -or $value -match '^(?<file>[^\s"]+)\s*$') {
                    $references.Add($Matches.file)
                } else { throw "Unsupported source RC file reference in $Path" }
            }
        }
    } finally { $stream.Dispose() }
    return $references.ToArray()
}

function Get-MyPasteSnapshotInventory {
    param([string]$SnapshotRoot)
    Assert-MyPasteSnapshotUnlinkedPath $SnapshotRoot
    if (-not (Test-Path -LiteralPath $SnapshotRoot -PathType Container)) { throw "Source snapshot root is missing: $SnapshotRoot" }
    $inventory = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::OrdinalIgnoreCase)
    $pending = [Collections.Generic.Stack[string]]::new()
    $pending.Push($SnapshotRoot)
    while ($pending.Count -gt 0) {
        foreach ($entry in Get-ChildItem -LiteralPath $pending.Pop() -Force -ErrorAction Stop) {
            $relative = [IO.Path]::GetRelativePath($SnapshotRoot, $entry.FullName).Replace('\', '/')
            # build.ps1 and CMake write only inside the snapshot's own binary directory.
            if ($relative -eq 'build' -and $entry.PSIsContainer) { continue }
            if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Linked source snapshot entry is not allowed: $relative" }
            if ($entry.PSIsContainer) { $pending.Push($entry.FullName); continue }
            $resolved = Resolve-MyPasteSnapshotPath $SnapshotRoot $relative
            if (-not $inventory.TryAdd($relative, $resolved)) { throw "Duplicate source snapshot inventory path: $relative" }
        }
    }
    return ,$inventory
}

function Assert-MyPasteSnapshotMatchesManifest {
    param([string]$SnapshotRoot, [object]$Manifest)
    if ($Manifest.schemaVersion -ne 1 -or $null -eq $Manifest.files) { throw 'Unsupported source snapshot manifest schema.' }
    $expected = [Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($file in $Manifest.files) {
        $null = Resolve-MyPasteSnapshotPath $SnapshotRoot $file.path
        $length = [long]0
        if (-not [long]::TryParse([string]$file.bytes, [ref]$length) -or $length -lt 0 -or
            [string]$file.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or
            (Test-MyPasteSnapshotExcluded $file.path)) { throw "Invalid source snapshot manifest entry: $($file.path)" }
        if (-not $expected.TryAdd($file.path, $file)) { throw "Duplicate source snapshot manifest path: $($file.path)" }
    }
    $inventory = Get-MyPasteSnapshotInventory $SnapshotRoot
    if ($inventory.Count -ne $expected.Count) { throw 'Source snapshot file set changed from its manifest.' }
    foreach ($pair in $inventory.GetEnumerator()) {
        if (-not $expected.ContainsKey($pair.Key)) { throw "Source snapshot has an unexpected file: $($pair.Key)" }
        $stream = [IO.FileStream]::new($pair.Value, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
        try { $actual = Copy-MyPasteSnapshotStream $stream ([IO.Stream]::Null) } finally { $stream.Dispose() }
        Assert-MyPasteSnapshotUnlinkedPath $pair.Value
        $file = $expected[$pair.Key]
        if ($pair.Key -cne $file.path) { throw "Source snapshot path casing changed: $($pair.Key)" }
        if ($actual.bytes -ne $file.bytes -or $actual.sha256 -ne $file.sha256) { throw "Source snapshot bytes/hash mismatch: $($pair.Key)" }
    }
    return ,$expected
}

function New-MyPasteSourceSnapshot {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory)][string]$RepositoryRoot,
        [Parameter(Mandatory)][string]$DestinationRoot,
        [Parameter(Mandatory)][string]$ManifestPath
    )
    $captureStart = [DateTimeOffset]::UtcNow.ToString('o')
    $repoRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($RepositoryRoot))
    $snapshotRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($DestinationRoot))
    $manifestFile = [IO.Path]::GetFullPath($ManifestPath)
    Assert-MyPasteSnapshotUnlinkedPath $repoRoot
    Assert-MyPasteSnapshotUnlinkedPath $snapshotRoot
    Assert-MyPasteSnapshotUnlinkedPath $manifestFile
    if (-not (Test-Path -LiteralPath $repoRoot -PathType Container)) { throw "Source repository root is missing: $repoRoot" }
    if ($snapshotRoot -eq $repoRoot -or $repoRoot.StartsWith($snapshotRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Source snapshot destination cannot contain the repository root.'
    }
    if ($manifestFile.StartsWith($snapshotRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase) -or $manifestFile -eq $snapshotRoot) {
        throw 'Source manifest must be outside the snapshot root.'
    }
    if (Test-Path -LiteralPath $snapshotRoot) { throw "Source snapshot requires a new destination root: $snapshotRoot" }
    if (Test-Path -LiteralPath $manifestFile) { throw "Source snapshot requires a new manifest path: $manifestFile" }
    $head = (Invoke-MyPasteSnapshotGit $repoRoot @('rev-parse', 'HEAD')).Trim()
    $status = Invoke-MyPasteSnapshotGit $repoRoot @('status', '--porcelain=v1', '-z', '--untracked-files=normal')
    $changes = @($status.Split([char]0, [StringSplitOptions]::RemoveEmptyEntries))
    $selected = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::OrdinalIgnoreCase)
    $omitted = [Collections.Generic.List[string]]::new()
    $pending = [Collections.Generic.Queue[string]]::new()
    $resourceLists = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $index = Invoke-MyPasteSnapshotGit $repoRoot @('ls-files', '--stage', '-z')
    foreach ($record in $index.Split([char]0, [StringSplitOptions]::RemoveEmptyEntries)) {
        $tab = $record.IndexOf([char]9)
        if ($tab -lt 0) { throw 'Invalid Git source index record.' }
        $metadata = $record.Substring(0, $tab).Split(' ')
        $relative = $record.Substring($tab + 1)
        if (Test-MyPasteSnapshotExcluded $relative) { continue }
        $sourcePath = Resolve-MyPasteSnapshotPath $repoRoot $relative
        if ($metadata[0] -eq '160000') { throw "Gitlink/submodule source input is not supported: $relative" }
        if ($metadata[0] -eq '120000') { throw "Linked Git source input is not supported: $relative" }
        if ($metadata[2] -ne '0') { throw "Unmerged Git source input is not supported: $relative" }
        if ($selected.ContainsKey($relative)) { throw "Duplicate case-insensitive Git source path: $relative" }
        $selected.Add($relative, 'tracked')
        if (-not (Test-Path -LiteralPath $sourcePath)) { $omitted.Add($relative); continue }
        if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) { throw "Selected source input is not a file: $relative" }
        $pending.Enqueue($relative)
        if ([IO.Path]::GetExtension($relative) -eq '.rc' -and ($relative -notlike '*/*' -or $relative -eq 'resources/mpaste.rc')) {
            $null = $resourceLists.Add($relative)
        }
    }
    # Staged removals no longer occur in ls-files, but remain tracked omissions.
    $deleted = Invoke-MyPasteSnapshotGit $repoRoot @('diff', 'HEAD', '--name-only', '--diff-filter=D', '--no-renames', '-z')
    foreach ($relative in $deleted.Split([char]0, [StringSplitOptions]::RemoveEmptyEntries)) {
        if ((Test-MyPasteSnapshotExcluded $relative) -or $selected.ContainsKey($relative)) { continue }
        $sourcePath = Resolve-MyPasteSnapshotPath $repoRoot $relative
        if (-not (Test-Path -LiteralPath $sourcePath)) { $omitted.Add($relative) }
    }
    # Include only the current CMake globs and Windows scripts, never all untracked files.
    $inputDirectories = @('', 'widget', 'widget/cardrenderer', 'data', 'app', 'utils', 'quick', 'tools/windows')
    foreach ($relativeDirectory in $inputDirectories) {
        $directory = if ($relativeDirectory) { Resolve-MyPasteSnapshotPath $repoRoot $relativeDirectory } else { $repoRoot }
        if (-not (Test-Path -LiteralPath $directory -PathType Container)) { continue }
        foreach ($entry in Get-ChildItem -LiteralPath $directory -File -Force -ErrorAction Stop) {
            $extension = $entry.Extension.ToLowerInvariant()
            $wanted = if ($relativeDirectory -eq 'tools/windows') { $extension -in @('.ps1', '.cmake') } else { $extension -in @('.h', '.cpp', '.ui') }
            if (-not $wanted) { continue }
            $relative = [IO.Path]::GetRelativePath($repoRoot, $entry.FullName).Replace('\', '/')
            if ((Test-MyPasteSnapshotExcluded $relative) -or $selected.ContainsKey($relative)) { continue }
            $null = Resolve-MyPasteSnapshotPath $repoRoot $relative
            $selected.Add($relative, 'untracked')
            $pending.Enqueue($relative)
        }
    }
    foreach ($relative in @('CMakeLists.txt', 'resources.qrc', 'qml.qrc', 'resources/mpaste.rc', 'resources/mpaste.ico', 'translations/MPaste_zh_CN.ts', 'mcp/MPasteMcpBridge.cpp')) {
        $sourcePath = Resolve-MyPasteSnapshotPath $repoRoot $relative
        if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) { continue }
        if (-not $selected.ContainsKey($relative)) { $selected.Add($relative, 'untracked'); $pending.Enqueue($relative) }
        if ([IO.Path]::GetExtension($relative) -in @('.qrc', '.rc')) { $null = $resourceLists.Add($relative) }
    }
    $null = [IO.Directory]::CreateDirectory($snapshotRoot)
    $files = [Collections.Generic.List[object]]::new()
    while ($pending.Count -gt 0) {
        $relative = $pending.Dequeue()
        $sourcePath = Resolve-MyPasteSnapshotPath $repoRoot $relative
        $destinationPath = Resolve-MyPasteSnapshotPath $snapshotRoot $relative
        $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destinationPath))
        $source = [IO.FileStream]::new($sourcePath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
        try {
            Assert-MyPasteSnapshotUnlinkedPath $sourcePath
            $destination = [IO.FileStream]::new($destinationPath, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
            try { $result = Copy-MyPasteSnapshotStream $source $destination } finally { $destination.Dispose() }
            Assert-MyPasteSnapshotUnlinkedPath $sourcePath
            if ($source.Length -ne $result.bytes) { throw "Source input length changed during capture: $relative" }
        } finally { $source.Dispose() }
        $files.Add([pscustomobject]@{ path = $relative; bytes = $result.bytes; sha256 = $result.sha256; origin = $selected[$relative] })
        if (-not $resourceLists.Contains($relative)) { continue }
        foreach ($reference in @(Get-MyPasteSnapshotResourceReferences $destinationPath ([IO.Path]::GetExtension($relative)))) {
            $reference = $reference.Replace('\', '/')
            if ([string]::IsNullOrWhiteSpace($reference) -or [IO.Path]::IsPathRooted($reference) -or $reference -match '[\x00-\x1f:]') {
                throw "Resource reference must be relative to its source root: $reference"
            }
            $resourcePath = [IO.Path]::GetFullPath((Join-Path ([IO.Path]::GetDirectoryName($sourcePath)) $reference))
            if (-not $resourcePath.StartsWith($repoRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
                throw "Resource reference escapes the source root: $reference"
            }
            $resourceRelative = [IO.Path]::GetRelativePath($repoRoot, $resourcePath).Replace('\', '/')
            if (Test-MyPasteSnapshotExcluded $resourceRelative) { throw "Resource reference targets an excluded source input: $resourceRelative" }
            $null = Resolve-MyPasteSnapshotPath $repoRoot $resourceRelative
            if (-not (Test-Path -LiteralPath $resourcePath -PathType Leaf)) { throw "Source resource file is missing: $resourceRelative" }
            if ($selected.ContainsKey($resourceRelative)) {
                if ($omitted.Contains($resourceRelative)) { throw "Source resource changed after tracked omission: $resourceRelative" }
                $exactPath = @($selected.Keys | Where-Object { $_ -eq $resourceRelative })[0]
                if ($exactPath -cne $resourceRelative) { throw "Duplicate case-insensitive source resource path: $resourceRelative" }
                continue
            }
            $selected.Add($resourceRelative, 'explicit-resource')
            $pending.Enqueue($resourceRelative)
            if ([IO.Path]::GetExtension($resourceRelative) -in @('.qrc', '.rc')) { $null = $resourceLists.Add($resourceRelative) }
        }
    }
    $manifest = [ordered]@{
        schemaVersion = 1
        head = $head
        dirty = ($changes.Count -gt 0)
        changes = $changes
        captureStart = $captureStart
        captureEnd = [DateTimeOffset]::UtcNow.ToString('o')
        files = @($files | Sort-Object -Property path -CaseSensitive)
        omittedTracked = @($omitted | Sort-Object -CaseSensitive)
    }
    $null = Assert-MyPasteSnapshotMatchesManifest $snapshotRoot $manifest
    $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($manifestFile))
    Assert-MyPasteSnapshotUnlinkedPath $manifestFile
    $manifestBytes = [Text.UTF8Encoding]::new($false).GetBytes(($manifest | ConvertTo-Json -Depth 12) + "`n")
    $output = [IO.FileStream]::new($manifestFile, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
    try { $output.Write($manifestBytes, 0, $manifestBytes.Length) } finally { $output.Dispose() }
    return [pscustomobject]@{
        root = $snapshotRoot
        manifestPath = $manifestFile
        head = $head
        dirty = $manifest.dirty
        changes = $changes
        files = $manifest.files
    }
}

function Export-MyPasteSourceArchive {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory)][string]$SnapshotRoot,
        [Parameter(Mandatory)][string]$ManifestPath,
        [Parameter(Mandatory)][string]$ZipPath
    )
    $snapshotRoot = [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($SnapshotRoot))
    $manifestFile = [IO.Path]::GetFullPath($ManifestPath)
    $archivePath = [IO.Path]::GetFullPath($ZipPath)
    Assert-MyPasteSnapshotUnlinkedPath $manifestFile
    Assert-MyPasteSnapshotUnlinkedPath $archivePath
    if ($archivePath.StartsWith($snapshotRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Source ZIP must be outside the snapshot root.'
    }
    if (Test-Path -LiteralPath $archivePath) { throw "Source archive requires a new ZIP path: $archivePath" }
    $manifestStream = [IO.FileStream]::new($manifestFile, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
    try {
        $manifestBuffer = [IO.MemoryStream]::new()
        try {
            $manifestDigest = Copy-MyPasteSnapshotStream $manifestStream $manifestBuffer
            $manifestBytes = $manifestBuffer.ToArray()
        } finally { $manifestBuffer.Dispose() }
        $manifest = [Text.UTF8Encoding]::new($false, $true).GetString($manifestBytes) | ConvertFrom-Json -Depth 20 -ErrorAction Stop
        $expected = Assert-MyPasteSnapshotMatchesManifest $snapshotRoot $manifest
        $null = [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($archivePath))
        Assert-MyPasteSnapshotUnlinkedPath $archivePath
        $zipStream = [IO.FileStream]::new($archivePath, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
        try {
            $zip = [IO.Compression.ZipArchive]::new($zipStream, [IO.Compression.ZipArchiveMode]::Create, $true)
            try {
                foreach ($file in $manifest.files) {
                    $sourcePath = Resolve-MyPasteSnapshotPath $snapshotRoot $file.path
                    $source = [IO.FileStream]::new($sourcePath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
                    try {
                        $entry = $zip.CreateEntry('MPaste/' + $file.path, [IO.Compression.CompressionLevel]::Optimal)
                        $entryStream = $entry.Open()
                        try { $actual = Copy-MyPasteSnapshotStream $source $entryStream } finally { $entryStream.Dispose() }
                        if ($actual.bytes -ne $file.bytes -or $actual.sha256 -ne $file.sha256) { throw "Source snapshot changed while creating ZIP: $($file.path)" }
                    } finally { $source.Dispose() }
                }
                $entryStream = $zip.CreateEntry('source-files.json', [IO.Compression.CompressionLevel]::Optimal).Open()
                try { $entryStream.Write($manifestBytes, 0, $manifestBytes.Length) } finally { $entryStream.Dispose() }
            } finally { $zip.Dispose() }
        } finally { $zipStream.Dispose() }
        $null = Assert-MyPasteSnapshotMatchesManifest $snapshotRoot $manifest
        $archiveStream = [IO.FileStream]::new($archivePath, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
        try {
            $zip = [IO.Compression.ZipArchive]::new($archiveStream, [IO.Compression.ZipArchiveMode]::Read, $true)
            try {
                $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
                foreach ($entry in $zip.Entries) {
                    if (-not $seen.Add($entry.FullName)) { throw "Duplicate source ZIP entry: $($entry.FullName)" }
                    if ($entry.FullName -eq 'source-files.json') { $file = $manifestDigest }
                    elseif ($entry.FullName.StartsWith('MPaste/', [StringComparison]::Ordinal)) {
                        $relative = $entry.FullName.Substring(7)
                        if (-not $expected.ContainsKey($relative)) { throw "Unexpected source ZIP entry: $($entry.FullName)" }
                        $file = $expected[$relative]
                        if ($entry.FullName -cne ('MPaste/' + $file.path)) { throw "Source ZIP path casing mismatch: $($entry.FullName)" }
                    } else { throw "Unexpected source ZIP entry: $($entry.FullName)" }
                    $entryStream = $entry.Open()
                    try { $actual = Copy-MyPasteSnapshotStream $entryStream ([IO.Stream]::Null) } finally { $entryStream.Dispose() }
                    if ($actual.bytes -ne $file.bytes -or $actual.sha256 -ne $file.sha256) { throw "Source ZIP bytes/hash mismatch: $($entry.FullName)" }
                }
                if ($seen.Count -ne $expected.Count + 1) { throw 'Source ZIP file set differs from its manifest.' }
            } finally { $zip.Dispose() }
            $archiveStream.Position = 0
            $archiveDigest = Copy-MyPasteSnapshotStream $archiveStream ([IO.Stream]::Null)
        } finally { $archiveStream.Dispose() }
    } finally { $manifestStream.Dispose() }
    return [pscustomobject]@{ path = $archivePath; sha256 = $archiveDigest.sha256; fileCount = $expected.Count + 1 }
}