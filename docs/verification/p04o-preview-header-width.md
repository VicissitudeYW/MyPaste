# P04o 大预览长标题与来源名宽度约束

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

Widgets 大预览的标题与副标题使用局部 `PreviewHeaderLabel`。水平方向的 `QSizePolicy::Ignored` 使完整文字的自然宽度不再形成布局最小宽度。两个标签继续保存完整 `QLabel::text()`、`Qt::PlainText` 与原生 `sizeHint()`，别名优先、来源回退及事实组合沿用现有逻辑。

可用宽度足够时使用原生 QLabel 绘制，溢出时按当前字体的 `QFontMetrics::elidedText(..., Qt::ElideRight, ...)` 绘制省略字符串。该局部绘制沿用当前 palette、启用状态、文字对齐与布局方向。标题和副标题的 tooltip 通过 `Qt::convertFromPlainText` 生成，名称中的标签与实体字符以完整字面原文提供。

Qt 官方 API 经 Context7 核对，并直接读取官方 [QSizePolicy](https://doc.qt.io/qt-6/qsizepolicy.html)、[QFontMetrics](https://doc.qt.io/qt-6/qfontmetrics.html)、[QToolTip](https://doc.qt.io/qt-6/qtooltip.html) 和 [Qt GUI 纯文本转换](https://doc.qt.io/qt-6/qt-sub-qtgui.html#convertFromPlainText) 页面。直接读取的 HTTP 状态与段落保存在 `build/p04o/qt-official-notes.txt`。本子流程未获独立 web 搜索工具，网页交叉核对使用上述官方页面。

## 红绿验证

修复前已加入 `widgetsPreviewLongHeadersStayWithinScreen`，并以独立 profile、hidden/offscreen/software 运行真实 `showItem()`。浅深主题各覆盖长别名、无别名时的长来源标题、短别名搭配长来源副标题，共六个合成文本数据行。名称使用重复的 `<b>Literal&amp;Header</b>_`，兼顾长宽与字面显示。

修复前 Quick Debug 构建 exit0，六个数据行均因超宽失败，含初始化和清理共 2 PASS / 6 FAIL / 0 SKIP，441 ms。800×800 DIP 可用屏幕上的窗口达到 18315 或 22815 DIP，既有屏幕约束宽度为 768 DIP。红运行 PID 58156 已退出，记录见 `build/p04o/red-build-result.json`、`red-contracts-result.json` 和 `contracts-987882afde424a68b4b06b1ff43f0498/artifacts/application-contracts.txt`。

首轮修复 Quick Debug 构建 exit0，175667 ms。六个数据行含初始化清理共 8 PASS / 0 FAIL / 0 SKIP，877 ms，PID 38884 已退出。随后补齐完整 tooltip 及长短名称切换的 tooltip 原文断言。

最终构建命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit0，193357 ms，见 `build/p04o/final-build.log` 与 `final-build-result.json`。构建保留既有 AutoMoc、QDateTime 弃用与其他契约 narrowing 警告。

最终精确 FILTER 为 `widgetsPreviewLongHeadersStayWithinScreen,widgetsPreviewHeadersKeepLiteralAliasAndSource,widgetsPreviewActionsSupportKeyboardFocus`，共 15 PASS / 0 FAIL / 0 SKIP，3474 ms。记录见 `build/p04o/final-contracts-result.json` 和 `contracts-2bc7368b64874a60984dbedcf78c3543/artifacts/application-contracts.txt`。二进制 SHA256 为 `D66203605CF8860EF8E8A4F5152C7483F36116F66A49113ACC006536B8D51DCE`。

最终长名称契约检查窗口不超过屏幕上限、完整 frameGeometry 落在可用屏幕内、标题与副标题原文、操作组和关闭按钮的完整正几何及头部互不重叠。每个溢出标签的实际 grab 与同样式原生 QLabel 绘制的预计算省略字符串逐像素比较。tooltip 按 HTML 解码后与完整标签原文一致，同一窗口重开短名称后再次核对宽度、原文与 tooltip。相邻 P04k 验证字面显示及原生 sizeHint，P04n 验证浅深主题文本、图片和链接的键盘焦点与现有信号语义。

六张 P04o 合成帧保存在最终 profile 的 `artifacts/p04o-{light,dark}-{0,1,2}.png`。主流程查看浅色长别名 `light-0` 与深色长来源副标题 `dark-2`，其余四帧由同组几何、文字和像素断言覆盖。PID 66504 已正常退出，见 `final-process-check.json`，三项保护路径 SHA256 一致，见 `final-protected-after.json`。`git diff --check` 通过。

## 审查与边界

两组独立 Verifier 与干净上下文 Skeptic 的规格和质量结论均为 PASS，确认新增及未关闭问题均为 0 项。报告分别见 `build/p04o/verifier-layout.md`、`verifier-contract.md` 与 `skeptic.md`。三者核对冻结源码、构建和原始契约证据，未重跑应用。契约组另查看六张最终 P04o 帧，Skeptic 查看其中三张。主流程已核对六份审查输入与冻结摘要一致。

首次同时启动第二组 Verifier 时命中全局四线程上限，两组因此分别在独立干净上下文中串行运行，之后再由第三个干净上下文执行 Skeptic。审查路由使用平台子 Agent，源码修复后未产生额外发现或修复轮次。

运行只使用合成文本、图片与链接，并在契约内确认系统剪贴板关闭。新增长名称矩阵使用文本预览。800×800 DIP 为 offscreen 屏幕，最窄可用区域、真实桌面、物理 DPI、多屏与原生 tooltip 悬停体验仍按 P04 总项保留。tooltip 已验证完整转义内容与更新，原生提示窗口未动态展开。P04n 的 OCR、保存和浏览器边界沿用其正式报告。

构建工作树含父流程 P14j 的 `qml/ClipboardCard.qml`、`tests/quick/tst_cardMotion.qml` 及既有 `qml.qrc` 来源。本片定向验收上述 Widgets 行为。原暂停树与 P17c 交接树的 `qml/Main.qml` 连同主树 `qml.qrc` 均按初始摘要保护。offscreen 的 raise/propagateSizeHints 提示与现有字体图标回退在原始日志和截图中保留。
