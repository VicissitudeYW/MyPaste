# Active Tasks

- 当前无进行中切片。
- 并行语法：`- [ ] T2 标题 | depends_on: T1 | parallel: worktree | branch: codex/<name> | status: running`；只用于无依赖且文件互斥的切片，扇出/回收遵循 `PROTOCOL §6`。

## Dead Ends

- [2026-12-19] Release 构建在系统内存吃紧时用 Parallel 4/2 易触发 `cc1plus` OOM；改用 `--parallel 1` / `-Parallel 1` 可稳定编译至 100%。
- [2026-12-19] 私有 Win32 desktop 无法提供真实前台输入（`SetForegroundWindow` 返回 false、`GetForegroundWindow()==0`）；这是探针桌面限制，不能将合成鼠标消息伪装为真实桌面点击或红灯。
- [2026-12-19] 旧 native-menu 崩溃（`0xc000041d`）无转储/调用栈，根因未定论；已用手动 Widgets popup 绕开并通过真实桌面物理验收，不再对旧 native 路径做猜测式修补。证据见 `docs/verification/quick-tray-menu-2026-12-18.md`。
- [2026-12-19] 两个高频 Qt 坑：① Qt Quick 具名 `Keys.onLeftPressed`/`onRightPressed` 默认 `event.accepted = true`，早退透传必须显式置 `false`；② Widgets `QLayout::SetMinAndMaxSize` 容器改子网格列数时，必须自底向上逐层 `invalidate()/activate()` 祖先布局，否则 `minimumSize` 仍锁在旧宽度。

## 当前交接

- **产品目标**：MyPaste 收口为纯剪贴板 Paste 面板；继续完善显隐、选择、滚动和交互动效，维护 Apple 风格图标与 Quick 桌面入口，完成与 Paste macOS 的功能对照和范围分类。
- **已确定减法**：MCP、本地写作、同步/共享/配对及多设备不属于当前产品；生产入口已移除，旧配置/凭据/历史只保留兼容边界。多屏暂不考虑。
- **撤销与材质边界**：清空历史不实现撤销（Paste Stack 仅保留最近一次消费撤销）；Windows DWM Acrylic 默认关闭，非 DWM 磨砂仅登记后续评估。
- **当前桌面交付**：2026-12-29 Quick Release 已安装（C1 陶土珊瑚长尾夹与瓷白便签图标，macOS/MyDockFinder 80.5% HIG 留白比例；EXE SHA-256 `4CCDE37D6979FBB5A834B2FAC31C8DD2943E71365A819D305D43D205D9F7DBF0`，前版 `3740500D09428113B3668A795C083D23DD6A33E6A7332E32909B883C99E604FF`，桌面 `MyPaste.lnk` `--ui=quick --show`）。
- **未提交工作树改动**：`resources/mpaste.{png,ico,svg}`、`resources.qrc`、`resources/README.md` 及 7 个 C++/测试文件中的 `mpaste.png` 引用共 12 个文件尚在工作区未提交。
- **构建与空间**：`build/` 仅保留活跃增量测试目录 `build/visual-contract-release-20261219`（CTest 5/5）。
- **前端待收口与开放项**：`P04aa` 预览/编辑/菜单/设置整屏余差，`P14n` 显隐/选择/滚动动效；P02 EmEditor 焦点/短锁与 P15p Actions 暂停不盲目重试；P05–P13 真实接收、复杂 OCR、系统拖放与 GNOME 验收继续开放。

## 验证与环境

- Windows 一键聚合检查：`pwsh -NoProfile -File scripts/check.ps1`（Release 构建用 `-Parallel 1`；私有工具链位于 `%LOCALAPPDATA%/MyPasteDev/toolchains`，Qt 6.11.2 / MinGW 13.1 / CMake 3.31.6）。
- 调试必须使用隔离 `--test-profile`、合成数据和独立 TEMP；不得访问真实剪贴板/历史/配置，或启动、退出、覆盖日常 MyPaste。
- 跨会话交接固定使用 `PROTOCOL §4.1` 四字段；离屏/私有桌面证据不得冒充 DWM、物理 DPI、物理输入或目标应用接收。
- 保留 `.agent/patterns.md` 与 `.agent/MEMORY.md` 两层记忆；保持 `.mpaste` v4–v7 兼容、原始 MIME、懒加载与敏感过滤；UI 留主线程，磁盘 I/O 走服务层；无证据不重写 `QuickPanelHost` tray/menu 所有权。

## 历史决策与踩坑索引（L1）

> L1 只保留关键词与可回指入口；完整契约、日志和旧版记忆仍在 Git/L2。

