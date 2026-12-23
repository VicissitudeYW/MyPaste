# Windows 隔离回归

`CapturePauseContract.h` 在隔离配置中模拟通知，验证手动和定时暂停、提前恢复、清除收集状态、恢复后重建应用不读取旧剪贴板，以及下一次真实复制解除启动保护。测试不访问系统剪贴板。

`retiredModesNeverStartAHost` 覆盖四个退役的写作和 MCP 测试参数。带或不带 `--test-profile` 均在创建目录、初始化日志及连接日常实例前拒绝。

`settingsPersistAcrossProcessesAndCannotEscapeTheProfile` 在合成 INI 中预置旧版写作配置，跨进程保存剪贴板设置后核对四个旧键仍保留，方便旧版回滚。测试不访问用户配置或启动模型。

`MultiPasteContract.h` 提供独立 P08b 合成 MIME 契约，覆盖文件顺序与URL去重、正常导出后的原生文件列表、文本/富文本/链接兼容，以及异构、相对路径、缺失条目的整体拒绝。测试不读写系统剪贴板，原生目标接收仍需单独验证。

P02 新增 application_contracts CTest，覆盖两配置的应用会话/稳定身份/MIME/Widgets兼容，Quick开启时另覆盖安全显示模型、图片缓存、IME预编辑、来源品牌色与实际独立启动。来源品牌色回归使用多枚合成图标并核对深浅主题文字对比和未知来源回退；P08a在Quick配置下覆盖Ctrl+点击多选及文本/富文本/URL-only链接合并。全程使用合成 profile，默认不访问系统剪贴板。见 [Quick契约](../quick/README.md)；真实桌面不由离屏通过替代。

`CapturePauseContract.h` 提供独立 P13 合成契约，检查暂停幂等、稳定计时取消、旧代次条目与 MIME 回调作废、GNOME 旧快照代次拒收与当前代次接收、监听重连不解除暂停、延迟索引与初始采集取消、连续收集停止及恢复后的新复制。不启用系统剪贴板许可；GNOME Shell 会话与 Windows 的真实序列号边界、托盘交互仍需桌面验收。

`NativeClipboardSmoke` 通过显式 `--p02-native-clipboard-smoke --test-profile <独立目录> --test-system-clipboard --ui=quick|widgets` 检查真实Windows剪贴板导出。三类合成历史只在全新profile种入，重启读取已有样本，Quick使用稳定ID命令，Widgets使用既有板块发布信号，关闭自动发送后验证中文、HTML、纯文本与图片四项。每项由独立主程序子进程通过Qt原生平台读取系统剪贴板，读载荷前核对发布PID与初始序号，读取后再次核对PID，保存文本/HTML/自定义MIME/图片像素的SHA-256摘要。Windows延迟渲染可能改变序号，前后序号均记录。该入口不执行系统键盘注入，实体热键和目标编辑器粘贴仍须另外验收。

P02f5仅支持Quick宿主的单标记模式，参数为 `--p02f5-history-marker P02f5-MYPASTE-TO-WIN-<32位十六进制>`。档案摘要与标记绑定，复用档案时先核对摘要及持久化条目；该模式跳过启动剪贴板种子，并在宿主启动前暂停采集，随后只经Quick宿主发布一次标记。独立reader核验MIME，报告只保留标记哈希，不记录正文。它不打开Win+V面板，也不执行按键注入。

`tools/windows/p02f5-history.ps1` 由Windows PowerShell 5.1运行。先以 `-Action Snapshot -BaselinePath <新路径>` 保存Windows History状态、数量和匿名化条目ID摘要，再在单标记宿主结束后以 `-Action VerifyMarker -BaselinePath <基线路径> -ExpectedMarkerSha256 <宿主报告摘要>` 核对。探针仅处理相对基线新增的唯一一项；新增项数不是1、文本格式缺失或摘要不同都会停止清理。只有该项正文摘要与预期一致时，才删除该条并确认基线ID集合恢复。探针不写系统剪贴板，不读取既有History正文，系统剪贴板最后保留本轮合成标记。

