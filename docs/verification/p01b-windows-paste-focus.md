# P01b Windows 粘贴焦点验证（2026-11-28）

本切片新增固定目标的 Windows 粘贴会话：请求开始保存 HWND/PID/TID，不再在最终发送时重新选择全局 previousWindow。原生前台恢复、目标身份与物理键状态在有限轮询中检查；按键发送前再次检查，失败不向其他前台回退，不重试正文输入。控制器取消/替换旧请求，结束状态归零；五种快捷键映射保留，物理 Alt 未释放时等待或取消，替代原有强制释放再按下。

## 文档证据

Context7 已解析 `/websites/learn_microsoft_en-us_windows_win32_api`，分别获取前台与输入文档，并直接核对微软页面：

- [SetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow)（页面更新 2025-10-06）：即使满足列出的条件也可能被拒绝，应用不能强行抢夺用户正在操作的前台。
- [SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput)（页面更新 2021-10-13）：受 UIPI 完整性级别限制，返回数量只表示已入队；不重置当前键状态。错误值不能单独证明是否 UIPI 导致失败。
- `GetForegroundWindow` 可在激活转换中返回 NULL；`GetAsyncKeyState` 最高位用于当前按下状态。

Bing 的官方限定搜索遇到验证码，未绕过；以上交叉核对使用 Context7 给出的微软官方链接直接读取，没有声称完成搜索结果验证。

## 已执行

```powershell
./tools/windows/build.ps1 -WithTests -Parallel 6
./tools/windows/verify.ps1
./tools/windows/verify.ps1 -SystemClipboard
git diff --check
```

- 失败先行：原生边界使用替身、会话尚未加保护时，`build/p01b-work/red-tests.txt` 中 11 项行为断言失败；加保护后初版 15 项全部通过。
- 增加五种模式/终端键序与真实隐藏窗口拒绝覆盖，`build/p01b-work/final-focus-tests.txt` 为 **22 passed / 0 failed**。该隐藏窗口会在可见性条件被拒绝，不单独证明本进程 PID 拒绝分支；独立审查指出后已修正用例命名/覆盖表述。CTest 同时包含 `runtime_profile` 与 `windows_paste_focus`。
- 默认验证 `p01-run-81de24bc49e445d4b74284a436e47a70` 通过两项 CTest、原 7 类及 55 条历史的两次 fixture 启动，20 个根运行文件哈希不变，未访问系统剪贴板。
- 最新源码构建及默认验证 `p01-run-ff7ab0a5401d429ebbde7f772cc88868` 同样全部通过，包含最新的快捷键序列与原生拒绝检查；该报告不运行系统粘贴。
- 修正隐藏窗口用例名称后的最终默认验证为 `p01-run-cd722e65eaba43cb9c2282400c628ed0`：两项 CTest、首次 71 项/重启 59 项 fixture 检查全部通过，20 个根运行文件哈希不变。
- 系统轮 `p01-run-93f462f95b214a26be5a0b7aa25dd1eb` 和 `p01-run-b0ea08bc165b4cc09887ed79dca0ba6f` 均验证合成采集落盘，但在第一轮接收窗口取得原生前台的前置条件处失败；**完成粘贴轮数 0/10，真实粘贴尚未验收**。
- 尝试 CUA 点击当前合成接收窗口时，工具报告 `foreground window did not report a process id`；没有输入成功证据。console 会话 Active，未发现可见 LockApp 窗口，不能据进程存在断言机器已经锁屏。随后用户确认桌面可正常操作，第三轮 `p01-run-412044c1595f42b0ad680760cd128eb8` 仍在同一前提处失败，采集落盘通过、粘贴 0/10；已按仓库三轮规则停止重试，**不能归因于锁屏，不能标记 P01b 完成**。
- 独立只读审查没有发现 P0–P2 产品缺陷；P3 隐藏窗口测试覆盖表述已更正。尚未独立覆盖 own-PID 拒绝、同一 PID/TID 内 HWND 再生，以及完成信号重入时重新发起请求；没有据此宣称测试完整覆盖所有 Windows 行为。

