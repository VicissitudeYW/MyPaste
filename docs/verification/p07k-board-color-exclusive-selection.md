# P07k 看板颜色重复激活保持单选

2026-12-07 在 D:/Projects/Cpp/MyPaste 实施，基准 HEAD 为 b017922339c157a37ed68dbee317e207236e723d。P04y 后续审计发现，已选颜色的普通 checkable 按钮再次激活会先取消 checked，而 selectedColor 赋相同字符串没有通知，导致选中点与焦点内圈消失。共享新建与编辑表单的色块现在设置 autoExclusive，同一 Row 的按钮维持单选，重复激活仍正常派发 clicked。

业务新增一行 autoExclusive，文件头与 qml/quick README 同步。现有正常新建取消方法保留 P04y 四阶段后，检查首色 Space 的 clicked 恰一次、唯一 checked、实际中心点与焦点内圈。一次 Tab 到第二色后连续两次 Space，各检查 clicked 计数、第二色值、唯一选中与实际像素，鼠标再次点击同色计数到三次，并按实际内圈可见状态核对。随后继续原八色导航、取消和 Esc，重开恢复首色和唯一选中。新增阶段使用运行时抓帧断言，留盘四 PNG 对应 P04y 前置四阶段。

一次正常 Quick Debug 构建 exit0、184058.8861 ms，入口为 ./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build。270 个构建输入摘要保持。build.log 留有既有 AutoMoc 提示和大型契约源码的窄化转换、QDateTime 弃用诊断。唯一方法 quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste 含初始化清理共3 PASS / 0 FAIL / 0 SKIP、310 ms，外层2142 ms、exit0、无强制终止，pasteRequested 与 publicationFailed 为零。

运行采用 Hidden/CreateNoWindow、offscreen/software、显式插件目录、1200×900/DPR1 合成屏幕与独立 profile，实际 Quick 宿主窗口268×168 DIP，系统剪贴板门禁关闭。契约日志无 WARN，应用 stderr 有一条 QFontDatabase 缺本地字体目录警告。覆盖当前单主题新建取消入口，共用编辑保存路径仅经源码核对。原生输入、其他主题、多屏/DPI和真实保存流程沿总项待验。P15r 对应其原冻结来源，P04w/P04x/P04y/P07k 将在 P15s 统一交付。

六份修前原件位于 build/p07k/before/，五份首轮完整源位于 first-source/，当前字节与冻结副本一致。五保护文件保持。构建48236、契约宿主13944、应用49092及观测conhost16452身份均已退出。原始运行由 current-run.json 指向，逐项核对见 build-result.json、inputs-after.json、source-after.json、protected-after.json 和 owned-processes-after.json。

Context7 查询 AbstractButton.autoExclusive 与 ButtonGroup.exclusive，6.11.2 无独立索引。两官方页和一次 Bing 查询均 HTTP200、零重试，官网滚动版本6.12.1，Bing 本次官方命中为零。实际运行使用6.11.2，原始响应与摘要位于 build/p07k/official-*。[AbstractButton](https://doc.qt.io/qt-6/qml-qtquick-controls-abstractbutton.html) [ButtonGroup](https://doc.qt.io/qt-6/qml-qtquick-controls-buttongroup.html)

真实验证后两组独立 Verifier 与干净上下文 Skeptic 均规格 PASS、质量 PASS，确认新增业务缺陷0项。累计证据几何口径发现1项，已将268×168 DIP更正归属于Quick宿主窗口并关闭，当前证据夸大及未关闭问题均0项。审查见 build/p07k/verifier-behavior.md、verifier-evidence.md 和 skeptic.md。
