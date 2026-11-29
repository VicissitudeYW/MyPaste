# input: Windows test build and the bootstrap toolchain manifest.
# output: A retained Win+Alt+V synthetic manual profile and launch evidence, never a passing desktop verdict.
# pos: P01d/P01e manual acceptance entry; PrepareOnly never starts desktop integration.
# update: Keep tools/windows/README.md and the P01e acceptance guide in sync.
#requires -Version 7.0
[CmdletBinding()]
param(
    [string]$ToolchainRoot = (Join-Path $env:LOCALAPPDATA 'MyPasteDev\toolchains'),
    [switch]$PrepareOnly
)
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$buildRoot = Join-Path $repoRoot 'build'
$binary = Join-Path $buildRoot 'MPaste.exe'
$runRoot = Join-Path $buildRoot ('p01-manual-' + [Guid]::NewGuid().ToString('N'))
$profile = Join-Path $runRoot '手动 profile'
New-Item -ItemType Directory -Path $runRoot | Out-Null
$report = [ordered]@{
    schemaVersion = 1
    status = 'preparing'
    desktopAcceptance = 'not_run'
    prepareOnly = [bool]$PrepareOnly
    startedAt = [DateTimeOffset]::Now.ToString('o')
    binary = $binary
    profile = $profile
    shortcut = 'Win+Alt+V'
    processId = $null
    error = $null
}
$reportFile = Join-Path $runRoot 'session.json'
function Save-Report { $report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $reportFile -Encoding utf8 }
function New-ManualStartInfo([string[]]$Arguments, [string]$Platform) {
    $start = [Diagnostics.ProcessStartInfo]::new()
    $start.FileName = $binary
    $start.WorkingDirectory = $buildRoot
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.Environment['PATH'] = "$($manifest.mingwBin);$($manifest.qtRoot)\bin;$env:PATH"
    $start.Environment['QT_PLUGIN_PATH'] = Join-Path $manifest.qtRoot 'plugins'
    $start.Environment['QT_QPA_PLATFORM'] = $Platform
    foreach ($argument in $Arguments) { $start.ArgumentList.Add($argument) }
    return $start
}
Save-Report
try {
    if (-not $IsWindows) { throw 'Manual acceptance requires Windows and PowerShell 7.' }
    $manifest = Get-Content -LiteralPath (Join-Path $ToolchainRoot 'mypaste-toolchain.json') -Raw | ConvertFrom-Json
    foreach ($required in @($binary, (Join-Path $manifest.qtRoot 'bin\Qt6Core.dll'),
        (Join-Path $manifest.mingwBin 'libstdc++-6.dll'), (Join-Path $manifest.qtRoot 'plugins\platforms\qwindows.dll'),
        (Join-Path $manifest.qtRoot 'plugins\platforms\qoffscreen.dll'))) {
        if (-not (Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing $required; build first: ./tools/windows/build.ps1 -WithTests" }
    }
    $cache = [string](Get-Content -LiteralPath (Join-Path $buildRoot 'CMakeCache.txt') -Raw)
    if ($cache -notmatch '(?m)^MPASTE_BUILD_TESTS:BOOL=ON\s*$') { throw 'Build first: ./tools/windows/build.ps1 -WithTests' }
    $report.binarySha256 = (Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash
    $revision = & git -C $repoRoot rev-parse HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Cannot record source revision.' }
    $report.sourceRevision = "$revision".Trim()
    $report.sourceChanges = @(& git -C $repoRoot status --short --untracked-files=no)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot record source status.' }
    if (-not $PrepareOnly) {
        $others = @(Get-Process -ErrorAction SilentlyContinue | Where-Object {
            $_.ProcessName -match '(?i)(mpaste|mypaste|ditto|copyq|clipboardfusion|clipclip|clipdiary)'
        })
        if ($others.Count) { throw ('请先手动退出其他剪贴板管理器，再运行入口：' + (($others.ProcessName | Sort-Object -Unique) -join ', ')) }
    }
    $start = New-ManualStartInfo @('--test-profile', $profile, '--prepare-manual-profile') 'offscreen'
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $preparation = [Diagnostics.Process]::Start($start)
    $stdout = $preparation.StandardOutput.ReadToEndAsync()
    $stderr = $preparation.StandardError.ReadToEndAsync()
    try {
        if (-not $preparation.WaitForExit(30000)) {
            $preparation.Kill($true)
            $preparation.WaitForExit()
            throw 'Preparation timed out; only this preparation process was stopped.'
        }
        if ($preparation.ExitCode -ne 0) { throw "Preparation exited $($preparation.ExitCode); see profile/logs/MPaste.log and preparation.txt under $runRoot" }
    } finally {
        ($stdout.GetAwaiter().GetResult() + $stderr.GetAwaiter().GetResult()) |
            Set-Content -LiteralPath (Join-Path $runRoot 'preparation.txt') -Encoding utf8
        $preparation.Dispose()
    }
    $marker = Get-Content -LiteralPath (Join-Path $profile 'manual-profile.json') -Raw | ConvertFrom-Json
    $samples = @(Get-ChildItem -LiteralPath (Join-Path $profile 'history\Clipboard') -Filter '*.mpaste' -File)
    $settings = [string](Get-Content -LiteralPath (Join-Path $profile 'settings.ini') -Raw)
    if ($marker.kind -ne 'mypaste-manual' -or $marker.schemaVersion -ne 1 -or $samples.Count -ne 4 -or
        $settings -notmatch '(?m)^shortcut=Meta\+Alt\+V\s*$') { throw 'Prepared profile did not satisfy the manual-entry contract.' }
    $report.initialSamples = $samples.Count
    $report.status = 'prepared'
    Save-Report
    @'
# P01d/P01e 手工检查记录

当前状态：尚未验收。请填写实际结果，启动成功不代表粘贴通过。
| 入口 | 时间 | 预期 | 实际 | 结果 |
|---|---|---|---|---|
| 双击 A | | P01e-A-中文，恰好一次 | | 未测 |
| Enter B | | P01e-B-第二条，恰好一次 | | 未测 |
| 数字快捷键 | | 所选完整正文，恰好一次 | | 未测 |
| 纯文本 | | 两段完整正文，无富文本格式 | | 未测 |
| 复制 | | 不自动输入，手动 Ctrl+V 为所选内容 | | 未测 |
| 预览/详情/快速粘贴 | | 所选完整正文，恰好一次 | | 未测 |
| 可见等待时 Esc/切窗 | | 两个目标均无晚到内容；无等待则记未测 | | 未测 |
| 持续失败 | | 不发送旧内容、不隐藏/重排；未发生则记未测 | | 未测 |

日志：本目录“手动 profile/logs/MPaste.log”。只使用合成数据。
严格短锁/长锁/等待取消仍由 verify.ps1 -SystemClipboard 提供受控证据。
'@ | Set-Content -LiteralPath (Join-Path $runRoot 'manual-results.md') -Encoding utf8
    if ($PrepareOnly) {
        Write-Host "准备完成；未启动桌面集成或访问系统剪贴板。记录：$reportFile"
        return
    }
    Write-Host '即将打开 MyPaste 手动验收：系统剪贴板将替换为合成样本，不备份原内容。'
    Write-Host '用 Win+Alt+V 唤起；测试期间仅复制合成内容，结束后在测试托盘菜单选择 Quit/退出。'
    $launch = New-ManualStartInfo @('--test-profile', $profile, '--test-system-clipboard', '--test-interactive', '--show') 'windows'
    # The app owns its file logger; no redirected pipe can die when this script returns.
    $process = [Diagnostics.Process]::Start($launch)
    try {
        $report.processId = $process.Id
        if ($process.WaitForExit(3000)) {
            $report.exitCode = $process.ExitCode
            throw "Manual application exited early ($($process.ExitCode)); see $profile\logs\MPaste.log"
        }
        $report.status = 'started'
        $report.desktopAcceptance = 'pending_user'
        Write-Host "已启动 PID $($process.Id)，不代表验收通过。记录：$reportFile"
        Write-Host "操作步骤：$repoRoot\docs\verification\p01e-publication-recovery.md"
    } finally { $process.Dispose() }
} catch {
    $report.status = 'failed'
    $report.error = $_.Exception.Message
    throw
} finally {
    $report.updatedAt = [DateTimeOffset]::Now.ToString('o')
    Save-Report
}
