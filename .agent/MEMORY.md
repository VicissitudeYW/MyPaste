# Active Tasks

- [x] COLOR-UNIFY-1｜统一 QuickPasteStack 与普通卡片的颜色文本识别（复用 ColorCardBody::colorFromText 支持 hex 与 rgb/rgba），Red→Green 契约测试与 CTest 5/5 全绿。
- [x] QUICK-IMAGE-PASTE-FILE-1｜Quick 图片右键新增「作为文件粘贴」与「作为文件复制」，复用 QuickNativeDrag 临时 PNG 导出与 24h 自动清理及代次保护发布链路；契约测试、独立审查（**Approve**）与 CTest 5/5 全绿。
- [x] QUICK-MOTION-POLISH-1｜优化 Quick 横向列表滚轮平滑阻尼映射（支持垂直/水平滚轮、遵守 motionEnabled 与减少动态效果）与拖动/定位打断；契约测试、独立审查（**Approve**）与 CTest 5/5 全绿。
- [x] QUICK-INTERACTION-FOCUS-1｜已完成折叠搜索框 `Left/Right` 直达卡片选择（`PanelToolbar.qml:handleHorizontalKey` → `Main.qml:onHorizontalNavigateRequested`，展开态显式 `event.accepted = false`），并补齐 `QuickPanelHost.cpp:showPanel` Windows 冷启动前台激活（非 `offscreen` 调 `PlatformRelated::activateWindow(winId())`，`singleShot(0)` 仅在 `ApplicationInactive` 重试避免抢子窗焦点）；全量 CTest 5/5（298/0/7）、`git diff --check`、两轮独立复审（**Approve**）与 2026-12-23 真机桌面验收均通过。
- [x] QUICK-INTERACTION-CARD-1｜按用户确认的备选方案，在 `ClipboardCard.qml`（`viewport` 内外与 `Ctrl/Shift` 同构去重）补齐无修饰符左键单击 `chosen()`（`tapCount === 1`，设为当前卡片并显示选择态）与双击 `activated()`（粘贴），保留卡头拖出与自定义看板内拖拽排序边界。Red→Green、全量 CTest 5/5（298/0/7）、`git diff --check`、独立上下文复审（**Approve**）与 2026-12-23 真机桌面验收均通过。源码：`qml/ClipboardCard.qml:565-571,967-981`、`qml/Main.qml:2427,2432`。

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
- **当前桌面交付**：2026-12-23 Quick Release 已安装并通过 2026-12-23 真机桌面验收（EXE SHA-256 `3740500D09428113B3668A795C083D23DD6A33E6A7332E32909B883C99E604FF`，回滚 `1297401CA6AB1859BCC15DA63FE2F878049A2777AD50F2B7E827EAC0AE4FA754`，快捷方式 `--ui=quick --show`）。本次含颜色统一（`COLOR-UNIFY-1`）、图片独立文件粘贴/复制（`QUICK-IMAGE-PASTE-FILE-1`）与滚轮平滑横滑（`QUICK-MOTION-POLISH-1`）。
- **构建与空间**：`build/` 已清理历史构建与 `desktop-release-20261222`（累计释放 ~28.5 GB），仅保留活跃增量测试目录 `build/visual-contract-release-20261219`（916.9 MB，CTest 5/5、298/0/7）。
- **前端待收口与开放项**：`P04aa` 预览/编辑/菜单/设置整屏余差，`P14n` 显隐/选择/滚动动效；P02 EmEditor 焦点/短锁与 P15p Actions 暂停不盲目重试；P05–P13 真实接收、复杂 OCR、系统拖放与 GNOME 验收继续开放。

## 已实现但仍需真实验收

- 定时暂停采集（5/15/30/60 分钟/手动恢复及倒计时）、恢复后跳过旧剪贴板；看板与日期范围组合筛选；可配置默认纯文本（初值 `false`）；搜索元数据优先/正文异步，`Ctrl+F` 聚焦，`Esc` 先清词再收起，`Ctrl+G` 回所属看板。
- OCR 仅图片像素文字识别（自动 OCR 默认关闭，sidecar 缓存入索引）；快速粘贴数字提示、链接元数据预览/复制、图片 PNG 拖出、Stack 连续收集与最近消费撤销已实现，物理键盘/IME、目标接收与跨进程 Stack 焦点仍待验收。
- Stack 与普通卡片现已统一复用 `ColorCardBody::colorFromText` 识别 hex 与 `rgb()/rgba()` 颜色文本。

