# input: A baseline file, WinRT Clipboard History metadata and an expected marker digest.
# output: Metadata-only baseline or exact new-marker verification and cleanup report.
# pos: Opt-in P02f5 Windows History probe; never writes the system clipboard.
# update: Keep tools/windows/README.md and docs/verification/p02f5-winv-sync.md in sync.
#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('Snapshot', 'VerifyMarker')][string]$Action,
    [Parameter(Mandatory)][string]$BaselinePath,
    [string]$ExpectedMarkerSha256
)

$ErrorActionPreference = 'Stop'
$baselineFullPath = [IO.Path]::GetFullPath($BaselinePath)
$reportPath = "$baselineFullPath.verification.json"
if ($Action -eq 'Snapshot' -and (Test-Path -LiteralPath $baselineFullPath)) {
    throw 'Refusing to overwrite an existing History baseline.'
}
if ($Action -eq 'VerifyMarker') {
    if (-not (Test-Path -LiteralPath $baselineFullPath -PathType Leaf)) {
        throw 'The History baseline file does not exist.'
    }
    if ($ExpectedMarkerSha256 -notmatch '^[0-9a-fA-F]{64}$') {
        throw 'VerifyMarker requires a SHA-256 marker digest.'
    }
    if (Test-Path -LiteralPath $reportPath) {
        throw 'Refusing to overwrite an existing History verification report.'
    }
}

Add-Type -AssemblyName System.Runtime.WindowsRuntime
$clipboardType = [Windows.ApplicationModel.DataTransfer.Clipboard, Windows, ContentType = WindowsRuntime]
$resultType = [Windows.ApplicationModel.DataTransfer.ClipboardHistoryItemsResult, Windows, ContentType = WindowsRuntime]

function Await-WinRtResult([object]$Operation, [Type]$ResultType) {
    $method = [System.WindowsRuntimeSystemExtensions].GetMethods([Reflection.BindingFlags]'Public,Static') |
        Where-Object {
            $_.Name -eq 'AsTask' -and $_.IsGenericMethodDefinition -and
            $_.GetGenericArguments().Count -eq 1 -and $_.GetParameters().Count -eq 1
        } | Select-Object -First 1
    $task = $method.MakeGenericMethod(@($ResultType)).Invoke($null, @($Operation))
    return $task.GetAwaiter().GetResult()
}

function Get-Sha256([string]$Value) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $bytes = [Text.Encoding]::UTF8.GetBytes($Value)
        return ([BitConverter]::ToString($sha.ComputeHash($bytes))).Replace('-', '').ToLowerInvariant()
    } finally {
        $sha.Dispose()
    }
}

function Read-History {
    $result = Await-WinRtResult $clipboardType::GetHistoryItemsAsync() $resultType
    $items = [Collections.Generic.List[object]]::new()
    foreach ($item in $result.Items) { $items.Add($item) }
    return [pscustomobject]@{
        historyEnabled = [bool]$clipboardType::IsHistoryEnabled()
        status = $result.Status.ToString()
        items = $items.ToArray()
    }
}

function Get-ItemIdHashes([object[]]$Items) {
    $hashes = [Collections.Generic.List[string]]::new()
    foreach ($item in $Items) { $hashes.Add((Get-Sha256 ([string]$item.Id))) }
    $sortedHashes = [string[]]@($hashes.ToArray() | Sort-Object)
    return ,$sortedHashes
}

function Save-Json([string]$Path, [object]$Value) {
    $directory = [IO.Path]::GetDirectoryName($Path)
    [IO.Directory]::CreateDirectory($directory) | Out-Null
    $json = ConvertTo-Json -InputObject $Value -Depth 5
    [IO.File]::WriteAllText($Path, $json, [Text.UTF8Encoding]::new($false))
}

if ($Action -eq 'Snapshot') {
    $history = Read-History
    $idHashes = Get-ItemIdHashes $history.items
    $baseline = [pscustomobject]@{
        schemaVersion = 1
        createdAtUtc = [DateTime]::UtcNow.ToString('o')
        historyEnabled = $history.historyEnabled
        status = $history.status
        count = $history.items.Count
        itemIdSha256 = $idHashes
    }
    Save-Json $baselineFullPath $baseline
    [pscustomobject]@{
        action = $Action
        historyEnabled = $history.historyEnabled
        status = $history.status
        count = $history.items.Count
        baselinePath = $baselineFullPath
    } | ConvertTo-Json -Compress
    if (-not $history.historyEnabled -or $history.status -ne 'Success') { exit 1 }
    exit 0
}

