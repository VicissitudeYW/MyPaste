# P04u 完整设置窗口短工作区适配

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 的 `702e219` 基线上实施。根目录专属 CSV 跟踪五步，当前环境没有 `update_plan`。三个子智能体分别承担设置实现、最少契约和离屏运行器，root 负责统一验证、状态与提交。

完整设置原来把侧栏和六页页面栈直接纳入顶层强制最小布局，显示时恢复自然高度。短工作区会裁掉低位设置。现在将原有完整内容放入一个透明无边框 `QScrollArea`，标题栏留在滚动区外。Tab 和 Backtab 使用 Qt 的原生焦点揭示路径。侧栏也随完整内容滚动，这是本片采用的布局选择。

窗口在构造、显示、目标屏幕或可用工作区改变时执行局部 `fitToScreen()`。自然尺寸由内容、标题和边距计算，纵向溢出时预留竖向滚动条宽度，再夹限到 `availableGeometry()` 并重新限制位置。内容宽度小于其最小宽度的工作区允许横向滚动。根布局允许窗口收缩，内容布局保留原最小尺寸。连接按实际窗口和屏幕身份切换，旧连接先断开。

Qt Context7 的 `/websites/doc_qt_io_qt-6` 与 Qt 官方页面已核对 `widgetResizable`、布局约束、焦点滚动和 `setWidget` 的背景填充行为，当前官网版本为 6.12.1，未取得单独的 6.11.2 文档索引。项目固定 6.11.2 官方归档的 offscreen 源码另外逐成员核对，证据及摘要见 `build/p04u/offscreen-source-notes.md`。启动屏幕配置通过 `offscreen:configfile=...` 传入。[QScrollArea 官方文档](https://doc.qt.io/qt-6/qscrollarea.html)

首轮增量构建 exit0，185152ms。短屏 3 PASS / 0 FAIL / 0 SKIP、202ms，大屏 4 PASS / 0 FAIL / 0 SKIP、1349ms。但当时契约没有检查横向滚动范围，截图中右侧控件被裁，出现横条及额外 14 DIP 纵滚。原因是原根布局的强制最小约束覆盖了构造中的 784 DIP 固定宽，改为允许收缩后该固定宽实际生效。首轮源码、运行与原始截图保存在 `build/p04u/round1/` 及 `build/p04u/run-c0ee0e52d6aa464e929cd519ab9be47a/`。旧 P04m 截图宽 894 物理像素，其 DPR 未重新核定。

第二轮改为内容自然宽度并补入横向范围回归。两轮各执行一次既有增量入口 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。第二轮 exit0，183330ms，269 个实际输入的构建前后及契约后摘要全部一致。二进制 SHA-256 为 `c0e22347d7004b3f24b31356e0ae38af90ff30d27624c413cfdca5cf58fa38ef`。结果及快照见 `build/p04u/round2/`。第二轮脚本的 JSON 输出初始仍指向 `build/p04u/`，已按本轮启动时间核对后归档到 round2，路径记录见 `output-provenance.json`。

第二轮统一运行目录为 `build/p04u/run-669b4ad52c4a4beaba9220e630390df4/`。两档均使用 Qt 6.11.2、DPI 96、DPR 1，实际应用字体为 Microsoft YaHei UI、9pt。

| 离屏工作区 | 方法 | 实际结果 | 首显 frame | 首显视口 | 纵向/横向 maximum |
| --- | --- | --- | --- | --- | --- |
| 1200×480 | `settingsFitShortWorkAreaAndRevealFocus` | 3 PASS / 0 FAIL / 0 SKIP，156ms | 908×480 | 882×432 | 346 / 0 |
| 1200×1000 | 新方法及 `settingsButtonsSupportKeyboardFocus` | 4 PASS / 0 FAIL / 0 SKIP，1404ms | 894×826 | 882×778 | 0 / 0 |

新契约通过正常 show 夹限工作区外的位置，检查单滚动区、固定标题、六页方向键导航，在同一窗口缩到 320 DIP 后通过真实 Tab/Backtab 揭示低位滑块，最后 hide/show 恢复首显高度、滚动范围及合法位置。首显和重显要求横向 maximum 为零，较大工作区首显要求纵向 maximum 为零。大屏重显日志的视口尺寸记录在布局继续处理前，首显表格按对应首显记录填写。较大屏另运行原有浅深主题、设置开关及 Space 保存契约。

root 查看第二轮实际 `large/profile/artifacts/p04e-light-nav.png`，右侧两个组合框完整、整窗没有横向滚动条。两进程 exit0，未强制终止，耗时分别 2071ms 和 2182ms。字体目录各一条 WARN 及 offscreen 的 `propagateSizeHints()` 提示保留在原始日志。编译保留既有 AutoMoc、narrowing 和 deprecated 警告。

第二轮 15 个登记或观测所属进程身份全部退出，首轮六个登记身份此前已核对退出。第二轮记录见 `build/p04u/round2/process-recheck.json`。运行器核对的五项既有工作文件摘要全部一致，二进制前后摘要一致，`git diff --check` 通过。全部使用独立合成 profile、Hidden/CreateNoWindow、offscreen/software 和显式插件路径，系统剪贴板关闭。

当前验证覆盖两个初始离屏工作区与同实例人工缩短、重显。运行时屏幕/工作区变化的信号路径由源码审查核对。原生多屏、不同 DPR、真实键盘与日常桌面体验继续按 P03/P04 总项验收。此片构建为 Quick Debug，已有 P15o Release 的设置代码仍是此前版本。

真实验证后，两组独立 Verifier 分别审查几何/焦点与契约/证据，随后干净上下文 Skeptic 复核。三份均为规格 PASS、质量 PASS，确认新增缺陷及未关闭问题 0 项，报告分别为 `build/p04u/verifier-geometry.md`、`verifier-evidence.md` 和 `skeptic.md`。P02、EmEditor 与 P17c 的暂停要求继续适用，P18 已取消。