读回子进程使用 `--p02-native-clipboard-readback --native-owner <PID> --native-sequence <序号>` 与独立profile，只允许显式系统剪贴板模式。所有原生入口在应用/IPC/设置初始化前拒绝缺少许可或冲突模式，默认应用契约覆盖拒绝边界。正常非测试构建拒绝这些入口。`verify.ps1 -NativeClipboard` 顺序运行可用宿主并重复同profile，保存逐次报告；进程内读回等待继续泵送事件以服务Windows延迟渲染，结束关闭本轮面板及读回子进程。

Windows `HotkeyManager` 将 Qt 键值转换为 Win32 虚拟键码；`application_contracts` 覆盖函数键、导航键及未知键映射，不注入真实键盘组合。

P02a扩展同一契约入口：纯DIP几何和字体别名策略、Quick透明无边框与字体继承、Widgets应用字体保留，以及固定深浅色/小窗口截图；268×168窗口用QtTest滚轮事件把正文滚入有效裁切区域，并确认P04a改版后的相对时间固定显示在头部。使用独立`build/p02a-ui-build`和`build/p02a-widgets-build`默认verify，不加`-SystemClipboard`；原生苹方QFontInfo/QRawFont探针只创建无窗口QGuiApplication，不启用采集/热键/发送。范围与证据见[P02a](../../docs/verification/p02a-panel-typography.md)。

P02b新增工具栏导航ID、搜索焦点/IME、窄屏可达及真实状态截图契约；点击/滚轮混合时钟问题已在测试工具中修正。一次独立审查后补齐正反Tab/Space、搜索可见焦点、标题/提示字面标记及零图片加载；Quick应用契约36/0、Widgets14/0，两配置各4/4 CTest及119/107项fixture通过。构建使用build/p02b-ui-build及build/p02b-widgets-build；未重复运行系统剪贴板验收，原生矩阵继续待验，见[P02b](../../docs/verification/p02b-toolbar-navigation.md)。

P01e手工验收设施：`ManualPasteProfile`仅编入Windows测试应用。`--prepare-manual-profile --test-profile <绝对目录>` 在主题/设置单例和监控器之前创建4个合成条目及Win+Alt+V设置，然后退出；脚本用offscreen平台运行，完全不需要真实桌面或系统剪贴板。已有手工标记只校验并复用，不恢复用户删除的样本；无手工标记但已有INI或历史则拒绝覆盖。

同profile已有进程时，纯准备明确退出2，不向现有实例发送show/toggle。app-less QtTest持有真实IPC并记录收到的消息，离屏运行准备入口，断言拒绝诊断、零唤起消息、无新增INI/手工标记；不使用真实桌面。接收器也输出RuntimeProfile拒绝原因，verify要求具体“Windows test build”诊断，避免缺server/parent参数的相同退出码掩盖宏隔离缺陷。

`--test-interactive`必须同时携带profile和系统剪贴板许可，不能与fixture/准备模式混用；它显式开放全局热键、窗口追踪、Alt数字钩子和托盘退出。实际手工启动先写合成剪贴板种子并确认Qt所有权/同一MIME存活，失败即在创建监控器前退出。热键注册失败也退出；路径、外部同步和自启动限制仍保留。普通自动profile不受影响。

`profile_tests`覆盖手工/自动模式开关与参数隔离；`verify.ps1`新增实际应用非法组合、无测试宏的RuntimeProfile拒绝手工模式、离屏准备与重复准备文件哈希不变。`manual.ps1 -PrepareOnly`验证脚本的真实子进程环境及4样本/设置。以上均不能替代真实桌面验收，手工指南见 [P01e](../../docs/verification/p01e-publication-recovery.md)。

