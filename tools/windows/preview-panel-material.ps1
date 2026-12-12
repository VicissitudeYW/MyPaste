#requires -Version 7.0
# User-initiated visual comparison. Shows a real Quick window; takes no screenshots.
[CmdletBinding()]
param(
    [string]$BuildDirectory = 'build/p04ak/repair-build',
    [ValidateSet('Light','Dark')][string]$Theme = 'Light',
    [switch]$WithAcrylic,
    [switch]$WithoutAcrylic,
    [switch]$NoBackdrop,
    [switch]$ReapplyRegionAfterAcrylic,
    [switch]$SystemBackdrop,
    [switch]$ShowNative
)
$ErrorActionPreference = 'Stop'
$selectedModes = @($WithAcrylic, $WithoutAcrylic, $NoBackdrop, $ReapplyRegionAfterAcrylic, $SystemBackdrop).Where({ $_ }).Count
if ($selectedModes -gt 1) { throw 'WithAcrylic、WithoutAcrylic、NoBackdrop、ReapplyRegionAfterAcrylic 与 SystemBackdrop 只能选择一项。' }
if (!$ShowNative) { Write-Output '用当前源码的 Quick 测试构建加 -ShowNative 预览，默认无 Acrylic，约十秒后关闭；旧材质诊断可显式加 -WithAcrylic、-NoBackdrop、-ReapplyRegionAfterAcrylic 或 -SystemBackdrop。'; return }
$repo = (Get-Item $PSScriptRoot).Parent.Parent.FullName
$buildRoot = [IO.Path]::GetFullPath($BuildDirectory, $repo)
if (!$buildRoot.StartsWith($repo + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'BuildDirectory 必须位于项目内。'
}
$exe = Join-Path $buildRoot 'MPaste.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "请先用 tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory '$BuildDirectory' 构建隔离版。" }
$tc = Get-Content "$env:LOCALAPPDATA/MyPasteDev/toolchains/mypaste-toolchain.json" -Raw | ConvertFrom-Json
$stage = Join-Path $repo ('build/p03n/observe-' + [guid]::NewGuid().ToString('N'))
$profile = Join-Path $stage 'profile'
$tempDir = [IO.Directory]::CreateDirectory((Join-Path $stage 'temp')).FullName
function Start-Sample([string]$mode) {
    $preparing = $mode -eq '--prepare-manual-profile'
    $s = [Diagnostics.ProcessStartInfo]::new($exe)
    $s.UseShellExecute = $false; $s.CreateNoWindow = $true; $s.WorkingDirectory = $repo
    $s.Environment['PATH'] = "$($tc.qtRoot)/bin;$($tc.mingwBin);$env:PATH"
    $s.Environment['QT_QPA_PLATFORM_PLUGIN_PATH'] = "$($tc.qtRoot)/plugins/platforms"
    $s.Environment['QT_PLUGIN_PATH'] = "$($tc.qtRoot)/plugins"
    $s.Environment['QT_QPA_PLATFORM'] = if ($preparing) { 'offscreen' } else { 'windows' }
    $s.Environment['QSG_RHI_BACKEND'] = 'd3d11'
    $s.Environment['QML_DISABLE_DISK_CACHE'] = '1'; $s.Environment['QSG_RHI_DISABLE_DISK_CACHE'] = '1'
    $null = $s.Environment.Remove('QT_QUICK_BACKEND')
    if (!$preparing -and !$WithoutAcrylic -and ($WithAcrylic -or $NoBackdrop -or $ReapplyRegionAfterAcrylic -or $SystemBackdrop)) {
        $s.Environment['MPASTE_TEST_ENABLE_QUICK_ACRYLIC'] = '1'
    } else { $null = $s.Environment.Remove('MPASTE_TEST_ENABLE_QUICK_ACRYLIC') }
    if (!$preparing -and $WithoutAcrylic) { $s.Environment['MPASTE_TEST_DISABLE_QUICK_ACRYLIC'] = '1' }
    else { $null = $s.Environment.Remove('MPASTE_TEST_DISABLE_QUICK_ACRYLIC') }
    if (!$preparing -and $NoBackdrop) { $s.Environment['MPASTE_TEST_QUICK_NO_BACKDROP'] = '1' }
    else { $null = $s.Environment.Remove('MPASTE_TEST_QUICK_NO_BACKDROP') }
    if (!$preparing -and $ReapplyRegionAfterAcrylic) { $s.Environment['MPASTE_TEST_REAPPLY_QUICK_ACRYLIC_REGION'] = '1' }
    else { $null = $s.Environment.Remove('MPASTE_TEST_REAPPLY_QUICK_ACRYLIC_REGION') }
    if (!$preparing -and $SystemBackdrop) { $s.Environment['MPASTE_TEST_QUICK_SYSTEM_BACKDROP'] = '1' }
    else { $null = $s.Environment.Remove('MPASTE_TEST_QUICK_SYSTEM_BACKDROP') }
    $s.Environment['TEMP'] = $tempDir; $s.Environment['TMP'] = $tempDir
    $hostMode = if ($preparing) { '--ui=widgets' } else { '--ui=quick' }
    foreach ($a in @($hostMode,'--test-profile',$profile,$mode)) { $s.ArgumentList.Add($a) }
    [Diagnostics.Process]::Start($s)
}
$seed = Start-Sample '--prepare-manual-profile'
try {
    if (!$seed.WaitForExit(20000)) { $seed.Kill(); throw '合成样例准备超时。' }
    if ($seed.ExitCode -ne 0) { throw "合成样例准备失败：$($seed.ExitCode)" }
} finally { $seed.Dispose() }
$ini = Join-Path $profile 'settings.ini'
$themeMode = if ($Theme -eq 'Dark') { 2 } else { 1 }
$settings = [IO.File]::ReadAllText($ini) -replace '(?m)^themeMode=\d+', "themeMode=$themeMode" -replace '(?m)^autoPaste=true','autoPaste=false'
[IO.File]::WriteAllText($ini,$settings)

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
$area = [Windows.Forms.Screen]::FromPoint([Windows.Forms.Cursor]::Position).WorkingArea
$bg = [Windows.Forms.Form]::new()
$bg.FormBorderStyle = 'None'; $bg.StartPosition = 'Manual'; $bg.Bounds = $area; $bg.ShowInTaskbar = $false
$bg.BackColor = [Drawing.Color]::FromArgb(240,220,190)
$bg.Add_Paint({
    param($sender,$eventArgs)
    $g = $eventArgs.Graphics; $r = $sender.ClientRectangle
    $dark = $sender.Tag -eq 'dark'
    $far = if ($dark) { [Drawing.Color]::FromArgb(29,64,88) } else { [Drawing.Color]::FromArgb(139,202,193) }
    $bar = if ($dark) { [Drawing.Color]::FromArgb(101,83,125) } else { [Drawing.Color]::FromArgb(241,180,145) }
    $gradient = [Drawing.Drawing2D.LinearGradientBrush]::new($r,$sender.BackColor,$far,0.0)
    $pen = [Drawing.Pen]::new($bar,2)
    try {
        $g.FillRectangle($gradient,$r)
        for ($x=0; $x -lt $r.Width; $x+=18) { $g.DrawLine($pen,$x,0,$x-120,$r.Height) }
    } finally { $gradient.Dispose(); $pen.Dispose() }
})
$clock = [Windows.Forms.Timer]::new(); $clock.Interval = 5000
$clock.Add_Tick({
    if ($bg.Tag -eq 'dark') { $bg.Close(); return }
    $bg.Tag = 'dark'; $bg.BackColor = [Drawing.Color]::FromArgb(36,29,48); $bg.Refresh()
})
$panel = $null
try {
    $bg.Show(); $bg.Refresh()
    $panel = Start-Sample '--show'
    $clock.Start()
    [Windows.Forms.Application]::Run([Windows.Forms.ApplicationContext]::new($bg))
    if ($panel.HasExited -and $panel.ExitCode -ne 0) { throw "隔离面板启动失败：$($panel.ExitCode)" }
} finally {
    $clock.Stop(); $clock.Dispose(); $bg.Dispose()
    if ($null -ne $panel) {
        try { if (!$panel.HasExited) { $panel.Kill(); $panel.WaitForExit() } } finally { $panel.Dispose() }
    }
}
