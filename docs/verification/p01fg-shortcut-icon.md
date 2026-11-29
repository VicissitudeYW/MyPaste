# P01f/P01g 快捷键、图标与实例更新（2026-11-30）

用户在来源会话批准Win+Alt+V、要求更换应用图标，随后明确“更新实例，我已经退出应用了”。本轮接续已实现的改动，完成验证和新隔离实例启动；P01d/P01e的完整联合桌面验收仍未完成，P02继续等待。

## 交付范围

- 新手工profile使用Qt的`Meta+Alt+V`，对用户显示`Win+Alt+V`；同步种样、启动脚本、准备检查和活跃指南。普通用户已有快捷键不变。
- 托盘仍标注“MyPaste 手动验收”，去除写死的旧快捷键提示。应用名称、配置标识和数据路径不迁移。
- 新图标采用蓝紫色圆角底和白色叠页剪贴板，SVG为源，PNG为512×512，ICO含16/20/24/32/40/48/64/128/256九个尺寸。Qt窗口和托盘沿用原SVG资源路径，Windows EXE沿用RC。
- CMake增加ICO的`OBJECT_DEPENDS`。前轮检查发现ICO更新后RC未重新编译、EXE仍为七帧旧资源；补依赖后RC重新编译，当前EXE九帧与ICO逐帧SHA256相同。

## 新鲜验证

运行 `./tools/windows/build.ps1 -WithTests -Parallel 6` 和默认 `./tools/windows/verify.ps1`，构建成功，验证run为 **`p01-run-01c673ec9c4f485b8734e311aa8e31dd`**：

| 检查 | 结果 |
|---|---|
| CTest：runtime_profile、windows_receiver_handshake、windows_paste_focus | 3/3通过 |
| 两次fixture启动 | 115/115、103/103通过 |
| 手工准备、参数拒绝和重复准备不覆盖 | 通过，`manualPreparationVerified=true` |
| 根目录原运行包 | 20个文件SHA256不变 |
| 当前SVG重新渲染与PNG比较 | 512×512完整像素一致，透明角保留 |
| 当前SVG与ICO九帧 | 每帧在黑白背景合成后像素一致 |
| 当前ICO与EXE内嵌九帧 | 尺寸和逐帧SHA256一致 |
| 差异检查及独立只读审查 | 无阻断项 |

构建保留既有`scaleHeight`未使用变量警告和可选Vulkan头缺失提示，不影响本次构建；未因此修改无关UI或工具链。浅深底多尺寸预览见 `build/p01fg-shortcut-icon/icon-preview.png`。

## 更新实例

确认无MyPaste或脚本已知的其他剪贴板管理器进程后，复用原合成目录 `build/p01-manual-aa4ab8aa589c495e8e3d96c42e4ba4d3/手动 profile`。启动前确认`shortcut=Meta+Alt+V`，记录原6条历史的文件名和哈希，不读取真实历史或剪贴板正文。

2026-11-30 00:23（Asia/Shanghai），启动 `build/MPaste.exe --test-profile <原隔离profile> --test-system-clipboard --test-interactive --show`，PID为 **46096**。三秒存活检查和后续进程核对通过；日志确认`interactive true desktopIntegration true`及启动时面板`visible=1 active=1`，没有本轮快捷键注册失败。二进制SHA256为 `A00943D158040BE08B472D42CE00B1EABBFDBE3DCB1FF5F1F8753C92E524AF69`。

启动后历史核对发现旧启动样本文件哈希变化。先运行`tools/inspect_mpaste.py`，确认规范正文及唯一`text/plain`均为合成启动样本；日志和`ScrollItemsWidgetActions.cpp`显示既有去重路径把该条目移动到首位并更新持久化时间。将当前文件的时间字段仅在内存中还原至旧日志对应的2026-11-29 23:26:50.757后，整文件SHA256与启动前完全相同，证明差异仅为时间戳，MIME和其他字段不变；其余五个文件完整哈希一致。本轮未改该去重或保存代码，原文件不被诊断脚本回写。

此模式会将共享系统剪贴板替换为合成启动值，并将后续复制采集到隔离历史。用户已授权该手工实例更新；测试时继续只复制合成内容。原`session.json`失败记录、此前配置备份、旧测试EXE、所有profile和CSV均保留，根目录旧运行包不覆盖。

CUA库存未枚举出可操作的MyPaste窗口，因此本轮没有取得真实托盘截图或自动操作窗口，也没有注入Win组合键。日志中的启动可见状态不替代当前前台或视觉验收。实际Win+Alt+V唤起、托盘/DPI以及Explorer缓存显示仍待用户观察。

`status=started`只表示新实例已运行，不能据此认定粘贴正确。本轮默认回归明确`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`；随后手工启动凭据标记`desktopAcceptance=pending_user`。未重跑系统十轮、短锁恢复、持锁耗尽或等待切窗取消，P01d/P01e仍为未完成。

## 本地过程证据

- `build/p01fg-shortcut-icon/takeover-build.txt`、`takeover-verify.txt`：本轮命令输出。
- `build/p01-verification/p01-run-01c673ec9c4f485b8734e311aa8e31dd/`：CTest、fixture及summary。
- `build/p01fg-shortcut-icon/takeover-assets.json`、`takeover-embedded-icon.json`、`takeover-check-assets.py`、`takeover-render/`：本轮同源图标核对。
- `build/p01fg-shortcut-icon/takeover-launch.json`、`takeover-history-before.json`、`takeover-postlaunch-check.json`：新进程、二进制、历史基线和启动后保留核对；`takeover-timestamp-investigation.json`记录时间字段还原哈希证明。`takeover-source-receipt.json`在本地提交后记录对应源码提交。
- `.superpowers/sdd/2026-11-29-p01fg-shortcut-icon/progress.md`：执行与审查记录。