`profile_tests::windowsShortcutDefaultMigratesOnlyLegacyDefault` 使用三个独立合成 profile 检查 Windows 新默认 `Win+Alt+V`、旧默认 `Ctrl+Win+Shift+V` 的精确迁移及自定义组合保留，并读回实际持久化值；不注册桌面热键或注入按键。

P01d `PublicationContract.h` 在默认fixture中运行真实 `ClipboardPasteController` 和MIME导出，仅将发布及monitor生命周期替换为内存边界；正常控制器的 `clipboard-write-blocked` 断言仍在。覆盖发布拒绝返回false、旧成功标记/失败guard清理、立即重连、成功/纯文本MIME和禁用不调用发布，不访问系统剪贴板。该边界回归与显式系统模式的真实Qt发布结果分别汇报。

默认fixture还通过真实board双击slot和应用控制器，在禁止系统发布时等待失败完成，验证零pastingStarted、面板仍可见、列表顺序及所选合成文件完整字节不变。`pasteRequested` 现在表示意图，不能作为发布成功。

P01e默认fixture覆盖两次拒绝后成功且只完成一次、原格式/纯文本与Qt删除MIME、4次耗尽、事件循环响应、前台/目标身份/剪贴板序号变化、Esc/关闭/替换/销毁、原生调用中取消及返回超预算不得发送。监听恢复须由最新成功的200ms定时器触发，旧成功timer不得提前重连。窗口会话另覆盖发布前捕获的身份已重用时拒绝。

控制器契约在面板/全文检索UI创建前运行，避免共用事件循环工作使正常4次尝试场景提前消耗预算；UI异步拒绝另在真实面板上验证。自动粘贴关闭的无目标路径须先返回未完成，再由事件循环发出失败，不能以同步“无目标”拒绝代替该路径。

系统模式保留P01d单次持锁拒绝，在原十轮前另加入持续3秒租约时耗尽、发布等待期间decoy前台变化取消、180ms短租约释放后恢复并精确读回三场景。使用同一父PID/nonce/run/round约束；新增 `hold-clipboard-short` 也不能绕过人工点击握手。十轮使用真实异步发布入口，任何最终失败仍失败，无外层自动重跑。新增系统场景需要另行实际验收，默认回归不证明它们已通过。

P01e1将系统协议提升至v4。恢复场景之间使用`reset-round`，保留当前非零round/pasteRequestId，仅在原父PID/nonce/run有效、握手完成且原生锁已释放时清空两受控编辑区和输入诊断；原`prepare`继续只接受下一轮。`ReceiverRoundControl.h`由真实receiver和离屏正反回归共用，不提供运行时握手绕过开关。旧v3 receiver在开始验证前即被拒绝。

P01e2的`ReceiverForegroundRestore.h`由系统smoke和离屏回归共用完整恢复顺序：父面板实际前台时，先向已核验的receiver PID定向授权，再发送同轮reset；前台已是receiver target/decoy时直接复位，外部前台、身份失效、零PID或全局授权哨兵则停止。随后仍须target原生前台及HWND/PID/TID复核、receiver授权parent、父面板实际前台全部成功。默认回归以可控原生边界验证重复授权、两种receiver起点及每个失败阶段的短路，不实际调用系统授权或注入系统输入。

reset回复使用独立`resetVerified`检查连接、reset动作、非零同轮身份、命令接受、握手、锁已释放及两编辑区字符串确实为空；不能使用仅接受`read`动作的正文校验器，也没有放宽该校验器。`publicationRecovery-<scenario>-restore`保留来源、授权是否需要/尝试/接受、reset/parent授权响应、失败阶段和最终原生快照；原生恢复前提失败写入`prerequisite`，不会记成十轮正文失败。真实授权/前台结果仍须单独联合桌面验收，见[P01e2记录](../../docs/verification/p01e2-foreground-restore.md)。

