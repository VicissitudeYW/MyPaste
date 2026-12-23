# Paste Stack 焦点与消费验证

2026-12-14 首次验证，2026-12-15 补充原生窗口与逐项消费检查。全程使用独立配置和合成数据，未启动日常实例、访问系统剪贴板或使用个人历史。

## 产品决定

- Paste 官方的“清空历史”不可撤销，因此 MyPaste 不新增清空历史撤销入口。
- Stack 中的“撤销”仅针对最近一次成功消费队列条目，保留现有行为；它与清空历史不是同一类操作。

## 代码边界

- `qml/FloatingPasteStack.qml` 使用 `Qt.WindowDoesNotAcceptFocus`。本机 Qt 6.11.2 的 Windows 插件在 `qwindowswindow.cpp` 设置 `WS_EX_NOACTIVATE`，由 `qwindowscontext.cpp` 处理 `WM_MOUSEACTIVATE`。`quick/QuickPanelHost.cpp` 里的同名消息分支属于 `QuickPanelAcrylicBackdrop`，与浮窗无关。
- `ClipboardApplication::publishStackEntry` 在仅复制模式下等待发布确认。有粘贴目标时还要求发送回调成功。失败时停止，保留当前项及后续项。发送成功只说明发送端完成操作，未读回目标正文。
- 拖放只有结果为 `Qt.CopyAction` 时消费条目，取消或其他动作不出队。`PasteStackSession::undoLastConsume` 每次恢复最近一次消费及其原有位置，可按相反顺序逐次恢复。
- 关闭浮动 Stack 会清空临时队列，隐藏则保留队列；主对话框的分离路径会保留队列。
- 设置页的历史补识别入口明确写成“图片与 Office 图像”，与后端同时处理 `Image` 和 `Office` 条目的实现一致。

## 2026-12-15 私有桌面与离屏复核

开发版 `build/dev/MPaste.exe` 的 SHA-256 为 `138697EE69FA6D9790B42870E30742CBFB33B3B79F91F0E6AAD5B92C83ED55C7`。本轮只改测试与记录。下列目录均在 `build/contracts-20261215/`，日志和三张合成截图在各自的 `profile/artifacts/`。

| 运行条件 | 结果（通过 / 失败 / 跳过） | 目录 |
| --- | --- | --- |
| 私有桌面，Windows D3D11，默认渲染循环，关闭垂直同步 | 7 / 0 / 0 | `native-focus-f7bdb5f9f5a44463ab12d6979aef657a` |
| 软件离屏，相同五项加初始化和清理 | 7 / 0 / 0 | `stack-offscreen-373f946cc10e4c859b39d788186fc3d6` |
| 软件离屏，1200×1000 完整应用契约 | 287 / 0 / 7 | `full-stack-b2cac521e6fb45e08d8a1bc706176bdd` |

原生测试启动器在未切换到用户桌面的专用桌面上启动进程。`quickFloatingStackConfirmsEachConsumption` 在显示输入框前核对 `MPASTE_FOCUS_TEST_DESKTOP` 与当前线程桌面名。浮窗 HWND 具有 `WS_EX_NOACTIVATE`，直接发送 `WM_MOUSEACTIVATE` 返回 `MA_NOACTIVATE`。在显示浮窗及交互前后的检查点，`GetActiveWindow`、`GetFocus` 均指向同线程的受控输入框。

测试通过 QTest 点击“复制下一项”，使用内存发布器和合成目标。拒绝发布时保留两项，模拟前台变化时在发布前取消。重试成功只消耗第一项，撤销后两项顺序恢复。批量流程中第一项发布成功，但测试配置禁止发送，结束回调只收到一次 `false`，两项都保留。日志中通用的剪贴板发布提示来自注入的内存后端。

离屏信号记录 `stack-popup-trace-4b204ce9a1c84f629f901a7f48e52fd5` 显示，确认框关闭后 Overlay 才得到宽高。原截图中的文字重叠来自过早抓图。改为等待窗口暴露、弹窗尺寸就绪、按键完整可见且互不重叠，抓图后点击取消。复核两组截图均能看清设置、确认内容和浮窗条目。

应用边界检查和四项基础 CTest 通过。全套跳过四行需单独运行的 OCR、一个原生窗口区域检查和两个性能矩阵。尚未验证用户桌面的物理点击、跨进程前台切换、目标实际接收或默认垂直同步下的体验。

## 2026-12-14 隔离验证

使用 `build/dev/MPaste.exe`、Qt 6.11.2、`QT_QPA_PLATFORM=offscreen`、新的临时 `--test-profile`：

1. `quickClipboardPreferencesAndFloatingQueue`：3 passed，0 failed，832 ms。验证浮窗创建、不接收焦点标志、连续收集开关、暂停时停止收集、关闭后的队列清理。
2. `pasteStackKeepsIndependentSnapshotsAndRestoresConsumedOrder`、`pasteStackDragConsumesOnlyAnAcceptedCopyAndCanBeUndone`、`pasteStackCollectsOnlyOptedInLiveCopies`：5 passed，0 failed，20 ms。验证独立快照、成功消费撤销、仅 Copy 拖放消费和显式收集。
3. 修改历史补识别入口文案后，`build/dev` 增量构建成功；`quickHostClearsOnlyEligibleHistoryWithCheckedResults`：3 passed，0 failed，595 ms，确认清空保护与设置页 OCR 说明仍通过。增量构建后的 Stack 回归仍为 5 passed，0 failed，20 ms。

这些用例只证明 Qt/业务层契约，不能代替真实桌面上的 `GetForegroundWindow`、线程焦点、外部点击回焦或异步目标窗口消费验收。真实桌面验收仍待用户从托盘完全退出旧实例后重新打开当前快捷方式并观察；本轮没有启动、关闭或重启日常实例。

## 精确清理

已删除四个未被报告引用的过程目录：

- `build/p04au-temp-9648ef746d1f488596031a6a9b2fb511`
- `build/p04au-1245f3e89bb34066be4c83a6431eb570`
- `build/p15y-release-20261213-r1`
- `build/p15x-release-20261211-p04aj-p03aa-p03ab-r3`

后两者只含 `package-result.json`，均为受限环境在启动子进程时失败，未产生包、EXE 或证据。`build/dev`、报告引用的构建和截图、回滚包、Qt 源缓存、根目录运行文件及所有源码改动均保留。

