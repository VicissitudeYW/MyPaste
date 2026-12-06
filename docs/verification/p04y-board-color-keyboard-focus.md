# P04y 看板已选颜色键盘焦点

2026-12-07 在 D:/Projects/Cpp/MyPaste 实施，基准 HEAD 为 589e5c7176ca654d2ed357fd756b9128de873cc5。新建与编辑看板共用颜色按钮，默认已选色块的外圈和中心点在 Tab 进入前后相同。现于已选且 visualFocus 成立时增加内部透明轮廓，使用既有选中点的 #15151b、4 DIP 内缩和 1 DIP 描边。该尺寸沿 P03h 的工程选择，按钮外尺寸为 24×24 DIP。

业务修改局限于 Main.qml 的背景子项，qml/quick README 同步。现有正常新建与取消契约扩展到同一首色的无焦点、Tab 进入、移出及 Backtab 返回。实际 QQuickWindow 抓帧按 mapToScene 和窗口 DPR 裁出色块，对比避开中心点、外边框和圆角的左内圈区域。进入后像素变化、移出恢复，四阶段中心选中点、checked 和 selectedColor 保持。四张 p04y-selected-color-*.png 保留在本轮 profile/artifacts 内。

一次正常 Quick Debug 构建 exit0、178839.1431 ms，入口为 ./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build。270 个输入摘要前后保持。原始 build.log 留有既有 AutoMoc 提示及大型契约源码的窄化转换、QDateTime 弃用诊断。构建结果和输入记录位于 build/p04y/build-result.json、inputs-before.json 和 inputs-after.json。

唯一精确方法 quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste 在 Qt6.11.2 上通过，含初始化清理共3 PASS / 0 FAIL / 0 SKIP、421 ms。外层2064 ms、exit0、无强制终止。Space 核对 clicked 恰一次、selectedColor 首色与零粘贴，随后继续既有八色导航、取消和 Esc 层级。Space 后的 checked、中心点及内圈保留仍属于接续单选逻辑片。源码审计已发现再次激活当前已选非互斥按钮可能清除 checked，详见 build/p04y/next-logic-scope.md。

执行采用 Hidden/CreateNoWindow、offscreen/software、显式插件目录、1200×900/DPR1 合成屏幕和独立 profile，实际弹窗宿主268×168 DIP，系统剪贴板门禁关闭。契约日志无 WARN，宿主stderr有一条 QFontDatabase 缺 Qt 本地字体目录警告。单主题新建入口已经验证，共用编辑入口沿源码读取范围保留。原生输入、其他颜色和主题、多屏/DPI、真实工作区和整体桌面体验继续沿 P03/P04 总项验收。

六份修前原件在 build/p04y/before/，五份首轮完整源在 first-source/，当前字节与冻结副本一致。五保护文件摘要保持。构建19868、契约宿主40076、应用82464及观测conhost23400身份均已退出。完整运行由 current-run.json 指向，逐项记录在 source-after.json、protected-after.json 和 owned-processes-after.json。

Context7 查询 Control.visualFocus 的 Tab/Backtab/ShortcutFocusReason 语义，6.11.2 无单独索引。官网 Control 与控件自定义两页及一次 Bing 查询均HTTP200、零重试，官网滚动版本6.12.1，Bing此次官方命中为零。实际运行使用6.11.2。原响应与摘要保留于 build/p04y/official-*。[Control](https://doc.qt.io/qt-6/qml-qtquick-controls-control.html) [控件自定义](https://doc.qt.io/qt-6/qtquickcontrols-customize.html)

真实验证后两组独立Verifier及干净上下文Skeptic均规格PASS、质量PASS，确认新增缺陷、证据夸大及未关闭问题均0项。Space后checked问题归属已按修前原件关闭误报，既有候选保留接续片。三份审查见build/p04y/verifier-behavior.md、verifier-evidence.md和skeptic.md。P15r三包对应其原冻结来源，P04w/P04x/P04y在后续统一交付登记。