等待切窗用例先观测当前请求的实际发布拒绝，使用`PublicationRecoveryEvidence.h`只送达该完成context已经排队的MetaCall通知，再确认未完成及原生前台仍为测试面板，随后才同步激活decoy。这样不会把已取消但完成回调尚未执行的请求当作等待；默认真实控制器回归覆盖该延期终结窗口，也覆盖正常等待、空attempt和错误请求身份。`beforeSwitch`记录当时attempts/完成状态及实际前台，失败直接终止系统轮，不自动补跑。

有正在运行的手工实例时，可用`build.ps1`/`verify.ps1 -BuildDirectory 'build/p01e-reset-build'`构建和执行默认隔离回归，避免覆盖原`build/MPaste.exe`；两条命令必须指定相同目录。此参数不授予系统剪贴板权限，真实系统测试仍须使用者先退出冲突管理器并完成一次原生点击握手。

系统点击握手后、第1轮发送前，receiver准备空正文，以 `OpenClipboard(target HWND)` 持有3秒上限的受控锁；不清空、读取或改变原内容。只有已点击握手、同父PID/nonce/run/round的命令可持锁，退出或租约到期关闭。父进程调用真实setClipboard须返回false、fingerprint为空、无会话开始且双正文仍空，再显式释放锁。`publicationRefusalVerified` 独立标记这项回归；它不允许把十轮中的任何发布失败改记为通过，完整系统成功同时要求原全部契约和原生拒绝回归通过。

P01b 新增 `paste_focus_tests.cpp`（CTest `windows_paste_focus`）：用真实会话和可控原生边界验证无效/重用目标、恢复超时、物理键等待、Esc 在等待期间取消且不发送、前台变化、发送失败、五种快捷键/终端映射及替换/取消收尾；不发送真实系统按键。`paste_receiver.cpp` 是测试构建专用的独立接收进程，只接受显式系统启用的 test profile 和本轮私有 local socket，在两个受控窗口读回合成正文。`PasteFocusSmoke.cpp` 在系统模式中执行 10 轮面板隐藏→目标恢复→正文读回，检查 decoy 为空，并在请求后切换到 decoy 验证拒绝发送。报告 `pasteRounds`、逐轮 `rounds` 和 `foregroundChangeRejected`；`Sent` 不代替正文读回。

系统测试先在 receiver 内显示明确的“开始验证”按钮。父进程显示 `P01B_WAIT_START` 后，须在 120 秒内点击该按钮；只有本窗口鼠标释放事件、`GetForegroundWindow`、HWND/PID/TID、每轮随机 nonce、正文控件焦点及本轮具体父 PID 的 `AllowSetForegroundWindow` 授权均通过，父进程复核后才进入十轮。`startHandshakeVerified=true` 独立于正文读回；未点击、前台不符或授权失败时不发送粘贴。Qt active/focus 和 API 激活返回值都不能替代原生前台断言。此授权仅针对具体进程，不改 OS 安全设置，且不用于生产发送路径。前提失败在 `prerequisite` 单独记录，外层 fixture 将整体状态归为 `failed`，0 轮不能当作通过。辅助进程退出后不保留后台服务。

新增 CTest `windows_receiver_handshake`：offscreen receiver 验证命令不能代替点击、prepare 不能绕过握手及错误父 PID 不能 arm，不注入系统按键或读取系统剪贴板。测试自行创建 `build/p01b-work/`，保留带 RuntimeProfile 标记的 `handshake-contract-*` profile。

P01c 将该现有目标扩展为握手/诊断协议回归：当前协议 v4 继续通过 `PasteReadbackProtocol.h` 校验 `runId/round/requestId/pasteRequestId/action`，prepare 的请求身份保存在 `activeRound`，read 必须与当前轮匹配。每轮发布含唯一标记的合成正文，仍用完整字符串精确比较；旧轮正文/回包、缺字段、decoy 非空、仅 `Sent` 未消费和 IPC 退出均不能获得读回成功。offscreen 用本地 `QMimeData` 和 Qt 控件事件检查正常按键/MIME消费处理，不向系统注入输入；新增测试只取剪贴板身份/序号元数据，不取其内容。