$baseline = Get-Content -LiteralPath $baselineFullPath -Raw | ConvertFrom-Json
$storedIdHashes = $baseline.itemIdSha256
if ($null -eq $storedIdHashes -or ($storedIdHashes -is [pscustomobject] -and
    @($storedIdHashes.PSObject.Properties).Count -eq 0)) {
    $baselineIdHashes = @()
} else {
    $baselineIdHashes = @($storedIdHashes)
}
if ($baseline.schemaVersion -ne 1 -or $baseline.status -ne 'Success' -or
    -not $baseline.historyEnabled -or $baseline.count -ne $baselineIdHashes.Count) {
    throw 'The baseline is incomplete or does not describe an enabled, successful History snapshot.'
}

$afterPublish = Read-History
$baselineIds = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($idHash in $baselineIdHashes) { [void]$baselineIds.Add([string]$idHash) }
$afterPublishIdHashes = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($item in $afterPublish.items) { [void]$afterPublishIdHashes.Add((Get-Sha256 ([string]$item.Id))) }
$missingBaselineItems = @($baselineIdHashes | Where-Object { -not $afterPublishIdHashes.Contains([string]$_) })
$newItems = @($afterPublish.items | Where-Object { -not $baselineIds.Contains((Get-Sha256 ([string]$_.Id))) })
$report = [ordered]@{
    action = $Action
    baselineCount = [int]$baseline.count
    beforeStatus = $afterPublish.status
    historyEnabled = $afterPublish.historyEnabled
    afterPublishCount = $afterPublish.items.Count
    missingBaselineCount = $missingBaselineItems.Count
    newItemCount = $newItems.Count
    expectedMarkerSha256 = $ExpectedMarkerSha256.ToLowerInvariant()
    itemFormats = @()
    observedMarkerSha256 = $null
    deleteAttempted = $false
    deleteReturned = $false
    finalStatus = 'not_run'
    finalCount = $null
    baselineRestored = $false
}

if (-not $afterPublish.historyEnabled -or $afterPublish.status -ne 'Success' -or
    $missingBaselineItems.Count -ne 0 -or $newItems.Count -ne 1) {
    Save-Json $reportPath $report
    [pscustomobject]$report | ConvertTo-Json -Compress
    exit 2
}

$newItem = $newItems[0]
$formats = @($newItem.Content.AvailableFormats)
$report.itemFormats = $formats
if ($formats -contains 'Text') {
    $text = Await-WinRtResult $newItem.Content.GetTextAsync() ([string])
    $observedHash = Get-Sha256 ([string]$text)
    $text = $null
    $report.observedMarkerSha256 = $observedHash
    if ($observedHash -eq $ExpectedMarkerSha256.ToLowerInvariant()) {
        $report.deleteAttempted = $true
        $report.deleteReturned = [bool]$clipboardType::DeleteItemFromHistory($newItem)
    }
}

if ($report.deleteReturned) {
    Start-Sleep -Milliseconds 250
    $finalHistory = Read-History
    $finalIds = Get-ItemIdHashes $finalHistory.items
    $baselineSorted = @($baselineIdHashes | Sort-Object)
    $report.finalStatus = $finalHistory.status
    $report.finalCount = $finalHistory.items.Count
    $report.baselineRestored = $finalHistory.historyEnabled -and $finalHistory.status -eq 'Success' -and
        $finalHistory.items.Count -eq $baseline.count -and
        -not (Compare-Object -ReferenceObject $baselineSorted -DifferenceObject $finalIds)
}

Save-Json $reportPath $report
[pscustomobject]$report | ConvertTo-Json -Compress
if ($report.observedMarkerSha256 -eq $report.expectedMarkerSha256 -and $report.deleteReturned -and
    $report.baselineRestored) { exit 0 }
exit 1
