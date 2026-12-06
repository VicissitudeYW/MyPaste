# P14m Widgets 大预览关闭生命周期

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

`ClipboardItemPreviewDialog` 在 `reject()`、`closeEvent()`、`setVisible(false)` 和非自发 `hideEvent()` 中推进现有 `previewToken_`，同时清除 `revealPending_`。`setVisible` 虚入口覆盖宿主通过 `QWidget *` 调用 `hide()`，包括尚未首显时再次隐藏的路径。400 ms fallback 沿原 token 条件失效，后台载荷沿原 token 条件丢弃。

两处 0 ms 图片 `resetZoom()` 捕获排队时的 token，执行时核对当前请求及图片页。`revealSizedToContent()` 在 `show()` 返回后再次核对 token 和实际可见性，show 事件同步关闭或换项时中止原请求后续的 raise、激活、焦点和适配。非自发隐藏按关闭当前请求处理，窗口系统 spontaneous hide 沿原最小化语义处理。

方案见 `build/p14_close_audit/plan.md`。当前工具未提供 `update_plan`，步骤以根目录专属 CSV 跟踪。Qt 虚 `setVisible`、显式 hide 与 hideEvent 语义已经 Context7 `/websites/doc_qt_io_qt-6` 核对，直接 Qt 官方 QWidget 页面 HTTP 200 交叉核对见 `build/p14_close_audit/qt-official.json`。当前工具未提供独立 web 搜索，使用直接官方页面交叉核对。

## 验证

完整 Quick Debug 命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 2 -BuildDirectory build`，退出码 0。日志与退出记录见 `build/p14_close_audit/build.log` 和 `build-result.json`。构建保留既有 AutoMoc、QDateTime 弃用、narrowing 及未使用 previewStyleSheet 警告。

新增三个宿主契约组，以 hidden/offscreen/software、显式 Qt 平台插件路径和独立 GUID profile 运行，契约确认测试 profile 且系统剪贴板关闭。

- `widgetsPreviewCloseInvalidatesPending` 包含八行，首显前分别 reject、close、QWidget 指针 hide 和 setVisible(false)。每种动作分别放行后台 MetaCall，或丢弃该 MetaCall 以隔离 fallback。等待至少 450 ms 后核对零 Show、正文仍为 loading、窗口仍隐藏，然后重开新条目，再隐藏并跨过 fallback 时间核对。
- `widgetsPreviewOldResultCannotReplaceNewItem` 在 A 的后台结果能经主线程投递前关闭 A 并立即打开 B，核对 B 正文与可见性跨过 450 ms。
- `widgetsPreviewClosedImageCallbacksKeepZoom` 单独投递图片后台 MetaCall，暂不投递该回调新排队的两个零延时适配。图片实际首显后隐藏、放大，再投递旧回调，核对实际画布尺寸保持及窗口隐藏，随后重开文字条目。

新增三组与 P04k/P04n/P04o 的三个相邻组一次运行，含初始化清理共 **25 PASS / 0 FAIL / 0 SKIP**，12869 ms。PID 58904 exit0，已退出，原始记录见 `build/p14_close_audit/first-contracts-result.json` 及其中 profile 的 `artifacts/application-contracts.txt`。宿主二进制 SHA256 为 `B5D37E8A13DAC1AE3AEBEC69F020529DC492F8A11E57913B26DE4911BA16F308`。

P04p 使用既有 `tests/widgets/run_link_preview_focus.ps1 -BuildDirectory build/p14_close_audit/p04p-adjacent` 重新编译当前真实 `LinkPreviewPane.cpp` 并运行，**10 PASS / 0 FAIL / 0 SKIP**，392 ms，PID 80464 exit0，已退出。原始记录见该目录 `contracts.txt`、`result.json` 和编译日志。

## 审查

两组独立干净上下文 Verifier 分别核对生命周期/并发与契约/证据，随后第三个独立干净上下文 Skeptic 复核，三者均为规格 PASS、质量 PASS、确认缺陷 0 项。Skeptic 确认的证据归因夸大为 0 项。三者核对审查快照与原始输出，未重跑应用，结论由实施者整理保存于 `build/p14_close_audit/verifier-lifecycle.md`、`verifier-contracts.md` 和 `skeptic.md`。审查前六份文件摘要保留于 `review-hashes.json`，最终报告仅补入本段审查结论与保护核对结果。

## 边界

以上验证使用合成内容、独立 profile 和 offscreen。spontaneous 最小化、物理快捷键、多屏/DPI、真实桌面焦点和原生窗口管理体验未动态验收。同步 show 事件内关闭/换项后的防激活由代码核对，新增契约主要覆盖已排队的后台、fallback 和图片适配。图片契约在关闭后投递旧适配再重开文字，A→B 契约覆盖后台正文旧结果。后台读取继续按现有线程完成，失效处理在主线程消费端生效。offscreen 的 raise/propagateSizeHints 提示及字体目录警告保留在原始日志。五条保护路径的 SHA256 前后一致，见 `build/p14_close_audit/protected-before.json`、`protected-after.json`。两个登记测试 PID 58904、80464 均已退出，见 `process-check.json`。`git diff --check` 通过。专属 CSV 完成后副本保存在 `completed-todo.csv`，根目录临时 CSV 在收尾删除。