- [2026-12-23] `QUICK-MOTION-POLISH-1`：Quick 横向列表鼠标滚轮平滑阻尼映射（支持垂直/水平滚轮、触控板与减少动态效果） → `qml/Main.qml:scrollCardsByWheel`、`tests/quick/ApplicationContractsPanel.cpp:quickWheelScrollsHorizontallyWithReducedMotionSupport` | commit `69a7bea`
- [2026-12-23] `QUICK-IMAGE-PASTE-FILE-1`：Quick 图片右键新增「作为文件粘贴/复制」，复用 `QuickNativeDrag` 临时 PNG 导出与代次保护发布链路 → `quick/QuickNativeDrag.cpp:pasteImageAsFile,copyImageAsFile`、`qml/Main.qml:pasteImageAsFileMenuItem,copyImageAsFileMenuItem` | commit `ce41c4c`
- [2026-12-23] `COLOR-UNIFY-1`：QuickPasteStack 颜色文本识别统一复用 `ColorCardBody::colorFromText`（支持 hex 与 `rgb()/rgba()`） → `widget/QuickPasteStack.cpp:swatchColorForText`、`tests/quick/ApplicationContractsCards.cpp:quickPasteStackRecognizesHexAndRgbColorText` | commit `1480380`
- [2026-12-23] 降熵 `DE-06`：`WindowBlurHelper.*` 迁至 `utils/`，从 `QuickPanelHost.cpp` 抽出 `QuickPanelAcrylicBackdrop.*`（-250 行），移除 `MPasteWidget.cpp` 死 `enableBlurBehind` → `utils/WindowBlurHelper.*`、`quick/QuickPanelAcrylicBackdrop.*` | commit `76fedab`
- [2026-12-23] 降熵第 1–2 轮：移除死编译 C++、9 个未引用 QRC 资源、孤立 `images/`、`MPasteWidget.moc` AutoMoc 警告，收敛 QML 43 处 `ContentType` 魔法数字至 `qml/PanelTokens.qml`，精简 `utils/README.md` → `qml/PanelTokens.qml` | commit `eaa860f, 70c987b`
- [2026-12-22] Quick 交互与设置收口：卡片普通左键单击选中与双击粘贴、冷启动前景激活、折叠搜索框 Left/Right 直达、托盘手动 popup 前台激活、设置卡片预览动态 2/3 列 → `qml/ClipboardCard.qml:chosen,activated`、`quick/QuickPanelHost.cpp:showPanel`、`qml/PanelToolbar.qml:handleHorizontalKey`、`widget/MPasteSettingsWidget.cpp:updateCardStyleColumns` | commit `27ceac9`
- [2026-12-17] DE06 退役模式在 profile/宿主初始化前拒绝 → `utils/RuntimeProfile.cpp:RuntimeProfile::configure`、`tests/windows/profile_tests.cpp:retiredModesNeverStartAHost` | commit `4795020, 0940989`
- [2026-12-17] Quick 定位过渡按稳定双键和 ListView contentX 收口 → `qml/Main.qml:requestProgrammaticLocation`、`qml/Main.qml:selectRangeItem`、`docs/verification/quick-locate-motion-2026-12-17.md`
- [2026-12-14] Stack 焦点/清理历史边界（清空历史撤销排除；Stack 仅最近消费撤销） → `docs/verification/paste-stack-focus-2026-12-14.md`、`app/PasteStackSession.cpp:undoLastConsume`
- [2026-12-13] P04aw/P04av/P04au/P04at 编辑气泡、预览表面、搜索筛选与关闭 Acrylic → `qml/PanelItemEditor.qml`、`qml/Main.qml` | commit `f231e13, aeb33ca, 6be69de, 29c77b6`
- [2026-12-13] DE01–DE05 共享层、搜索状态、契约拆分与 SearchPeriod 收敛 → `docs/verification/de-entropy.md`、`app/ClipboardBoardSession.h:service`、`quick/QuickBoardSearchFilter.h:SearchPeriod`
- [2026-12-13] 八项剪贴板增强及 Paste 功能对照 → `docs/verification/clipboard-enhancements-2026-12-13.md`、`docs/verification/paste-mac-parity-2026-12-13.md`
- 更早实现/验收入口 → `0940989:.agent/MEMORY.md`、各 `docs/verification/` 报告与 Git 历史。

## 本次整理

- [x] 2026-12-29 Dream：核对近 15 次提交与全部 L1 commit 哈希（均通过 `merge-base --is-ancestor`，零断链）；将 5 条已完结 `[x]` 切片沉入 L1 并回填 `69a7bea`、`ce41c4c`、`1480380`、`76fedab`、`70c987b`、`27ceac9`；更新 L0 桌面交付为 2026-12-29 Release（C1 图标，80.5% HIG 比例）并登记 12 个未提交图标改动文件；清理会话目录 13 个图标设计过程文件；未修改业务代码。

## 降熵待办与 [待人工确认]

- **[待人工确认] 历史清理项**（不擅自删除，需产品拍板）：
  - `DE-04`：`tools/windows/p02.ps1`、`p02f5-history.ps1`、`preview-panel-material.ps1`（零调用的一次性历史阶段脚本）。
  - `DE-09`：`quick/QuickCardIcons.cpp:58-73` 硬编码检索 `Codex.exe` / `DeepSeek Harness.exe` 的开发机进程逻辑。
  - `DE-10`：`docs/verification/` 下 215 份历史阶段日志与截图（1.96 MB）。
- **后续可选结构降熵（Tier B，按切片推进）**：
  - `DE-05`：将 `qml/Main.qml` 内联的 5 个弹层（~1,310 行）按每次 1 个弹层抽成独立 QML 组件。

## 当前待用户验收

- 独立设置/预览/编辑/Stack 面板的圆角、字体、图标清晰度、窄窗搜索和显隐/滚动动效。
- Stack 跨进程焦点与消费、图片拖放目标格式、OCR 质量/语言包、快速粘贴实体键盘/IME。