## 验证与环境

- Windows 推荐聚合入口：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/agent-verify`（或复用 `build/visual-contract-release-20261219` 增量构建），再运行 `ctest --test-dir <dir> --output-on-failure --parallel`、`git diff --check`。私有工具链位于 `%LOCALAPPDATA%/MyPasteDev/toolchains`（Qt 6.11.2 / MinGW 13.1 / CMake 3.31.6）。
- 调试必须使用隔离 `--test-profile`、合成数据和独立 TEMP；不得访问真实剪贴板/历史/配置，或启动、退出、覆盖日常 MyPaste。
- 跨会话交接固定使用 `PROTOCOL §4.1` 四字段；离屏/私有桌面证据不得冒充 DWM、物理 DPI、物理输入或目标应用接收。
- 保留 `.agent/patterns.md` 与 `.agent/MEMORY.md` 两层记忆；保持 `.mpaste` v4–v7 兼容、原始 MIME、懒加载与敏感过滤；UI 留主线程，磁盘 I/O 走服务层；无证据不重写 `QuickPanelHost` tray/menu 所有权。

## 历史决策与踩坑索引（L1）

> L1 只保留关键词与可回指入口；完整契约、日志和旧版记忆仍在 Git/L2。

- [2026-12-23] `QUICK-MOTION-POLISH-1`：Quick 横向列表鼠标滚轮平滑阻尼映射（支持垂直/水平滚轮、触控板与减少动态效果） → `qml/Main.qml:scrollCardsByWheel`、`tests/quick/ApplicationContractsPanel.cpp:quickWheelScrollsHorizontallyWithReducedMotionSupport`。
- [2026-12-23] `QUICK-IMAGE-PASTE-FILE-1`：Quick 图片右键新增「作为文件粘贴/复制」，复用 `QuickNativeDrag` 临时 PNG 导出与代次保护发布链路 → `quick/QuickNativeDrag.cpp:pasteImageAsFile,copyImageAsFile`、`qml/Main.qml:pasteImageAsFileMenuItem,copyImageAsFileMenuItem`。
- [2026-12-23] `COLOR-UNIFY-1`：QuickPasteStack 颜色文本识别统一复用 `ColorCardBody::colorFromText`（支持 hex 与 `rgb()/rgba()`） → `widget/QuickPasteStack.cpp:swatchColorForText`、`tests/quick/ApplicationContractsCards.cpp:quickPasteStackRecognizesHexAndRgbColorText`。
- [2026-12-23] 降熵 `DE-06`：`WindowBlurHelper.*` 迁至 `utils/`，从 `QuickPanelHost.cpp` 抽出 `QuickPanelAcrylicBackdrop.*`（-250 行），移除 `MPasteWidget.cpp` 死 `enableBlurBehind` → `utils/WindowBlurHelper.*`、`quick/QuickPanelAcrylicBackdrop.*`。
- [2026-12-23] 降熵第 1–2 轮：移除死编译 C++（`OleClipboardDataObject`、`MTextBrowser`，536 行）、9 个未引用 QRC 资源、孤立 `images/`（2.95 MB）、`MPasteWidget.moc` AutoMoc 警告，收敛 QML 43 处 `ContentType` 魔法数字与 `contentTypeName()` 至 `qml/PanelTokens.qml`，精简 `utils/README.md`（157→35 行） → commit `eaa860f` + 本轮提交。
- [2026-12-22] 卡片普通左键单击选中与双击粘贴 → `qml/ClipboardCard.qml:chosen,activated`。
- [2026-12-22] Quick 冷启动 Windows 前台激活补齐与子窗焦点保护 → `quick/QuickPanelHost.cpp:showPanel`。
- [2026-12-19] 折叠搜索框 Left/Right 直达卡片选择与展开态光标透传 → `qml/PanelToolbar.qml:handleHorizontalKey`、`qml/Main.qml:onHorizontalNavigateRequested`。
- [2026-12-19] Quick 托盘手动 popup 前台激活、Trigger 先关菜单与关菜单代次防重叠 → `quick/QuickPanelHost.cpp:initialize`、`docs/verification/quick-tray-menu-2026-12-18.md`。
- [2026-12-19] 设置卡片风格预览按实测宽度动态切 2/3 列与布局缓存自底向上失效 → `widget/MPasteSettingsWidget.cpp:updateCardStyleColumns,fitToScreen`。
- [2026-12-19] 高对比契约末卡宽度裁切（1100→1200）与全量 CTest 5/5 收口 → `tests/quick/ApplicationContractsCards.cpp:quickHighContrastPaletteMapsAndRestores`。
- [2026-12-17] DE06 退役模式在 profile/宿主初始化前拒绝 → `utils/RuntimeProfile.cpp:RuntimeProfile::configure`、`tests/windows/profile_tests.cpp:retiredModesNeverStartAHost`；commit `4795020` / `0940989`。
- [2026-12-17] P15ag Release/Quick 安装、回滚和快捷方式逐项一致 → `docs/verification/p15ag-quick-desktop-2026-12-17.md`；真实桌面 `not_run`。
- [2026-12-17] Quick 定位过渡按稳定双键和 ListView contentX 收口 → `qml/Main.qml:requestProgrammaticLocation`、`qml/Main.qml:selectRangeItem`；`docs/verification/quick-locate-motion-2026-12-17.md`。
- [2026-12-16] P15AF 三项全量契约失败保留、私有桌面精确 HWND 显隐通过 → `docs/verification/p15af-quick-desktop-2026-12-16.md`。
- [2026-12-15] FOLDER-20/21/22 仅清理有逐项证据的空目录/重复包 → `docs/verification/project-folder-cleanup-2026-12-16.md`、`docs/verification/project-folder-cleanup-2026-12-17.md`。
- [2026-12-13] P04aw/P04av/P04au/P04at 编辑气泡、预览表面、搜索筛选与关闭 Acrylic → `qml/PanelItemEditor.qml`、`qml/Main.qml`；commit `f231e13`、`aeb33ca`、`6be69de`、`29c77b6`。
- [2026-12-13] DE01–DE05 共享层、搜索状态、契约拆分与 SearchPeriod 收敛 → `docs/verification/de-entropy.md`、`app/ClipboardBoardSession.h:service`、`quick/QuickBoardSearchFilter.h:SearchPeriod`。
- [2026-12-14] Stack 焦点/清理历史边界（清空历史撤销排除；Stack 仅最近消费撤销）→ `docs/verification/paste-stack-focus-2026-12-14.md`、`app/PasteStackSession.cpp:undoLastConsume`。
- [2026-12-13] 八项剪贴板增强及 Paste 功能对照 → `docs/verification/clipboard-enhancements-2026-12-13.md`、`docs/verification/paste-mac-parity-2026-12-13.md`。
- [2026-12-11] 圆角、图标、字体和编辑气泡视觉收敛 → `docs/verification/p03y-p03z-p04ai-visual-feedback.md`、`docs/verification/p04ac-rich-text-editor-bubble.md`。
- 更早实现/验收入口 → `0940989:.agent/MEMORY.md`、各 `docs/verification/` 报告与 Git 历史。

## 本次整理

- [x] 2026-12-22 Dream：核对最近 15 个提交与全部 L1 commit 哈希（均通过 `merge-base --is-ancestor`，零断链）；将已收口的 `AGENT-WORKFLOW-UPGRADE-1`、`QUICK-VISUAL-FIXTURE-1`、`SETTINGS-WIDTH-1`、`QUICK-INTERACTION-TRAY-1` 沉入 L1，清理 10 条已解决的过期 Dead Ends，将 `MEMORY.md` 从 103 行瘦身至 69 行；记录 `build/` 清理 729 项（释放 ~27.3 GB）；未修改业务代码或测试断言。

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
