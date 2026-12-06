# P04w 正文编辑器 Tab 焦点导航

2026-12-07 在 D:/Projects/Cpp/MyPaste 实施，构建来源基准为 0fb31a015f2daaec4687b26eb0408a6c43397477，使用其上当前工作树。正文原有 Tab 与 Backtab 目标，但 TextArea 默认先处理按键并插入制表符。正文现设置 KeyNavigation.BeforeItem，沿用已有取消和保存目标。

业务改动仅为 qml/PanelItemEditor.qml 中的一行导航优先级，并按文件头同步 qml 与 quick README。新建、纯文本、富文本共用该正文控件。

一次独立 Qt Quick Test 在 Qt 6.11.2 上通过，8 PASS / 0 FAIL / 0 SKIP、30 ms，含初始化与清理。两个方法各有新建、纯文本和富文本三个数据行。正常 openNew/openText 使正文获得真实焦点，再通过无目标 keyClick 派发按键。正向正文→取消→保存→正文和反向正文→保存→取消→正文均可达，每步核对 text、纯文本和格式文本保持且零提交。普通 Return 新增换行，随后键入 x 并 Ctrl+Return，只派发一次对应宿主方法，核对来源身份、正文或 HTML 及版本。

夹具使用浅色640×480合成窗口、Segoe UI本机字体和宿主记录器。该组验证真实源QML的编辑与派发边界，磁盘写入由既有编辑切片覆盖。本片未运行完整应用或操作系统剪贴板。原生窗口、物理输入法、其他主题与短工作区体验继续按P03/P04/P10总项验收。

检查通过 Hidden/CreateNoWindow、offscreen/software、显式平台插件路径和独立临时目录执行，QML磁盘缓存关闭。PID 476 正常exit0，无强制终止，外层812.466 ms。五个源码/夹具输入和五保护文件运行前后摘要保持，观测到1个conhost子进程，已自然退出。完整首轮五文件副本与结果位于 build/p04w/green/，修复前源码副本在 build/p04w/before/。

正常入口 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 完成一次 Quick Debug 增量构建，exit0、140088.1577 ms。269个构建输入前后摘要一致，原日志保留一块既有AutoMoc诊断。构建宿主45388、QtTest宿主476及观测conhost26212均已退出，五保护最终保持。见build/p04w/build-result.json、inputs-after.json、owned-processes-after.json及protected-after.json。

Context7 已解析 Qt 文档并检索导航顺序，6.11.2无独立索引。两份官方页和一次Bing查询均HTTP200、零重试。官方当前页实际为Qt6.12.1，均明确默认AfterItem、TextArea插入Tab及BeforeItem导航示例，精确6.11.2行为另已由本地官方源码与本次运行核对。Bing十条结果无Qt官网命中，搜索未形成佐证。完整响应及摘要保存在build/p04w/official-*。官方链接如下。

- [Qt KeyNavigation](https://doc.qt.io/qt-6/qml-qtquick-keynavigation.html)
- [Qt TextArea](https://doc.qt.io/qt-6/qml-qtquick-controls-textarea.html)

真实验证后，两组独立Verifier分别核对按键兼容与契约证据，再由干净上下文Skeptic独立复核。三份均规格PASS、质量PASS，确认新增业务问题0项、当前证据夸大0项、未关闭问题0项。初稿conhost数量表述一项已按原记录修正并复核关闭，结果见build/p04w/verifier-behavior.md、verifier-evidence.md与skeptic.md。P15r便携交付仍对应其冻结来源，本片随后进入交付时另行登记。
