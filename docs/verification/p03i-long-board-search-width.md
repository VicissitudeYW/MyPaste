# P03i 长看板名下的展开搜索宽度

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线 `a9c6a10`。父任务授权本片实现、隐藏离屏回归、独立审查与精确提交。`update_plan` 返回 unsupported，根目录专属 CSV 保持唯一 IN_PROGRESS。

## 问题与布局选择

合法40字符看板名使用40个合成W。600 DIP工具栏展开搜索并输入query时，原代码先按完整标题预留导航，搜索框仅32 DIP，左右padding共64 DIP，有效正文区为−32 DIP，搜索与清除图标叠合。同宽短名Board A的搜索框为258 DIP。

本片只调整PanelToolbar.qml的宽度表达式。导航预留取当前看板实测按钮宽度与工具栏一半宽度的较小值。已有正文、预编辑或输入法组合时，搜索最小宽度为左右padding加一个toolbarIconSize。空输入保留原胶囊最小宽度，既有searchMaximumWidth与43%上限继续参与分配。一半分配及18 DIP文字保底属于本地工程选择。

最终600 DIP长名搜索为172 DIP，正文108 DIP。300/216 DIP长名搜索为82 DIP，正文18 DIP。600 DIP短名仍为258 DIP，正文194 DIP。极窄输入只保证部分正文与光标可读，完整查询仍由TextField的既有水平滚动承载。IME分支由源码条件核对，本片没有动态注入真实输入法预编辑。

## 最终同版夹具红绿

`tests/quick/tst_toolbarSearchWidth.qml` 相对导入真实PanelToolbar、PanelTokens和PanelIcon。四套色板为普通浅深与P03h两套合成高对比，600/300/216 DIP搭配短名和40W长名。36个数据行加初始化清理共38项，检查正文几何、600 DIP正文实际像素、图标不重叠、整行有界居中、Return与清除单次派发、焦点保持、Tab揭示和Space切板、改宽及重命名后的查询保持。216 DIP空展开搜索单独检查History与Board A完整标题。

| 运行 | PASS / FAIL / SKIP | 时长ms | PID | 证据目录 |
| --- | --- | --- | --- | --- |
| 原组件与最终夹具 | 14 / 24 / 0 | 2174 | 52900 | build/p03i/redFinal |
| 真实源100%最终夹具 | 38 / 0 / 0 | 3400 | 51764 | build/p03i/final |
| 真实源150%逻辑缩放 | 38 / 0 / 0 | 3473 | 39276 | build/p03i/scale150 |
| 真实源200%逻辑缩放 | 38 / 0 / 0 | 3446 | 44948 | build/p03i/scale200 |
| 未改P03h焦点夹具 | 28 / 0 / 0 | 6636 | 74280 | build/p03i/focus |

最终夹具SHA256为 `ED78795CD542BE2AA7702AC214D571381876CCF9214E221501C0BFF91996E91F`。原组件SHA256为 `BB84FCFA80481FD57AB97047412CA0E0DB60CABB33038C6E95FDA95D55CAF3E0`，最终组件为 `58D2C8E3B6F764EA9D1450AC19B1BBAB8FB223808AFFB3150CA03E5A63D62848`。redFinal以首红冻结组件加载最终夹具，仅将相对导入改为同目录。原始与转换后夹具均保留，真实源三档最终回归使用仓库正常测试入口。

首次夹具红14/24、2185ms、PID81984及首次100%绿38/0、3417ms、PID84976保留在red与green。最终夹具增强前的首次150%和200%各30/8，PID76088/50116，失败仅为600 DIP像素ROI；frame.width/parent.width尝试后150%仍30/8，PID47404。这三次过程记录分别在scale150-initial、scale200-initial和scale150-coordinate-ratio。

## 缩放采样修正

独立诊断实测当前Qt6.11.2 offscreen/software路径在150%时，grabImage仍返回640×160，图像内实际内容按1.5倍绘制并裁切，frame.width/parent.width为1。正式夹具改用fixture.Screen.devicePixelRatio换算正文像素坐标，排除cursorRectangle水平范围两侧各1 DIP，并要求超过20个ink像素且至少3个命中列。三档36个正负样本中，24个正文样本排除光标后命中35–61个ink像素、14–26列，12个纯光标样本由20个原始像素降为0像素与0列。

独立诊断最终六组带真实正负断言的结果，正文每档10/0、光标负例每档6/0，含各组初始化清理。只使用 `build/p03i/diagnostic-pixel/scale{100,150,200}-asserted-{positive,cursor}` 作为断言证据。诊断前期一次导入拼接编译失败、统计阶段直接返回true及verified目录替换未插入断言的记录均保留在diagnostic-summary.json，未计入正式通过证据。

两档QT_SCALE_FACTOR属于逻辑缩放。缩放PNG裁切，像素结论限于正文ROI，整行边界来自另行逻辑几何断言。已查看100%深色高对比长名和200%浅色长名正文代表帧。

## 完整构建与宿主回归

首次 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build/p03i/app` 在两个C++测试翻译单元报告cc1plus内存不足，PID70888、194938ms、exit1。原日志保留为initial-build.*。同一专属目录改为Parallel 2继续完整Quick Debug，PID74964、194904ms、exit0。输出保留WrapVulkanHeaders提示，第二轮stderr有一条既有qWaitFor返回值未使用警告，首轮完整编译警告另保存在原日志。

最终二进制SHA256为 `1B5E87422D403BC93846B910273209B766A2CF46D429EBAFDF266E14FB85D4D1`。独立空profile运行七组既有宿主契约，含初始化清理为9 PASS / 0 FAIL / 0 SKIP，3483ms，PID37500、exit0。组名与精确命令在build/p03i/host/run.json，覆盖展开/清除/焦点、Shift+Enter、窄窗入口、宽窗居中完整标题、紧凑标题、Tab揭示及Backtab搜索焦点。

宿主保留两条Main.qml入场动画duration的undefined到int QWARN，出现在focusedSearchRoutesShiftEnterToPlainTextCommand的合成宿主中。stderr另保留Qt fonts目录提示。该宿主回归没有专项注入长名像素，长名结论来自真实源组件夹具。真实Windows输入法、高对比系统切换、多显示器、物理DPI与原生桌面验收仍属后续边界。

## 范围、来源与审查

本片六个提交路径为PanelToolbar、独立搜索宽度夹具、两个所属README、本报告和MEMORY。片前20项保护文件摘要涵盖原有脏qml.qrc、P17c CSV、两篇P07a文档、tools/__pycache__、Main/Token/Icon、P03h/P04p/P14l所属源码与证据。两个README通过原文逐字节前缀检查，MEMORY已登记本片完成状态，L1按提交后短哈希回填并amend。构建使用当前工作树原有qml.qrc。

Context7核对Control的padding/availableWidth、TextInput预编辑及Screen.devicePixelRatio，并直读Qt官方三页HTTP200完成交叉核对，摘要在build/p03i/official-web-crosscheck.json。Context7未覆盖准确6.11.2索引时返回当前文档，动态结论绑定本机Qt6.11.2。当前客户端未提供独立网页搜索工具，网页核对采用官方页面直读。

两组独立Verifier与干净上下文Skeptic均为规格PASS、质量PASS，确认新增及未关闭缺陷均为0项。审查原文为build/p03i/verifier-source.md、build/p03i/verifier-evidence.md和build/p03i/skeptic.md，三者均已实际读回。正式审查前已运行源组件、完整构建、最小宿主及git diff --check，收尾再次核对20项保护摘要、两个README原文前缀、既有MEMORY正文与34个登记PID，当前登记PID存活数为0。