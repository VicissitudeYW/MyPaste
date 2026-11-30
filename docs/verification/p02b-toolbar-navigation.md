# P02b 工具栏与导航验证

2026-11-30。沿用用户批准的12行方案，实施基线`79c60f4`，分支`codex/p01-windows-isolation`。本片完成轻量搜索、胶囊导航与收起图标、一次独立审查及集中修复、双配置默认隔离回归。P02b按实现/隔离验证完成收尾；P02c/d未开始，P02原生桌面剩余项目仍待验。

## 实现范围

- `QuickPanelHost.navigationBoards`只提供`boardId/title/kind/color`。Clipboard、Stared使用既有常量、颜色和中文显示名；未知ID原样传递，不按排序位置推断用途。
- `PanelToolbar`封装搜索入口、导航胶囊/色点与收起；Main只接回现有命令。空搜索默认接收键入，点击、文字或预编辑展开，提示为“搜索已载入条目”；清除和导航后回到searchField。
- `PanelIcon`以Canvas绘制搜索、历史、清除、收起线图标。沿用Quick专用苹方选择，不更改Widgets字体；卡片类型版式留P02c，不新增尚未实现的筛选、Stack或建组按钮。
- 搜索和收起固定在导航两侧，只有导航区横向滚动。长名称省略但保留完整可访问名称与纯文本提示，命令始终传完整ID。Tab/反向Tab移入被裁切项时滚入视口，焦点移动不选择板块，Space才激活；延迟布局优先揭示当前键盘焦点，无导航焦点时才揭示选中项。
- MIME、持久化、懒加载、发布/重试/前台恢复未改；未覆盖根运行包、未停止用户应用、未自动启动桌面或系统剪贴板验收。

参考沿用已核对的官方紧凑图`build/paste-ui-planning/paste-compact.png`，SHA-256为`972DADE5316D01D9EFA1EBDDE95B247B8F48D1974A7640D7F7798ABA1152F24C`。本地间距/尺寸为对照初值，不冒充官方精确测量。

## 历史失败与本次定因

1. 新契约先在旧实现得到27通过/5失败，原因是缺navigationBoards、panelToolbar和clearSearchButton；先观察行为RED再实现。
2. green2/3/4均31/1。先前等待惯性结束、切板后处理排队定位仍未闭环，按三轮规则停止并提交交接。最后现场为268×168、搜索展开、nav宽75.12/content234.24/x31.76，失败在末项点击之前。保留该历史结果，不改写为通过或正文粘贴失败。
3. 用户继续后，diagnose5开启`qt.quick.flickable.wheel`诊断，仍31/1，并明确记录`insufficient elapsed time: can't calculate velocity -9.029`。滚轮时间倒退，Qt直接忽略了事件。
4. 固定Qt6.11.2源码核对：QtTest鼠标点击推进`lastMouseTimestamp`虚拟时钟；`QTest::wheelEvent`经`qt_handleWheelEvent`使用QWindowSystemInterface墙钟；Flickable比较当前输入与上次指针事件时间并拒绝非正间隔。混用两种测试时钟构成根因，不是产品导航步幅不足。
5. 仅增加测试工具`wheelQuickItem`，使用同一QtTest鼠标时钟构造QWheelEvent并送入真实QQuickWindow。保留一次`QPoint(-600,0)`滚轮、末项完整可见、真实点击及完整opaque ID断言；未绕过ListView路由，也未为此修改产品。monotonic6为32/0，随后完整默认verify再次32/0。

