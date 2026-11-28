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

## 本会话接管：显式握手与现场诊断（18:18–18:54）

用户明确要求先诊断原生前台、建立接收窗口内“开始验证”握手，保持原断言并保留过程文件。本轮沿已批准 P01b 范围修改测试设施、CMake 注册、验证脚本与说明，未修改业务会话/控制器，也未执行原版系统入口。无 `update_plan` 工具，以根目录 `P01b 前台握手 TO DO list.csv` 和 `build/p01b-work/handshake-progress.md` 跟踪；旧 CSV/profile/报告保留。

### 已建立的诊断与握手

- 只读探针 `build/p01b-work/handshake-native-probe.{ps1,json}`：当前 session 1，线程/输入桌面均 Default，无测试进程残留；这是当前快照，不证明旧失败原因。
- `PasteFocusDiagnostics.h` 保存父/receiver 的会话、桌面、HWND/PID/TID、可见/启用/最小化状态、线程 active/focus 和全局 foreground；`prepare`/`grant` 保存 API 返回值。`SetForegroundWindow` 的 LastError 仅作诊断，不能单凭它解释拒绝。
- receiver 内加入“开始验证”按钮和状态文本。父进程 arm 后实时输出 `P01B_WAIT_START`，等待 120 秒；socket 命令和自动激活不能代替点击。点击时检查窗口内鼠标释放事件、目标原生前台、正文焦点和具体父 PID 授权，再发送本轮随机 nonce；父进程复核 HWND/PID/TID、nonce 和实际前台后才进入十轮。`startHandshakeVerified` 独立汇总。
- `verify.ps1` 不再将输出缓冲到结束，日志逐行写盘并实时显示焦点测试提示；系统模式外层超时 210 秒。未点击、断开或前台/授权不符仍明确失败，不调用粘贴。
- 诊断实时写入 profile 的 `artifacts/paste-focus-diagnostics.json`，结束后复制到报告；`systemClipboard.focusDiagnostics` 也保留同一组事件。新增受控 editor 按键元数据、正文长度/SHA-256 和剪贴板序号，用于区分输入/消费阶段；不读取第三方窗口标题、正文或原剪贴板，不改变事件分发、正文精确比较和 decoy 空内容断言。

本轮 Context7 已成功取得微软 `SetForegroundWindow`、`AllowSetForegroundWindow` 和 `GetForegroundWindow` 文档；两篇微软 API 页面 HTTP 200。官方限定搜索仍返回验证页，未绕过。后续同步查询 `fetch failed`；直接读取上文 OldNewThing 官方说明，确认同输入队列激活同步、跨队列异步，没有声称搜索验证成功。

### 实际结果（不可合并为整体通过）

| 报告 runId 后缀 | 握手 | 正文读回 | 结果 |
| --- | --- | --- | --- |
| `dda5f279fb2542b6ad85cc682c9ac160` | 未收到点击 | 0/10，未发送 | 120 秒握手等待超时；用户随后说明忘记看 |
| `8475487b8ad24bb986f1f1442f0d75f4` | 人工点击、原生复核通过 | 2/10 | 第三轮 `Sent` 后精确读回失败，decoy 空；读回现场前台仍为目标。该轮未保存输入事件/正文摘要，原因未定，不能归因抢焦点 |
| `8ccf373c16f2452091209ad2427d0c44` | 人工点击、原生复核通过 | **10/10，逐轮 decoy 空** | 末尾旧跨队列 decoy 激活和 WM_NULL 均返回 true，但实际前台仍 target；`decoy-native-foreground` 失败，整体不通过 |
| `45936ca9db714289b81d50286912bb9a` | 未收到点击 | 0/10，未发送 | 最新同步 decoy 版本等待 120 秒超时；未触及末尾修正，不证明修正有效或无效 |

首轮 CUA 已定位 AX 中的按钮，但点击返回 `coordinate input geometry is unavailable`，随后截图与绑定目标不一致，立即停止自动输入；没有将 AX active/focus 或该截图解释为原生成功，也未按不可靠坐标继续。两次成功握手来自用户实际点击。`dda5f279` 的准备现场还明确保存：receiver 线程 active/focus 指向目标，而全局 foreground 属于其他 PID，证明两者不能互相替代。

`8ccf373c` 每轮受控 editor 观察到 Ctrl/V 按下，正文从 0 变为 28 字符，并与预期精确相等；末尾失败发生在原生 decoy 前提，尚未进入 `ForegroundChanged` 判定。此前 `8475487b` 的第三轮失败证据仍保留，后一次 10/10 不能解释其根因或证明任意运行稳定。

### 末尾同步切换修正与待验证项