`ControlledPasteEditor.h` 在原父类处理前后观察按键和 `insertFromMimeData`，并记录 `textChanged`；不提前读取 MIME、重试粘贴或改变事件分发。其 `receiverEvents` 按 prepare 身份关联，正文只记长度/SHA-256，`inputEvents` 继续保留原字段。单调 `tickMs` 用于本机跨进程阶段排序，UTC 用于阅读；时间戳仅表示观测边界，不能反推出 OS 内部消息顺序。

`PasteFocusDiagnostics::Journal` 限定 parent 512、receiver 256、每轮 editor 128 个事件，报告容量和丢弃数量。按键/MIME处理只写内存，receiver 返回事件循环后的零定时器及 IPC 阶段边界保存独立 `receiver-profile/artifacts/paste-receiver-diagnostics.json`；正常退出也保存。父进程逐阶段保存已完成及失败轮、IPC状态，receiver退出不会将缺失正文变成成功。每份文件的 `ioThroughPreviousSave` 记录此前写盘耗时/失败次数，父 fixture 的 `diagnosticIo` 含最近一次成本；突然终止时最终快照可能来不及落盘，不能声称零丢失。

剪贴板 `sequence/sequenceAfter/stableDuringSnapshot/owner/openWindow` 都是无正文的线索：延迟渲染也会影响序号；owner为空不等于发布失败；`GetOpenClipboardWindow`为空不能排除以NULL窗口打开。owner变化或某阶段有耗时不能单独归因第三方争用。系统子报告额外复制 receiver 独立诊断到 `system-clipboard/receiver-diagnostics.json`，原profile继续保留。

`PasteFocusDiagnostics.h` 记录父/接收进程会话、线程桌面、输入桌面及窗口 HWND/PID/TID、可见/启用状态、线程 focus 和原生 foreground；`prepare` 与 `grant` 保存激活/授权结果。`SetForegroundWindow` 的 LastError 仅作诊断，不能作为拒绝原因。诊断实时保存于系统 profile 的 `artifacts/paste-focus-diagnostics.json`，结束时复制至验证报告，同时进入 `systemClipboard.focusDiagnostics`。受控 editor 保存每轮按键元数据、正文长度/SHA-256 和剪贴板序号，不保存第三方窗口标题/正文或原剪贴板；不改变按键分发及正文精确比较。轮数、`rounds` 与失败阶段均保留。

前台变化用例先由原生前台中的父进程定向授权 receiver，然后在粘贴请求开始后，通过有界 `SendMessageTimeoutW` 调用 receiver 的测试专用原生消息，让 decoy 所属线程在自己的输入队列同步激活 decoy。消息仅在握手完成且请求 PID 为本轮父进程时接受；等待时以 `SMTO_BLOCK | SMTO_ABORTIFHUNG` 避免父进程先分发粘贴定时器。仍须 receiver 和父进程均确认实际 `GetForegroundWindow` 等于 decoy，随后由真实会话取消并读回两个输入区均为空，不把激活函数返回值当作成功。`foregroundChangeSetup` 记录激活/同步返回值、接收线程确认及实际前台；`targetReadbackVerified` 在 10 轮成功后即记录，后续检查失败不会抹去正文读回证据。旧的父线程跨队列激活加 `WM_NULL` 在 `8ccf373c` 中双返回成功但前台仍为 target，证据保留，未将其记为通过。

`profile_tests.cpp` 使用 Qt Test 验证 `RuntimeProfile` 参数、目录标记、INI 和进程重启隔离。由 `MPASTE_BUILD_TESTS=ON` 启用；构建和执行入口见 `tools/windows/README.md`。

