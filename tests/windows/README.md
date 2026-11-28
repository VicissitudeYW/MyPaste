# Windows 隔离回归

`profile_tests.cpp` 使用 Qt Test 验证 `RuntimeProfile` 参数、目录标记、INI 和进程重启隔离。由 `MPASTE_BUILD_TESTS=ON` 启用；构建和执行入口见 `tools/windows/README.md`。

`FixtureSmoke.cpp` 提供测试构建专用的 `--fixture-smoke`。它必须和 `--test-profile <绝对目录>` 一起使用，运行真实 `ClipboardItem`、`LocalSaver`、`MPasteWidget`、板块服务、列表模型与预览对话框。默认模式通过内存 MIME 验证导出，并验证粘贴控制器拒绝写入系统剪贴板。

样本仅在指定 profile 内生成：中文、完整长文本、HTML、链接、颜色、640×360 图片和本地文件，共 7 条；每条包含额外 MIME。首次运行写入 `fixtures/seed.json`，重复运行只回读，缺失或损坏样本会失败，不自动补种。默认模式检查历史精确为 7 条，并验证中文、长文本前缀、HTML 搜索以及 Space 打开真实预览。存储和导出检查对比完整 HTML，包含两段正文和粗体标签，避免仅首段存在就误判成功。

产物保存在 `<profile>/artifacts/`：`fixture-report.json`、`fixture-panel.png`、`fixture-preview.png`。JSON 的 `scope=p01-environment-baseline`，`passed` 仅汇总 P01 环境基线 `checks`；`seedCreated` 区分首次与重启，`historyCount` 可检查重复；`systemClipboard.status=not_run` 表示没有执行系统采集或目标粘贴，不能视为真实桌面粘贴成功。

长文本尾部仍执行真实 UI 检索探针，并直接用 `LocalSaver::mimeSectionContainsKeyword` 检查磁盘 MIME 中的尾部。当前默认分页模式存在已复现的全文搜索缺陷：候选模型先按 512 字符索引过滤，尾部命中条目没有进入深搜候选；独立切片 `P01a` 修复。报告在 `observations` 记录 `search-full-long-text` 的 `uiMatched` 和 `payloadMatched`，失败时 `knownGaps` 明确记录 `uiMatched=false`，且 `outcome=baseline_passed_with_known_gaps`。它不会伪装成全文检索通过；P01 环境通过不代表此产品缺陷已修复。

显式 `--test-system-clipboard` 会改写共享的 Windows 剪贴板，只能在确认没有日常剪贴板监听实例后执行；使用另一个独立 profile，不能复用默认 fixture profile。它在创建监控器前直接写合成种子，不读取或备份原内容，再验证真实监控落盘，以及 `pasteToTarget`/SendInput 向受控 `QTextEdit` 粘贴后的正文读回。报告单独记录 `captureVerified` 和 `targetReadbackVerified`。测试结束时系统剪贴板保留合成文本，截图也只包含合成内容。

清理仅删除验证入口创建且带专属标记的临时 profile；需保留报告与截图时先导出产物。不要清理用户 `.MPaste`、生产 INI、根目录运行包或可复用工具链。Linux/GNOME 专用回归不能在 Windows 上替代执行。
