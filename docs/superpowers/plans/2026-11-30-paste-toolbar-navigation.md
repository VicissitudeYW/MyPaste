# P02b Paste 工具栏与导航 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 Quick 主面板顶部的临时 Basic 控件替换为接近 Paste 紧凑面板的搜索入口、胶囊导航和轻量图标。

**Architecture:** 沿用 P02a 底部宿主、苹方字体和共享内核，仅替换工具栏展示。新组件消费只读导航元数据并发出已有命令；Main.qml 继续拥有卡片选择与粘贴调用，不在组件内解析或发送剪贴板内容。

**Tech Stack:** C++17、固定 Qt 6.11.2 Quick/QuickControls2、MinGW 13.1、CMake 3.31.6；不升级依赖。

**Spec:** [UI 优先总方案](2026-11-30-paste-ui-first.md)；[Windows 总设计](../specs/2026-11-28-paste-windows-design.md)。

**状态：** 2026-11-30 用户批准后实施并完成。旧31/1已定位为测试点击/滚轮时钟混用，未为此改产品导航；一次独立审查及集中修复后，最终Quick36/0、Widgets14/0，两配置各4CTest/119+107fixture/20原文件哈希通过。原生矩阵继续待验；见[验证](../../verification/p02b-toolbar-navigation.md)。

## Global Constraints

- 只实施 P02b；类型卡片归 P02c，完整材质/动效/原生 DPI 矩阵归 P02d。
- 使用现有苹方族与 PanelTokens；不复制字体，不改变 Widgets 全局字体。
- 存储板块 ID 原样传递；`Clipboard`、`Stared` 可显示为“剪贴板”“收藏”，未知名称原样展示。
- 搜索仍仅过滤已载入预览；展开后保留“搜索已载入条目”提示，不增加未实现的筛选、建组或 Stack 按钮。
- 保留默认搜索输入、IME 预编辑、Enter 原格式、Shift+Enter 纯文本、下键进入卡片与 Esc 隐藏/取消。
- 不改 MIME、历史格式、懒加载、发布/重试/前台恢复；不重启当前实例，不自动运行系统剪贴板验收。
- 使用独立 `build/p02b-ui-build` 和 `build/p02b-widgets-build`；上一片可用构建和手工 profile 保留。
- 更新完成后将结果写入正式文档，再清理该片临时日志、探针、重复截图、备份、审查包及全 DONE 的 CSV；最终验收报告和待用 profile 保留。清理被策略拒绝时如实报告范围，不声称已删除。

## Review Focus

- IME 正在组词时点击或键入：搜索内容不得提前过滤，Enter 不得误触发粘贴；保留并扩展现有预编辑契约。
- 超长板块名、中文和未知 ID：文字省略不改变命令 ID，选择状态只跟随 host；由导航命令契约覆盖。
- 300×200 与 268×168 小窗口：搜索入口、当前板块及收起入口可达，导航溢出只在导航区滚动；由裁切及实际输入事件契约覆盖。
- 搜索、导航、清除之间切换焦点：无意外粘贴，收起仍取消等待；由搜索键盘及命令探针覆盖。
- 深浅色的悬停/按下/键盘焦点：状态清晰、苹方继承不丢失；固定合成状态截图与现有字体契约覆盖，不冒充原生 DPI 验收。

## P02b 具体方案（12 行）

1. 固定沿用已核对的官方紧凑面板参考，工具栏采用搜索图标、历史胶囊、彩色收藏圆点和轻量收起图标，去掉临时品牌文字及厚按钮外观。
2. 在 `QuickPanelHost` 增加只读 `navigationBoards`，每项仅含 `boardId/title/kind/color`；名称和图标用途与存储 ID 分离，底层板块及命令不变。
3. 新增 `qml/PanelToolbar.qml`，封装工具栏布局、导航项与搜索状态；`Main.qml` 只负责将组件信号接回现有 host 命令及卡片选择。
4. 新增 `qml/PanelIcon.qml`，用 QML Canvas 统一绘制搜索、历史、清除和收起的线性图标，不用 Unicode 字符代替图标，也不复制官方图片或应用标志。
5. 工具栏初值高 36 DIP、胶囊高 32 DIP、图标 18 DIP、细线 1.5 DIP；参数集中到 `PanelTokens.qml`，标为本地对照初值。
6. 空搜索以图标入口展示，默认仍可直接键入；点击、输入文字或 IME 预编辑时展开输入框，显示诚实的已载入范围提示与清除入口。
7. 历史使用轻背景选中胶囊，收藏使用既有板块色圆点；补齐悬停、按下和键盘焦点，切组后选中态只读取 `panel.selectedBoard`。
8. 宽度不足时先压缩并滚动导航区，保留搜索和收起可达；长名称省略，完整名称通过可访问性及提示提供，不压坏下方短卡片滚动。
9. 保留 `searchField` 的定位和默认焦点、预编辑保护、Enter/Shift+Enter、下键与 Esc；点击导航/清除后恢复搜索焦点，避免控件自行消费粘贴快捷键。
10. 先补导航 ID、窄屏可达、搜索展开/清除及焦点/IME 的失败契约，再最小实现；用真实 QML 点击/按键事件验证命令，截图仅辅助比较视觉。
11. 更新资源与所属 README，在两个新构建目录运行 build/verify 默认隔离回归；固定深浅色与窄屏样本对照，系统剪贴板和真实桌面项目继续单列待验。
12. 一次独立审查后集中修复，差异检查、定点本地提交；汇总最终结果后清理本片过程材料，不推送、不发版。