旧跨队列激活的双成功返回值没有建立实际 decoy 前台。当前测试改为：父进程在面板原生前台时仅授权具体 receiver PID；在 `pasteToTarget` 请求开始后，以 `SendMessageTimeoutW` 的 `SMTO_BLOCK | SMTO_ABORTIFHUNG`（3 秒上限）发送测试专用原生消息，让 decoy 所在线程在自己的输入队列调用 `SetForegroundWindow(decoy)`。receiver 仅在握手完成且请求 PID 为本轮父进程时接受；返回激活和实际前台两个标志，父进程再独立核对全局 foreground。等待期间不分发父进程粘贴定时器，随后仍须真实控制器报告 `ForegroundChanged` 且两个正文均为空。未使用 `AttachThreadInput`、模拟物理键解锁、全局授权或系统前台超时设置。

该修正已经构建、默认回归和独立静态审查；最新系统轮未点击，**修正后的完整末尾取消仍待真实桌面验收**。本轮不继续追加系统重试，P01b 保持 `[ ]`、P02 不开始。再次执行时使用当前已构建的新握手入口：

```powershell
./tools/windows/verify.ps1 -SystemClipboard
```

看到 `P01B_WAIT_START` 后点击 **MyPaste P01b synthetic paste target** 内的 **开始验证**，等待测试结束；完整通过仍要求 `startHandshakeVerified=true`、`pasteRounds=10`、`targetReadbackVerified=true`、`foregroundChangeRejected=true`，以及所有原断言通过。若再现正文失败，先看对应 `rounds.inputEvents/targetSummary` 和 native 事件，不原样重试；若 decoy 前提失败，先看 `foregroundChangeSetup` 和 `decoy-activation` 双端记录。

### 构建、隔离检查与审查

- RED：`handshake-red-tests.txt` 三项协议失败；实现后 `handshake-green-tests.txt` 为 5 passed / 0 failed（含 init/cleanup），覆盖命令/prepare 不能代替点击、错误父 PID 不能 arm。
- 新增 CTest `windows_receiver_handshake` 不注入真实按键、不读取系统剪贴板。独立审查发现其依赖已有 `p01b-work` 父目录，已改为自行创建并检查；在新的独立 exe 目录 `build/p01b-work/handshake-clean-ce2eca90c49f4bf888d54b48d26d3b8c/` 实际运行 5/0，目录及 profile 保留。
- 构建日志：`handshake-build.log`、`handshake-reviewed-build.log`、`handshake-decoy-build.log`；已有 `MPasteWidget.moc` AutoMoc 警告保留，未改该业务文件。
- 默认回归 `704b4b6b`、`46ce3d4d`、最终 `3703a1d2` 均通过三项 CTest、首次 71 项/重启 59 项 fixture，20 个根运行文件哈希不变；默认模式不访问系统剪贴板。
- 独立审查的父目录 P2 已修；握手/事件观测和末尾同步切换增量复核均未发现 P0–P2。静态审查不能替代末尾真实桌面结果。
- 命令层曾因单独运行缺少 `QT_PLUGIN_PATH` 和 PowerShell 的 `-o` 参数解析失败，均已按正确环境/参数验证通过；详情和失败产物保留在过程记录中，不当作系统粘贴证据。

## 当前版本桌面验证与失败原因调查（19:05，最新）

用户明确选择“现在可以，启动验证”，在接收窗口点击“开始验证”。本轮没有修改业务代码、测试实现、断言或等待上限，直接验证提交 `b4c3cbd` 的当前二进制：

- 报告：`build/p01-verification/p01-run-7e462f92777f4ba09686efdedd0fa779/`，整体 `passed=true`，失败检查为空。
- 用户点击/原生前台握手通过；十轮正文精确比较及逐轮 decoy 为空通过，每轮正文 28 字符、完整 Ctrl/V 事件和相同 SHA-256 均保存。
- 最新同步切换已实际触及并通过：`activationAccepted=true`、`activationProcessed=true`、`receiverConfirmed=true`，父进程 `actualWindow=expectedWindow=5377476`。
- 真实控制器报告 `ForegroundChanged`，`rejected-paste-left-both-targets-empty` 通过；`foregroundChangeRejected=true`。这次是实际取消/读回证据，不仅是前台准备成功。
- 三项 CTest、两次默认 fixture（71/59 项）、108 项系统 fixture 检查及 20 个原运行文件哈希全部通过；profile、诊断、日志和所有 CSV 保留。无测试进程残留。

对既存失败的调查结论：

| 现象 | 已证实的阶段/机制 | 尚不能推断 |
| --- | --- | --- |
| `dda5f279`、`45936ca9` 0/10 | 120 秒未收到点击，发生在 `pasteToTarget` 前；是握手超时 | 不能表述为粘贴发送或正文失败 |
| 旧首轮 foreground 失败 | receiver 线程 active/focus 与全局原生 foreground 不一致；Windows 限制后台抢前台，当前明确点击+原生复核已成功 | 旧报告缺激活现场，不能确定当时拒绝的具体系统条件，更不能归因锁屏 |
| `8ccf373c` 10/10 后 decoy 失败 | 旧父线程跨输入队列激活/WM_NULL 双返回成功，实际 foreground 仍 target；切换前提时序不可靠。微软说明跨队列异步、同队列同步；当前 receiver 线程同步版本的前台及真实取消已验证通过 | 旧快照不足以还原具体哪一个排队的激活动作覆盖另一个，不宣称查明全部原生消息顺序 |
| `8475487b` 第三轮正文失败 | `Sent`、原生前台仍目标、decoy 为空，但精确正文不匹配；当时没有按键/正文摘要/全局 owner 现场。本轮带诊断十轮未复现 | 不能认定输入法截获、剪贴板争用或正文为空；没有证据证明历史异常已修复 |