`FixtureSmoke.cpp` 提供测试构建专用的 `--fixture-smoke`。它必须和 `--test-profile <绝对目录>` 一起使用，运行真实 `ClipboardItem`、`LocalSaver`、`MPasteWidget`、板块服务、列表模型与预览对话框。默认模式通过内存 MIME 验证导出，并验证粘贴控制器拒绝写入系统剪贴板。

样本仅在指定 profile 内生成：中文、完整长文本、HTML、链接、颜色、640×360 图片和本地文件，共 7 条；每条包含额外 MIME。首次运行写入 `fixtures/seed.json`，重复运行只回读，缺失或损坏样本会失败，不自动补种。默认模式检查历史精确为 7 条，并验证中文、长文本前缀、HTML 搜索以及 Space 打开真实预览。存储和导出检查对比完整 HTML，包含两段正文和粗体标签，避免仅首段存在就误判成功。

产物保存在 `<profile>/artifacts/`：`fixture-report.json`、`fixture-panel.png`、`fixture-preview.png`。JSON 的 `scope=p01-environment-baseline`，`passed` 仅汇总 P01 环境基线 `checks`；`seedCreated` 区分首次与重启，`historyCount` 可检查重复；`systemClipboard.status=not_run` 表示没有执行系统采集或目标粘贴，不能视为真实桌面粘贴成功。

长文本尾部检索已在 P01a 提升为必须通过的 UI 断言；同时用 `LocalSaver::mimeSectionContainsKeyword` 检查磁盘 MIME 中的尾部。`observations` 保留 `search-full-long-text` 的 `uiMatched` 和 `payloadMatched`，UI 漏检会令 `checks`/`passed` 失败，不再作为可通过的已知缺口。

默认 fixture 还在隔离数据目录的 `P01aSearch` 板块保存 55 条合成历史，并以 `fixtures/p01a-search-seed.json` 标记首次种入。重复启动只回读，不重新写入。这些样本独立于原 7 条剪贴板历史；尾部关键词超过索引前 512 字符，Text 和 HTML 目标均在默认第二页。两种浏览模式覆盖索引完成前搜索、跨页尾部命中、别名、快速切词、搜索过程中切换类型、过滤计数/页内置顶以及清空后旧结果不得改变页码。断言追加到同一报告的 `p01a-*` 检查中；跨页置顶排序属于后续 P07。

显式 `--test-system-clipboard` 会改写共享的 Windows 剪贴板，只能在确认没有日常剪贴板监听实例后执行；使用另一个独立 profile，不能复用默认 fixture profile。它在创建监控器前直接写合成种子，不读取或备份原内容，再验证真实监控落盘，以及 `pasteToTarget`/SendInput 向独立受控 `QTextEdit` 接收进程粘贴后的正文读回。报告单独记录 `captureVerified` 和 `targetReadbackVerified`。测试结束时系统剪贴板保留合成文本，截图也只包含合成内容。

`verify.ps1` 默认保留本轮 profile、报告与截图，等待项目结束时统一提供清理文件。显式 `-CleanupProfiles` 只删除验证入口创建且带专属标记的本轮 profile，报告仍在 `build/p01-verification/`。不要清理用户 `.MPaste`、生产 INI、根目录运行包或可复用工具链。Linux/GNOME 专用回归不能在 Windows 上替代执行。

P02c独立类型卡片与安全元数据测试38/0，双配置4/4 CTest及两次fixture通过；默认未请求系统剪贴板，详见[P02c](../../docs/verification/p02c-type-cards.md)。

## P13d1 历史保留设置

既有 `profile_tests --settings-probe <profile> retention` 输出 value、unit、error JSON，供共享业务组 A 在新进程首次加载原始四键配置及核对成功保存后的恢复。此模式保留原 write/read、IPC 和 profile 断言，构造时通用设置保存不修改保留键。调用路径由 ApplicationContracts 复用合成临时 profile，不访问日常目录或系统剪贴板。
