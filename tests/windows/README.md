# Windows 隔离回归

P01b 新增 `paste_focus_tests.cpp`（CTest `windows_paste_focus`）：用真实会话和可控原生边界验证无效/重用目标、恢复超时、物理键等待、前台变化、发送失败、五种快捷键/终端映射及替换/取消收尾；不发送真实系统按键。`paste_receiver.cpp` 是测试构建专用的独立接收进程，只接受显式系统启用的 test profile 和本轮私有 local socket，在两个受控窗口读回合成正文。`PasteFocusSmoke.cpp` 在系统模式中执行 10 轮面板隐藏→目标恢复→正文读回，检查 decoy 为空，并在请求后切换到 decoy 验证拒绝发送。报告 `pasteRounds`、逐轮 `rounds` 和 `foregroundChangeRejected`；`Sent` 不代替正文读回。

系统测试必须先让受控接收窗口取得原生前台，再由该进程临时授权本轮父测试进程恢复测试面板；此授权仅针对具体进程，不改 OS 安全设置，且不用于生产发送路径。前提失败在 `prerequisite` 单独记录，外层 fixture 将整体状态归为 `failed`，0 轮不能当作通过；应在可交互桌面诊断原生前台，必要时点击合成接收窗口。辅助进程退出后不保留后台服务。

前台变化用例在请求开始后切换到 decoy，并用有界 `SendMessageTimeoutW(WM_NULL)` 等待接收进程处理异步激活；等待时以 `SMTO_BLOCK` 避免父进程先分发粘贴定时器。仍须实际 `GetForegroundWindow` 等于 decoy，随后由真实会话取消并读回两个输入区均为空，不把激活函数返回值当作成功。`foregroundChangeSetup` 记录激活返回值及实际前台；`targetReadbackVerified` 在 10 轮成功后即记录，后续检查失败不会抹去正文读回证据。

`profile_tests.cpp` 使用 Qt Test 验证 `RuntimeProfile` 参数、目录标记、INI 和进程重启隔离。由 `MPASTE_BUILD_TESTS=ON` 启用；构建和执行入口见 `tools/windows/README.md`。

`FixtureSmoke.cpp` 提供测试构建专用的 `--fixture-smoke`。它必须和 `--test-profile <绝对目录>` 一起使用，运行真实 `ClipboardItem`、`LocalSaver`、`MPasteWidget`、板块服务、列表模型与预览对话框。默认模式通过内存 MIME 验证导出，并验证粘贴控制器拒绝写入系统剪贴板。

样本仅在指定 profile 内生成：中文、完整长文本、HTML、链接、颜色、640×360 图片和本地文件，共 7 条；每条包含额外 MIME。首次运行写入 `fixtures/seed.json`，重复运行只回读，缺失或损坏样本会失败，不自动补种。默认模式检查历史精确为 7 条，并验证中文、长文本前缀、HTML 搜索以及 Space 打开真实预览。存储和导出检查对比完整 HTML，包含两段正文和粗体标签，避免仅首段存在就误判成功。

产物保存在 `<profile>/artifacts/`：`fixture-report.json`、`fixture-panel.png`、`fixture-preview.png`。JSON 的 `scope=p01-environment-baseline`，`passed` 仅汇总 P01 环境基线 `checks`；`seedCreated` 区分首次与重启，`historyCount` 可检查重复；`systemClipboard.status=not_run` 表示没有执行系统采集或目标粘贴，不能视为真实桌面粘贴成功。

长文本尾部检索已在 P01a 提升为必须通过的 UI 断言；同时用 `LocalSaver::mimeSectionContainsKeyword` 检查磁盘 MIME 中的尾部。`observations` 保留 `search-full-long-text` 的 `uiMatched` 和 `payloadMatched`，UI 漏检会令 `checks`/`passed` 失败，不再作为可通过的已知缺口。

默认 fixture 还在隔离数据目录的 `P01aSearch` 板块保存 55 条合成历史，并以 `fixtures/p01a-search-seed.json` 标记首次种入。重复启动只回读，不重新写入。这些样本独立于原 7 条剪贴板历史；尾部关键词超过索引前 512 字符，Text 和 HTML 目标均在默认第二页。两种浏览模式覆盖索引完成前搜索、跨页尾部命中、别名、快速切词、搜索过程中切换类型、过滤计数/页内置顶以及清空后旧结果不得改变页码。断言追加到同一报告的 `p01a-*` 检查中；跨页置顶排序属于后续 P07。

显式 `--test-system-clipboard` 会改写共享的 Windows 剪贴板，只能在确认没有日常剪贴板监听实例后执行；使用另一个独立 profile，不能复用默认 fixture profile。它在创建监控器前直接写合成种子，不读取或备份原内容，再验证真实监控落盘，以及 `pasteToTarget`/SendInput 向独立受控 `QTextEdit` 接收进程粘贴后的正文读回。报告单独记录 `captureVerified` 和 `targetReadbackVerified`。测试结束时系统剪贴板保留合成文本，截图也只包含合成内容。

`verify.ps1` 默认保留本轮 profile、报告与截图，等待项目结束时统一提供清理文件。显式 `-CleanupProfiles` 只删除验证入口创建且带专属标记的本轮 profile，报告仍在 `build/p01-verification/`。不要清理用户 `.MPaste`、生产 INI、根目录运行包或可复用工具链。Linux/GNOME 专用回归不能在 Windows 上替代执行。