## 用户前台复测及测试同步修正（随后更新）

用户从前台 PowerShell 运行 `p01-run-b59c67e4effe4255af266f3403768ef6`：合成采集落盘、10 轮目标正文读回以及每轮 decoy 空内容全部通过；失败项只有 `decoy-native-foreground`。这轮已越过此前初始前台卡点，不能再表述为本轮粘贴 0/10，也不能据此认为前台变化拒绝已通过。

测试末尾跨进程 `SetForegroundWindow(decoy)` 后立即检查 `GetForegroundWindow`，未等待接收线程处理激活。微软 [异步激活说明](https://devblogs.microsoft.com/oldnewthing/20161118-00/?p=94745) 明确给出 `WM_NULL` 同步方式；按 [SendMessageTimeoutW 文档](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessagetimeoutw) 增加 3 秒上限及 `SMTO_BLOCK | SMTO_ABORTIFHUNG`，等待期间不先分发父进程的粘贴定时器。仍要求实际原生前台等于 decoy，随后真实控制器报告 `ForegroundChanged` 且两窗口正文均为空。记录 `foregroundChangeSetup` 的激活返回值及实际前台，若 OS 拒绝激活仍按前提失败处理，不放宽断言。

`targetReadbackVerified` 在 10 轮通过后即保存；PowerShell 入口即使遇到子进程退出码 1，也在 `finally` 汇总已完成轮数、`failedSystemChecks` 和 `systemPrerequisite` 并输出阶段结果，整体 `passed` 仍保持失败。业务粘贴会话与控制器未修改。

本次 Context7 两次解析及一次查询均因 `fetch failed` 不可用；Bing 搜索返回验证页，未绕过。直接读取微软 API、`AllowSetForegroundWindow` 和上述官方说明作为本次依据，未声称搜索结果或 Context7 已成功。

- `build/p01b-work/decoy-build.log`：Debug 测试构建通过，保留原有 `MPasteWidget.moc` AutoMoc 警告，本次未改该文件。
- 默认轮 `p01-run-eaeb33d258b0498491285dde38b1e7ea`：两项 CTest、首次 71 项/重启 59 项检查全部通过，20 个原运行文件哈希未变；未访问系统剪贴板。
- PowerShell 语法检查与失败分支重放通过：执行真实脚本的系统模式块，代替子进程抛出退出错误，读取原 `b59c67e4` 报告，确认保留原错误、10 轮及唯一失败项；这仅核验报告读取，不代表系统粘贴复测。
- 当时修正后的系统模式待用户前台复测，P01b 保持未完成；随后用户执行结果见下文，不能继续仅要求用户原样重跑。

## 用户再次复测与初始前台卡点（最新）

用户执行已更新入口得到 `p01-run-41632addbbd84066815bc6027b2b9e25`：`systemCaptureVerified=true`，`pasteRounds=0`，唯一失败项为 `round-1-native-foreground-prerequisite`。日志 18:05:42.029 开始等待，18:06:12.030 失败；接收进程启动、连接、窗口所有权、prepare 命令均成功，但目标未在 30 秒内成为原生前台。`runWindowsPasteSmoke` 在第一轮等待处返回，尚未调用粘贴控制器，因此这轮不证明输入发送或正文读回有误，也未执行提交 `5c72439` 修改的末尾 decoy 同步。

前一轮 `b59c67e4` 的 10 次实际正文读回证据仍成立；连续运行有 10/10 和 0/10，说明整个测试入口的前台建立尚不可靠，不能合并为稳定通过。上一轮仅修复末尾异步激活检查，未解决或证明初始前台可重复取得，直接要求再次执行整体验收不足以定位原因。

本轮只做源码与现存报告核对、一次只读原生环境探针：session 1，线程桌面和 `OpenInputDesktop` 均为 `Default`，当前 `GetForegroundWindow` 有效且属于宿主应用，无 MPaste/receiver 测试进程残留。该探针不是失败时的现场快照，不能据此推断当时谁抢了前台、激活为何拒绝或机器曾锁屏。旧日志仅在采集阶段记录过窗口 ID，首轮 `prepare` 响应没有保存激活返回值、原生线程/进程或输入桌面身份，证据仍不足。

本轮 Context7 解析返回 `fetch failed`，微软 API 页面请求遇到传输 EOF，官方限定搜索返回验证页；未获得新的文档证据，未尝试绕过。已有批准方案和前几轮成功读取的微软资料仍可作为下次查证入口。

依 `AGENTS.md:30` 的同一卡点三轮停止规则，本轮停止追加代码/系统重试，未修改业务、测试实现或验证脚本，仅维护本记录、MEMORY 与现有 CSV；原方案仍有效，初始前台的下一轮调查须新会话接管。所有证据与过程文件保留。

### 新会话接管调查建议（12 行，未实施）

1. 先读 `.agent/MEMORY.md` 与本节，仅继续 P01b，保持未验收状态，不开始 P02。
2. 核对 `b59c67e4` 的 10/10 和 `41632add` 的首轮失败，以现存报告作为两个不同阶段的证据。
3. 按批准的 P01b 范围只改 `tests/windows/paste_receiver.cpp`、`PasteFocusSmoke.cpp` 及对应文档/入口，先展示实际诊断结果再定修复。
4. 记录首轮准备前后原生 HWND/PID/TID、目标可见/启用状态、进程会话 ID；不读取第三方窗口标题、正文或系统剪贴板原内容。
5. 记录测试进程/线程桌面和输入桌面的名称、相关 API 返回值/错误码，区分无访问权限和有权限但未激活。
6. 保存 `prepare` 内 `SetForegroundWindow`、授权动作的返回值与接收进程原生前台快照，不再仅记录命令已回复。
7. 设计接收窗口内明确的“开始验证”入口，由用户一次点击形成可观察的输入/前台握手；命令行及时显示等待状态。
8. 只有原生目标前台和握手同时确认后才进入 10 轮；诊断不能以 Qt 的 active/focus 属性替代原生条件。
9. 若需临时前台授权，只在本轮父/接收进程间明确授予、检查结果；不设置系统前台超时、不强制模拟物理键、不放开生产保护。
10. 保留正文精确读回、decoy 空内容、末尾原生切换及 `ForegroundChanged` 取消断言，未建立前提就明确失败，禁止放宽。
11. 构建 `./tools/windows/build.ps1 -WithTests -Parallel 6`，跑默认 `verify.ps1`；原生诊断确认可行后再做受控系统模式验收，按同一卡点三轮上限执行。
12. 同步 CSV、MEMORY、验证记录及 README，跑两项 Git 差异检查后本地提交；过程文件暂留，验收完整通过前不勾选 P01b。

## 边界与后续

发送前的前台检查不能原子绑定 Windows 全局输入队列；完整入队也不证明目标控件已消费，必须使用独立接收进程正文读回作验收。若出现部分入队，只补发本批未配对键的 key-up，避免遗留按下状态，不重试粘贴。

系统模式已准备 10 轮面板/目标前台交替、正文与 decoy 空内容校验，以及切到 decoy 后的拒绝断言；单元边界的成功不能替代这些系统读回。管理员窗口/UIPI、所有终端/MIME、任意第三方编辑器和 Linux 桌面均不在当前已执行结果中。

后续接管以最新用户复测为准：历史轮正文 10 次已读回，最新轮仍卡初始前台，修正后的末尾 decoy 检查未触及。下一步按上述调查建议建立可观察的前台握手，保留原生前台断言，复用已实现会话及报告。不要继续无依据重试、放宽断言或将 `SendInput` 入队解释成粘贴成功。当前 `prerequisite` 字段保存具体前提失败，外层 fixture 将整体 `systemClipboard.status` 归为 `failed`；不应期望内层临时 `prerequisite_failed` 值出现在最终 JSON。

保留所有 CSV、`build/p01b-work/`、报告及专属标记的测试 profile，整体完成后统一提供清理文件；不删除真实历史、配置、根运行包或复用工具链。