## 文件与接口

| 文件 | 变更与边界 |
| --- | --- |
| `quick/QuickPanelHost.h/.cpp` | 新增 `Q_PROPERTY(QVariantList navigationBoards READ navigationBoards CONSTANT)` 与 `QVariantList navigationBoards() const`，从现有 `boardIds()` 生成安全展示字段；保留旧属性以兼容测试/既有调用。`kind` 仅 `history/favorites/board`，`Clipboard/Stared` 使用已有常量和颜色，未知 ID 标题原样返回。 |
| 新增 `qml/PanelToolbar.qml` | 输入 `navigationBoards/selectedBoard/tokens`；信号 `boardSelected(string boardId)`、`searchCommitted(string text)`、`pasteRequested(bool plainText)`、`moveToCards()`、`hideRequested()`；只读 `inputMethodComposing`，方法 `forceSearchFocus()`；实际输入项仍名 `searchField`。 |
| 新增 `qml/PanelIcon.qml` | 输入 `name/color/size`，用 QML Canvas 绘制固定的四类工具栏线性图标，颜色/尺寸变化时重绘；不依赖系统符号字体或新增图标库。 |
| `qml/Main.qml`, `qml/PanelTokens.qml`, `qml.qrc` | 接线、工具栏参数、资源登记；卡片 delegate 只改必要的焦点引用，不改变内容版式。 |
| `tests/quick/ApplicationContracts.cpp` | 增加下方行为契约，命令探针同步提供新只读元数据；保留现有 P02/P02a 回归。 |
| `quick/README.md`, `qml/README.md`, `tests/quick/README.md` | 同步文件头、组件职责、接口与实际验证边界。 |
| 新增 `docs/verification/p02b-toolbar-navigation.md` | 记录最终构建/契约、状态对照、原生待验、过程材料实际清理结果。 |

## Task 1: 仅实施 P02b

- [x] 新增 `toolbarNavigationPreservesOpaqueBoardIds()`：输入 `Clipboard`、`Stared` 及长中文自定义 ID，核对安全元数据和显示名；真实点击后 host 收到完整原 ID，选中态一致，未知 ID 不凭空映射为历史/收藏。
- [x] 新增 `toolbarSearchEntryExpandsClearsAndRetainsFocus()`：空态聚焦时真实键入展开搜索，实际过滤已载入模型；点击清除恢复空筛选及搜索焦点，不触发 paste；IME 预编辑令输入可见但不提交筛选。
- [x] 新增 `toolbarControlsRemainReachableAtNarrowSizes()`：1440×360、800×360、300×200、268×168，等待实际 surface 完成 resize；断言搜索/当前导航/收起处于有效裁切区，溢出项经真实导航滚动及点击可达，下方短卡片回归仍绿。
- [x] 扩展现有 `focusedSearchRoutesShiftEnterToPlainTextCommand()` 与 `independentQuickHostRendersAndDefersImeSearchAndFailedPaste()`：保留真实 Main.qml 路由；覆盖导航/清除后 Enter 两种模式、预编辑 Enter 零发送与 Esc 隐藏。
- [x] 新增 `toolbarCapturesLightDarkAndInteractionStates()`：合成样本固定时间，输出深浅/窄屏、选中/悬停/键盘焦点；截图标注 offscreen 回退字体，继承现有根字体检查，不据图宣称原生 DPI/苹方通过。
- [x] 运行新测试，确认 RED 来自行为缺失；实现上述最小改动后，完整运行下方两配置命令及一次独立审查。仅有新的错误证据才重跑相应检查，不重复无关验收。
- [x] 集中修复审查的窄屏Tab焦点、名称/提示富文本解释与反向Tab搜索焦点；增加4个真实QML回归。清除最终收起另加断言，未改无失败证据的TapHandler顺序。
- [x] 将最终结果写入正式验证文档和项目记忆，检查差异，定点提交本片；按用户“先继续、最后统一删除命令”准备有界清理入口，实际新过程材料和全DONE CSV待用户执行`-Apply`，C01继续待清理，不伪报实删。

## 实施后的验证命令

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02b-ui-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02b-ui-build'
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02b-widgets-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02b-widgets-build'
git diff --check
git diff --cached --check
```

两配置构建及默认verify均通过，最终Quick报告`354a8c5c`、Widgets报告`458b1761`，具体计数和完整ID见验证文档。默认verify未加`-SystemClipboard`；原生IME、外部目标恢复、实际格式读回及多屏DPI仍需后续桌面验收。API已按AGENTS使用Context7、公开搜索、官方页和本机固定6.11.2源码补核，索引版本限制单列在验证文档。

## 规划自检

- 用户明确的 Paste 紧凑外观、苹方、UI 优先与逐片推进分别落到视觉参考、字体继承、范围和单 Task 中；不重新设计风格或添加虚构功能。
- 五类审查输入分别由导航命令、搜索/IME、窄屏裁切、键盘路由与状态截图覆盖；新接口与组件信号在文件表中定义，存储 ID 不随显示名称变化。
- 本片已批准实施并完成实现/隔离回归；历史三轮停止结果及后续根因均保留。P02b完成不等于P02整体桌面通过，也不提前开始P02c/d。