补查 [Qt 6.11.2 Windows 官方实现](https://code.qt.io/cgit/qt/qtbase.git/plain/src/plugins/platforms/windows/qwindowsclipboard.cpp?h=v6.11.2)：写入采用 `OleSetClipboard`，遇 `CLIPBRD_E_CANT_OPEN` 最多三次重试，失败打印警告；读取 `OleGetClipboard` 也有限重试。业务 `setClipboard` 在 Qt void 调用返回后返回 true，`Sent` 也只证明完整入队，因此保留精确正文读回是必要的。旧失败日志没有上述 Qt 警告，不能据此认定剪贴板 API 失败。[QClipboard 文档](https://doc.qt.io/qt-6/qclipboard.html) 中 event loop 的告诫位于 X11 说明，未误作此 Windows 异常的定因依据。

本轮 Context7 的 Win32/Qt 解析和重试查询 `fetch failed`；直接取得微软官方前台资料、Qt 文档及 v6.11.2 源码。官方限定搜索仍返回验证页，未绕过，也未声称 Context7 或搜索交叉验证成功。公共资料本地副本、调查结论及用户操作说明保存于 `build/p01b-work/failure-investigation/`。

当前版本的本轮桌面契约已完整通过，用户无需再次提供截图或日志，也无需原样连跑。P01b 暂不整体勾选，以保留历史第三轮正文异常未定位的事实；后续在复现或获得新证据时，先看对应 `inputEvents`、`targetSummary`、原生前台和阶段时间，再决定是否需要定点诊断或业务修复，不从单次成功宣称任意运行稳定。

## 遗留问题独立切片与优先级（用户最新要求）

用户要求把遗留问题作为切片优先处理。现将已经完整通过的P01b焦点契约与未定因正文异常分开记录，顺序为 **P01c → P01d → P02**：

- **P01c｜偶发正文读回失败定位**：补齐唯一轮次、剪贴板owner/sequence、按键到达和正文消费证据，并处理旧轮响应/IPC退出等诊断边界；当前首个未完成切片。[12行方案](../superpowers/plans/2026-11-28-p01c-paste-readback-diagnosis.md)待批准。
- **P01d｜正文异常根因修复与失败回归**：仅依据P01c证据决定最小改动位置，再单独给方案；不提前假设输入法、剪贴板争用或产品会话为原因。

P01b按 `7e462f92` 的真实焦点契约通过证据收尾，标记完成；`8475487b` 的正文异常及其全部失败证据明确迁移到P01c/P01d，不代表异常消失或已修复。上述19:05节保留的是当时整体未勾选的状态，当前任务状态以本节和MEMORY的Active Tasks为准。P01c/P01d完成前不推进P02。

本次仅调整切片、编写方案和维护文档，没有改动业务或测试实现，也未触发系统剪贴板验证。

随后P01c已获批准并完成诊断：新系统 `e5a56d40` 第2轮记录Qt OLE发布失败但产品返回true、继续Sent，receiver确实消费了不符正文；这给出当前失败链，不能反推旧8475487b同因。见 [P01c证据与交接](p01c-paste-readback-diagnosis.md)；当前最高优先级为P01d，产品修复方案待批准，P02继续阻断。

## 边界与后续

发送前的前台检查不能原子绑定 Windows 全局输入队列；完整入队也不证明目标控件已消费，必须使用独立接收进程正文读回作验收。若出现部分入队，只补发本批未配对键的 key-up，避免遗留按下状态，不重试粘贴。

系统模式已准备 10 轮面板/目标前台交替、正文与 decoy 空内容校验，以及切到 decoy 后的拒绝断言；单元边界的成功不能替代这些系统读回。管理员窗口/UIPI、所有终端/MIME、任意第三方编辑器和 Linux 桌面均不在当前已执行结果中。

后续以最新独立切片节为准：当前接收线程同步切换版本 `7e462f92` 的完整桌面契约已通过；历史 2/10 正文异常尚未定因，优先在P01c定位、P01d修复，不据后次成功解释其原因。保留这些阶段差异，不继续无依据重试、放宽断言或将 `SendInput` 入队解释成粘贴成功。失败时 `prerequisite` 字段保存具体前提，外层 fixture 将整体 `systemClipboard.status` 归为 `failed`；不应期望内层临时 `prerequisite_failed` 值出现在最终 JSON。

保留所有 CSV、`build/p01b-work/`、报告及专属标记的测试 profile，整体完成后统一提供清理文件；不删除真实历史、配置、根运行包或复用工具链。