官方来源为固定版本的[QtTest鼠标工具](https://github.com/qt/qtbase/blob/v6.11.2/src/testlib/qtestmouse.h)、[QtTest滚轮工具](https://github.com/qt/qtbase/blob/v6.11.2/src/testlib/qtestwheel.h)、[QWindowSystemInterface](https://github.com/qt/qtbase/blob/v6.11.2/src/gui/kernel/qwindowsysteminterface.cpp)及[Flickable](https://github.com/qt/qtdeclarative/blob/v6.11.2/src/quick/items/qquickflickable.cpp)。本次Context7解析为`/qt/qtdeclarative`并查询滚轮实现，返回dev文档，具体行为再以下载成功的固定6.11.2官方源码及运行诊断补核。公开搜索返回200但未提取出官方链接，不将搜索本身称为API证明。

## 最终隔离回归

| 项目 | Quick | Widgets |
| --- | --- | --- |
| 构建目录 | `build/p02b-ui-build` | `build/p02b-widgets-build` |
| 默认报告run ID | `354a8c5c7f1d4cd5a72ea570ab45662c` | `458b17617e8b40c19d260abb10cfbed2` |
| CTest | 4/4通过 | 4/4通过 |
| 应用契约 | 36通过/0失败 | 14通过/0失败 |
| 两次fixture | 119/107项，0失败 | 119/107项，0失败 |
| 原运行文件 | 20个SHA-256不变 | 20个SHA-256不变 |
| 系统剪贴板/原生手工 | 未请求/未运行 | 未请求/未运行 |

完整报告位于各构建目录的`p01-verification/p01-run-<上述ID>/summary.json`，其中`passed=true`、`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`。`profile-tests.txt`记录各4/4 CTest；两份`fixture-report.json`分别119/107项、0失败。最终应用契约及状态图位于`build/p02b-ui-build/p02-contract-profile/artifacts/`。已查看本次最终浅色1440焦点与深色300按下合成图，截图使用offscreen软件渲染和原有msyh回退，不能称为原生苹方/玻璃/DPI验收。

覆盖完整ID/模型切换、搜索真实键入/清除/最终收起/焦点、IME预编辑不筛选/不粘贴、导航及清除后的两种Enter模式、1440/800/300/268尺寸的有效裁切和真实滚轮点击、Tab/反向Tab与Space、名称及提示的字面标记和零图片加载，以及深浅色悬停/焦点/按下。已有短卡片正文/时间滚动回归仍通过。审查前的`99644674`、`e7be0210`各项也曾通过，但最终证据使用本表修复后的当前源码版本。

## 独立审查

仅派一次fresh-context reviewer，覆盖本片全部源码差异（包括新增QML）、契约与五类Review Focus；未重复派审查。接受2项Important，并将其Minor“反向Tab搜索无可见焦点”按主输入入口影响重判为Important，同一修复阶段闭环：

| 问题 | 修复及行为证据 |
| --- | --- |
| 窄屏Tab焦点落在裁切项 | 当前焦点项滚入视口；延迟的尺寸/内容回调也优先焦点，避免又滚回已选项。正反Tab不切组、Space才传完整ID。 |
| 名称及Basic提示默认AutoText | 导航Text和提示contentItem明确PlainText；同宽度/字体/省略规则的独立PlainText参考验证字面显示，真实image provider验证`<img>`零请求。 |
| 收起搜索反向Tab无边框 | TextField使用activeFocus与Tab/Backtab两种focusReason；固定Qt6.11.2模板没有visualFocus，不套用Button属性。 |

`review-red11`在4个目标行为得到32通过/4失败，其中图片探针实际请求1次。`review-green14`为36/0，最终完整Quick verify再次36/0。清除搜索的最终收起断言通过，未假设或修改父TapHandler顺序。中间GREEN12为35/1、GREEN13为34/2：字宽测试错误地拿自然字宽122比较宽120控件内的省略结果108，改用相同布局的独立Quick纯文本参考；另捕获延迟选中项定位覆盖焦点定位，已由统一焦点优先策略修正。

新回归的前置条件也单独定因：空TextInput的`boundingRect()`是文字绘制边界（空内容仅光标宽度），不是32DIP控件命中区域，测试改用实际item几何并保留祖先/窗口裁切；显示后的排队几何校正曾使悬停坐标从604移到384，输入前处理布局队列，未以延长等待或放松断言掩盖。固定6.11.2的[QQuickTextInput源码](https://github.com/qt/qtdeclarative/blob/v6.11.2/src/quick/items/qquicktextinput.cpp)确认前一行为。

API补核：Context7的仓库索引未提供6.11.2，最近6.11.3返回内容未回答提示问题，随后使用`/websites/doc_qt_io_qt-6`取得Text.AutoText/PlainText及ToolTip定制说明；本机固定6.11.2 Basic ToolTip源码确认需要覆盖contentItem。公开搜索及[官方Text](https://doc.qt.io/qt-6/qml-qtquick-text.html)、[Controls定制](https://doc.qt.io/qt-6/qtquickcontrols-customize.html)均HTTP200，正文确认文本格式及两个视觉子项；不据当前在线文档升级依赖。

明确延后：类型卡片留P02c；原生材质、DPI、多屏、动效留P02d；真实IME、系统剪贴板、外部前台及格式读回留P02待验矩阵；动态新增/重命名板块归P07。CONSTANT元数据符合当前固定会话，不据本片承诺动态更新。

## 手工预览入口

仅运行PrepareOnly，未启动应用。入口指针为`build/p02b-ui-build/prepared-profile.txt`，对应`p02-manual-4827a5c0c7b7481680c0016459b8f291/synthetic-profile`，4条合成样本，保留旧P02a手工profile。

用户需要观察新UI时，先从托盘退出其他剪贴板管理器，再执行；这一步会以合成种子替换系统剪贴板：

```powershell
$profile = (Get-Content 'D:\Projects\Cpp\MyPaste\build\p02b-ui-build\prepared-profile.txt' -Raw).Trim()
& 'D:\Projects\Cpp\MyPaste\tools\windows\p02.ps1' -BuildDirectory 'build/p02b-ui-build' -Ui quick -ProfileDirectory $profile
```

Win+Alt+V唤起，Esc收起，托盘退出。真实IME、外部目标恢复/格式读回、多屏DPI、原生材质仍待后续桌面验收；不得把默认隔离绿灯拼作这些项目通过。

## C01清理状态与统一命令

旧清理清单的24个目标（3目录、21份全DONE CSV）现场核对已全部不存在，旧自删脚本也已不存在，旧合成手工profile仍在；这是当前文件系统核对，不伪造或重放用户执行日志。

本片收尾提供`build/cleanup-p02b-process.ps1`，默认仅预览，`-Apply`才删除。范围严格为`build/p02b-work`、本片`.superpowers/sdd/2026-11-30-paste-toolbar-navigation`及本片全DONE CSV；保留所有源码、正式文档、可用构建、p01-verification正式报告、官方参考、合成手工profile和根运行包。脚本无CIM依赖，执行前拒绝未完成切片/运行中的MPaste或font-probe，验证绝对路径、reparse和Git跟踪边界，前后核对32个保护文件哈希，成功后写`build/p02b-cleanup-result.json`并自删。

已通过PowerShell parser0错、禁用CIM/禁止Remove-Item下的默认预览，以及未完成切片和模拟运行进程时删前拒绝。新范围尚未实删，按用户要求最后给一个统一命令：

```powershell
& 'D:\Projects\Cpp\MyPaste\build\cleanup-p02b-process.ps1' -Apply
```

本次决策及代价：原codex分支原地继续（缺少linked-worktree隔离，靠定点暂存保护）；客户端无可用计划工具，用根CSV与ledger人工同步；按用户要求先UI后清理（暂留过程材料）；未完成时保留本片证据（临时占用磁盘）；窄屏测试依赖固定QtTest导出的同一输入时钟（Qt升级时需复核）。
