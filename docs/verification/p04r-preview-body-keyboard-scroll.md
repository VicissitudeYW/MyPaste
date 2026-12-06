# P04r Widgets 预览正文键盘滚动

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 的 `286bcf7` 基线上实施。

## 改动

预览正文 `QTextBrowser` 在只读和鼠标选择配置后设置 `Qt::TabFocus` 及 `setTabChangesFocus(true)`，可沿现有头部按钮的 Tab 链进入和离开正文。聚焦时复用预览操作的 `#5B8DEF` 边框色，沿原有边框宽度绘制。

Down、PageDown、Home、End 使用 Qt 只读导航。对精确 Ctrl+Home/End，仅当 browser 是当前可见页、实际获得焦点且事件来自 browser 或 viewport 时，将垂直滚动条移到首尾。Space/Esc 关闭及 Return/Enter 粘贴沿用既有对话框处理。

Qt 文档经 Context7 `/websites/doc_qt_io_qt-6` 核对，并直接读取 Qt 官方 QTextEdit 页面与匹配的 Qt 6.11.2 源码交叉核对。mouse-only 只读分支对无修饰 Home/End 的处理是局部增加 Ctrl 首尾操作的依据。当前工具没有独立 web 搜索。此前只读审计给出源码范围，正式验证结果使用本轮记录。[Qt QTextEdit](https://doc.qt.io/qt-6/qtextedit.html) [Qt 6.11.2 源码](https://github.com/qt/qtbase/blob/v6.11.2/src/widgets/widgets/qtextedit.cpp#L1297)

## 验证

初次构建在父流程切换工作区安排时被中断，记录在 `build/p04r/build.log`，退出 1。随后恢复 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 2 -BuildDirectory build`，配置与增量构建退出 0，约 198.4 秒。恢复日志及退出记录为 `build/p04r/build-resume.log` 和 `build-resume-result.json`。日志保留既有 AutoMoc、QDateTime 弃用和 narrowing 警告。

新契约 `widgetsPreviewBodySupportsKeyboardScroll` 使用 240 行合成正文，分别覆盖浅深主题的纯文本和富文本。经真实 `showItem()` 等待后台正文和首显，从实际焦点发送 Tab 到正文，检查边框像素、聚焦前后几何、Down/PageDown、Ctrl+Home/End、原生 Home/End、正反 Tab、无焦点时的旧 Ctrl+End 投递及 Return/Enter/Space/Esc。Return 和 Enter 各核对一次 `pasteRequested`。

本轮运行新契约及 `widgetsPreviewActionsSupportKeyboardFocus`、`widgetsPreviewCloseInvalidatesPending`、`widgetsPreviewOldResultCannotReplaceNewItem`、`widgetsPreviewClosedImageCallbacksKeepZoom`。合计 **22 PASS / 0 FAIL / 0 SKIP**，12948 ms。新契约四行，头部操作六行，关闭生命周期八行，旧正文和图片回调各一行，另含初始化和清理。运行使用 Hidden/offscreen/software、显式平台插件路径和独立 GUID profile，新契约确认测试 profile 且系统剪贴板禁用。

命令为 `./build/p04r/run-contracts.ps1 -Phase first`。原始 QtTest 输出位于 `build/p04r/first-4be6f7a32ba24efbb3d975298b3fc69d/profile/artifacts/application-contracts.txt`，进程及二进制摘要记录位于 `first-contracts-result.json`。二进制 SHA256 为 `CFD987F45605C7BE835B3910FB39ADC24D8CFBF411FD5DE60065B4F7066AF56A`。测试 PID 41332 exit0，退出状态已核对。五条保护路径前后 SHA256 一致，见 `protected-before.json`、`protected-after.json` 和 `process-check.json`。`git diff --check` 通过。

## 审查

两组独立干净上下文 Verifier 分别核对正文焦点与按键范围，以及契约和证据。随后第三个独立干净上下文 Skeptic 复核，三者均为规格 PASS、质量 PASS，确认缺陷 0 项，证据夸大 0 项。主流程整理的结论位于 `build/p04r/verifier-keyboard.md`、`verifier-evidence.md` 和 `skeptic.md`。六个审查文件摘要保留于 `review-hashes.json`，收尾仅补报告结论和 MEMORY 完成状态。

## 边界

本轮覆盖离屏合成按键、浅深主题的焦点边框像素与现有相邻入口。物理键盘、原生窗口焦点、多屏/DPI、Windows 高对比系统切换以及真实目标接收仍按总项保留。图片和专用链接页沿现有组件处理，本轮相邻契约覆盖其头部与关闭行为。无溢出的短正文及正文页切换到图片/链接时的隐藏 browser 焦点由局部条件和既有布局逻辑核对，未新增独立动态数据行。offscreen 的 raise/propagateSizeHints 提示和 Qt 字体目录警告保留于日志。

方案为 `build/p04r/plan.md`。当前工具未提供 `update_plan`，步骤通过根目录专属 CSV 保持恰好一项 IN_PROGRESS。收尾时保存完成副本并删除临时 CSV。
