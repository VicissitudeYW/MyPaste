# P04t 颜色编辑器短窗口焦点可见性

2026-12-07 在 `D:/Projects/Cpp/MyPaste` 的 `1b15501` 基线上实施。当前工具没有 `update_plan`，根目录专属 CSV 跟踪五步，实施期间保持一项 IN_PROGRESS。

## 触发与改动

在 268×168 的合成窗口中打开带 Alpha 的原生颜色，编辑器为 252×152。正常输入区高 104 DIP，HEX 位于内容坐标 44–72，Alpha 位于 76–104，均完整可见。无效 HEX 的校验提示使输入视口缩为 84 DIP。Tab 到 Alpha 后实际 activeFocus 为 true，但 contentY 仍为 0，底部 20 DIP 被裁。正确反向键路的原始失败为 `build/p04t/observed/results.txt` 的 2 PASS / 1 FAIL / 0 SKIP、269ms。

`PanelColorEditor.qml` 增加局部 `revealFocusedField()`，以 `mapToItem(viewport.contentItem)` 取得内容坐标，与 `contentY` 和视口高度比较，再夹限到合法滚动范围。HEX/Alpha 获得焦点、输入视口高度或内容高度变化后经 `Qt.callLater` 运行。视口小于字段高度时优先揭示字段顶部。按钮持焦时函数返回，手动滚动不触发持续拉回。

Qt Context7 分别核对 `/qt/qtdeclarative` 与 `/websites/doc_qt_io_qt-6`，前者当前返回 6.11.3，后者是当前页面索引。另以 Bing 搜索和 Qt ScrollView/Flickable 官方页面交叉核对，HTTP 均为 200，原始响应见 `build/p04t/qt-scroll-docs.responses.json`。当前网页标题为 6.12.1。项目沿用既有内容坐标方式，未引入 Qt 6.11 才提供的 `positionViewAtChild`。[ScrollView](https://doc.qt.io/qt-6/qml-qtquick-controls-scrollview.html) [Flickable](https://doc.qt.io/qt-6/qml-qtquick-flickable.html)

## 定向验证

独立 Qt Quick Test `tests/quick/tst_colorEditorFocus.qml` 相对导入真实颜色编辑器、滚动组件和 tokens。固定浅色、scale 1、本机 Segoe UI 字体，通过真实 `openColor` 和键事件观察九个状态，包括有效与无效 HEX 的正反 Tab、Alpha 持焦校验、220→168 高度压缩和关闭重开。合成 host 的保存调用计数始终为 0。

修复后的源检查为 **3 PASS / 0 FAIL / 0 SKIP、376ms**，见 `build/p04t/green/results.txt`。无效 HEX 的 Alpha contentY 从 0 调整为 20，九个检查点均有实际焦点且完整可见。测试直接加载工作树组件，输入快照保存在各阶段的 `source/` 目录。最终夹具在原六个观察点之后追加三个相邻状态，旧源失败与最终源通过的夹具摘要因此不同。

第一次 `build/p04t/red/results.txt` 在 Qt Quick Test 发送 Tab 加 Shift 后停于反向焦点断言，只得到前两个正常观察点。夹具改为发送 `Qt.Key_Backtab` 加 Shift 后取得上述实际遮挡证据。该首次按键编码失败保留。三次源检查 PID 为 13660、46652、42296，均已退出，退出记录见各阶段 `run.json`。

一次 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 完整 Quick Debug 构建 exit0，135115ms，记录为 `build/p04t/build-result.json`。构建保留既有 AutoMoc 警告。322 个构建输入的前后摘要一致。

隔离 GUID profile 中运行 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickColorEditorKeepsSourceAlphaAndExactMimeUndo`，结果为 **3 PASS / 0 FAIL / 0 SKIP、518ms**，覆盖既有颜色来源、Alpha、版本及完整 MIME 撤销入口。原始日志为 `build/p04t/contracts-6647d0c3e4444488aeb64c0da05bd87a/artifacts/application-contracts.txt`。宿主 PID 79728 exit0，观测到的 console host PID 75964 已退出，临时 OCR 目录残留零。记录位于 `contracts-result.json` 与 `process-check.json`。

五个保护路径的 SHA-256 一致，见 `build/p04t/protected-before.json` 与 `protected-after.json`。`git diff --check` 通过。

## 审查与范围

真实验证后，两组独立干净上下文 Verifier 分别审查业务及证据，随后独立干净上下文 Skeptic 复核，均为规格 PASS、质量 PASS，确认新增及未关闭问题 0 项。原始报告为 `build/p04t/verifier-logic.md`、`verifier-evidence.md` 和 `skeptic.md`。

宿主 stderr 保留 Qt 缺少 lib/fonts 目录提示。其他主题、文本颜色短窗、视口小于字段高度、按钮持焦和手动滚动分支仅按当前源码核对，九个动态检查点的范围按上文解释。

本轮使用 Hidden/CreateNoWindow、offscreen/software 和显式平台插件路径，所有输入均为合成数据。测试字体由本机 FontLoader 指定。原生窗口、物理键盘、实际宿主字体、多屏/DPI 与系统高对比切换继续按 P03/P04 总项验收。

P02 与 P17c 的原生诊断仍遵守本会话三轮上限。P18 已取消。
