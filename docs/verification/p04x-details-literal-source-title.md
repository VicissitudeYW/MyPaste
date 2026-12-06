# P04x Widgets 详情来源标题纯文本

2026-12-07 在 D:/Projects/Cpp/MyPaste 实施，构建来源基准为 2b5251f8fc4f8e6e0b217b3b570142699b22467c，使用其上当前工作树。正常详情入口将来源名称与内容类型组合后交给 QLabel，默认 AutoText 会解析合法名称中的标签及实体字符。详情构造现显式设置 Qt::PlainText，正常 showItem 的来源组合与空来源类型回退继续沿用。

业务改动为 widget/ClipboardItemDetailsDialog.cpp 的一行设置，文件头与 widget README 同步。新增 widgetsDetailsHeaderKeepsLiteralSource，通过真实 showItem、显示和关闭覆盖空来源、`<b>Editor</b>` 与 `Code&lt;Lab`。空来源先取得当前语言的非空类型文字，其余来源按原文、分隔符和该类型逐字比较。三次均核对标题可见、PlainText 及同字体和全部相关布局属性的参考 QLabel sizeHint。scope guard 负责失败关闭与延迟删除交付。

一次正常 Quick Debug 增量构建完成，exit0、192024.5077 ms。入口为 ./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build。270 个构建输入前后摘要一致。日志保留 AutoMoc 提示、既有大型契约源码的窄化转换与 QDateTime 弃用诊断，构建结果与原日志位于 build/p04x/build-result.json 及 build.log。

一次隔离 QApplication 契约执行在 Qt 6.11.2 上通过，4 PASS / 0 FAIL / 0 SKIP、137 ms，包含初始化、清理、新方法及相邻 widgetsPreviewHeadersKeepLiteralAliasAndSource。精确 filter 为 widgetsDetailsHeaderKeepsLiteralSource,widgetsPreviewHeadersKeepLiteralAliasAndSource。外层执行1531 ms、exit0，无强制终止。QtTest原日志有12条 offscreen 插件 raise/propagateSizeHints 警告，宿主stderr另有1条QFontDatabase缺少Qt本地字体目录WARN，两方法均通过。

执行采用 Hidden/CreateNoWindow、offscreen/software、显式平台插件目录、1200×900/DPR1 合成工作区与独立 profile，系统剪贴板门禁保持关闭。两方法沿用单主题和内存合成 Text 条目。原生窗口、其他主题、多屏/DPI、真实来源采集和详情完整桌面体验继续按 P03/P04 总项验收。

五份首轮修改后源码和说明完整副本位于 build/p04x/first-source/，六份修复前原件位于 before/。五份首轮文件与当前字节一致，五保护文件摘要保持。构建宿主79996、契约宿主42048与应用79764均已退出，契约期间观测子进程零项。逐项记录位于 source-after.json、protected-after.json 和 owned-processes-after.json，完整运行由 current-run.json 指向。

Context7 已查询 QLabel 的默认 AutoText、富文本猜测与 PlainText 语义，6.11.2 缺少独立索引。两份官方页及一次 Bing 查询均 HTTP200、零重试，滚动官方页为 Qt6.12.1，搜索命中一项官方 QLabel 结果，其缓存标题为 Qt6.12.0。本片实际运行使用6.11.2。响应与摘要保留在 build/p04x/official-*，官方明确 AutoText 自动检测和 PlainText 按纯文本解释。[QLabel](https://doc.qt.io/qt-6/qlabel.html) [Qt TextFormat](https://doc.qt.io/qt-6/qt.html#TextFormat-enum)

真实验证后，两组独立Verifier分别核对业务契约与冻结证据，再由干净上下文Skeptic复核。三份均规格PASS、质量PASS，确认新增问题0项、当前证据夸大0项、未关闭问题0项。字体告警补录时流名一度误写stdout，已按原件更正为stderr并复核关闭。完整记录见build/p04x/verifier-behavior.md、verifier-evidence.md与skeptic.md。P15r 的三包交付对应其冻结来源，P04w/P04x 将在后续交付登记。
