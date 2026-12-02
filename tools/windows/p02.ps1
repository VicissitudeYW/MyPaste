# input: P02 Quick-enabled test build and the pinned bootstrap toolchain.
# output: Retained synthetic dual-host profile and launch evidence; never an acceptance verdict.
# pos: P02 manual entry. PrepareOnly does not enable desktop integration or system clipboard.
# update: Keep tools/windows/README.md and docs/verification/p02-qml-adapter.md in sync.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$BuildDirectory='build/p02-qml-build',
    [ValidateSet('quick','widgets')][string]$Ui='quick',
    [string]$ProfileDirectory='',
    [string]$ToolchainRoot=(Join-Path $env:LOCALAPPDATA 'MyPasteDev/toolchains'),
    [switch]$PrepareOnly
)
$ErrorActionPreference='Stop'
$repoRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$buildRoot=[IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($BuildDirectory,$repoRoot))
if(-not $buildRoot.StartsWith($repoRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'BuildDirectory must be inside the repository.' }
function Assert-PhysicalPath([string]$Path,[string]$Root) {
    if(-not $Path.StartsWith($Root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw "Path must stay inside $Root" }
    for($part=$Path;$part -ne $repoRoot;$part=[IO.Path]::GetDirectoryName($part)) {
        if(Test-Path -LiteralPath $part) {
            $entry=Get-Item -LiteralPath $part -Force
            if(-not $entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'Linked/file ancestors are not accepted.' }
        }
    }
}
Assert-PhysicalPath $buildRoot $repoRoot
$binary=Join-Path $buildRoot 'MPaste.exe'
$cache=Get-Content -LiteralPath (Join-Path $buildRoot 'CMakeCache.txt') -Raw
if($cache -notmatch '(?m)^MPASTE_BUILD_TESTS:BOOL=ON\s*$' -or $cache -notmatch '(?m)^MPASTE_ENABLE_QUICK_UI:BOOL=ON\s*$') { throw 'Build with -WithTests -WithQuick before preparing P02.' }
$manifest=Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
$runRoot=Join-Path $buildRoot ('p02-manual-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runRoot | Out-Null
$profile=if($ProfileDirectory) { [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($ProfileDirectory,$repoRoot)) } else { Join-Path $runRoot 'synthetic-profile' }
Assert-PhysicalPath $profile $buildRoot
if($ProfileDirectory) {
    $marker=Get-Content -LiteralPath (Join-Path $profile 'manual-profile.json') -Raw | ConvertFrom-Json
    if($marker.kind -ne 'mypaste-manual' -or $marker.schemaVersion -ne 1) { throw 'Only a marked synthetic manual profile may be reused.' }
}
$report=[ordered]@{
    kind='mypaste-p02-manual'; schemaVersion=1; status='preparing'; desktopAcceptance='not_run';
    prepareOnly=[bool]$PrepareOnly; ui=$Ui; binary=$binary; binarySha256=(Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash;
    profile=$profile; processId=$null; startedAt=[DateTimeOffset]::Now.ToString('o'); error=$null
}
$reportFile=Join-Path $runRoot 'session.json'
function Save-Report { $report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $reportFile -Encoding utf8 }
function StartInfo([string[]]$Arguments,[string]$Platform) {
    $start=[Diagnostics.ProcessStartInfo]::new()
    $start.FileName=$binary; $start.WorkingDirectory=$buildRoot; $start.UseShellExecute=$false; $start.CreateNoWindow=$true
    $start.Environment['PATH']="$($manifest.mingwBin);$($manifest.qtRoot)/bin;$env:PATH"
    $start.Environment['QT_PLUGIN_PATH']=Join-Path $manifest.qtRoot 'plugins'
    $start.Environment['QML_IMPORT_PATH']=Join-Path $manifest.qtRoot 'qml'
    $start.Environment['QT_QPA_PLATFORM']=$Platform
    foreach($argument in $Arguments) { $start.ArgumentList.Add($argument) }
    return $start
}
Save-Report
try {
    if(-not $PrepareOnly) {
        $others=@(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -match '(?i)(mpaste|mypaste|ditto|copyq|clipboardfusion|clipclip|clipdiary)' })
        if($others.Count) { throw '请先手动退出其他剪贴板管理器，再启动 P02；脚本不会结束已有实例。' }
    }
    $start=StartInfo @('--test-profile',$profile,'--prepare-manual-profile') 'offscreen'
    $start.RedirectStandardOutput=$true; $start.RedirectStandardError=$true
    $preparation=[Diagnostics.Process]::Start($start)
    $stdout=$preparation.StandardOutput.ReadToEndAsync(); $stderr=$preparation.StandardError.ReadToEndAsync()
    try {
        if(-not $preparation.WaitForExit(30000)) { $preparation.Kill($true); $preparation.WaitForExit(); throw 'Synthetic preparation timed out.' }
        if($preparation.ExitCode -ne 0) { throw "Preparation failed with exit $($preparation.ExitCode)." }
    } finally {
        ($stdout.GetAwaiter().GetResult()+$stderr.GetAwaiter().GetResult()) | Set-Content -LiteralPath (Join-Path $runRoot 'preparation.txt') -Encoding utf8
        $preparation.Dispose()
    }
    $marker=Get-Content -LiteralPath (Join-Path $profile 'manual-profile.json') -Raw | ConvertFrom-Json
    if($marker.kind -ne 'mypaste-manual') { throw 'Synthetic profile marker is missing.' }
    if(-not $ProfileDirectory) {
        $shortcut='Ctrl+Meta+Shift+V'
        $settingsPath=Join-Path $profile 'settings.ini'
        $settingsContent=[IO.File]::ReadAllText($settingsPath)
        $shortcutPattern=[regex]::new('(?m)^shortcut=[^\r\n]*')
        if($shortcutPattern.Matches($settingsContent).Count -ne 1) { throw 'Synthetic profile must contain exactly one shortcut setting.' }
        $settingsContent=$shortcutPattern.Replace($settingsContent,"shortcut=$shortcut",1)
        [IO.File]::WriteAllText($settingsPath,$settingsContent,[Text.UTF8Encoding]::new($false))
        $marker.shortcut=$shortcut
        $marker | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $profile 'manual-profile.json') -Encoding utf8
    }
    $report.status='prepared'; Save-Report
    @'
# P02 双宿主桌面记录

当前尚未验收。只使用合成内容，切换宿主前从托盘退出当前实例。
| 检查 | Widgets | Quick |
|---|---|---|
| 同一 profile 的文本/富文本/图片与别名一致 | 未测 | 未测 |
| 中文 IME 组词时不提前筛选或粘贴，提交后正常筛选 | 未测 | 未测 |
| Enter / 双击只向唤起前的目标粘贴一次 | 未测 | 未测 |
| 原格式与纯文本正确；图片使用原始内容 | 未测 | 未测 |
| 等待期间 Esc / 切窗后没有晚到发送 | 未测 | 未测 |
| 失败后面板保留、条目顺序不变 | 未测 | 未测 |
| 重启保留历史且无真实历史混入 | 未测 | 未测 |

默认离屏回归及 QInputMethodEvent 不等同于真实 IME、前台恢复通过。
'@ | Set-Content -LiteralPath (Join-Path $runRoot 'manual-results.md') -Encoding utf8
    if($PrepareOnly) {
        $hintBuild=$buildRoot.Replace("'","''")
        $hintProfile=$profile.Replace("'","''")
        Write-Host "P02 已准备；未启动桌面、热键或系统剪贴板。profile：$profile"
        Write-Host "启动 Quick：./tools/windows/p02.ps1 -BuildDirectory '$hintBuild' -Ui quick -ProfileDirectory '$hintProfile'"
        Write-Host "退出后对照 Widgets：./tools/windows/p02.ps1 -BuildDirectory '$hintBuild' -Ui widgets -ProfileDirectory '$hintProfile'"
        Write-Host "记录：$reportFile"
        return
    }
    $shortcutSetting = [regex]::Match((Get-Content -LiteralPath (Join-Path $profile 'settings.ini') -Raw), '(?m)^shortcut=([^\r\n]*)').Groups[1].Value.Trim()
    $shortcutHint = if ($shortcutSetting) { $shortcutSetting.Replace('Meta','Win') } else { '当前快捷键' }
    Write-Host "现在启动所选宿主；系统剪贴板会替换为合成种子。$shortcutHint 唤起，Esc 隐藏，托盘退出。"
    $start=StartInfo @('--test-profile',$profile,'--test-system-clipboard','--test-interactive',"--ui=$Ui",'--show') 'windows'
    $process=[Diagnostics.Process]::Start($start)
    $report.processId=$process.Id
    if($process.WaitForExit(1600)) { throw "Host exited early: $($process.ExitCode). See profile/logs/MPaste.log." }
    $report.status='started'; Save-Report
    Write-Host "已启动 $Ui PID $($process.Id)。桌面结果仍需填写：$runRoot"
} catch {
    $report.status='failed'; $report.error=$_.Exception.Message; Save-Report; throw
}
