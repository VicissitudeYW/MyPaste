# Paste UI 优先与苹方排版 Implementation Plan

2026-12-06 更新。P02a–d 已有实现，本文中“尚未开始”等表述属于原计划时点。当前继续按样式优先推进，详细状态与中文功能名见[当前切片清单](2026-12-06-paste-remaining-slices.md)。P18 已取消。

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 先将 Quick 剪贴板主面板的外观尽量对齐 Paste，并采用本机苹方族，再继续新增功能。

**Architecture:** 延续已批准的 C++ 共享内核＋独立 Qt Quick 顶层路线，在现有 Quick 宿主内分片替换临时视觉。Widgets 保留为功能对照；排版、几何与 QML 组件只消费已有安全角色和命令。

**Tech Stack:** C++17、Qt 6.11.2 Widgets/Quick/QuickControls2、MinGW 13.1、CMake 3.31.6；不升级工具链。

**Spec:** `docs/superpowers/specs/2026-11-28-paste-windows-design.md`；本文件记录 2026-11-30 用户新优先级与字体要求，覆盖旧文档“必须先完成 P02 桌面全矩阵才规划视觉”的执行顺序，不改变其验收真实性要求。

**当前状态：** P02a、[P02b工具栏](2026-11-30-paste-toolbar-navigation.md)均已于2026-11-30完成实现、一次独立审查及修复、双配置隔离验证；P02b最终Quick36/0、Widgets14/0，旧31/1测试时钟根因已闭环。原生矩阵仍待验，P02c/d未开始。用户已确定UI优先、Paste参考及苹方族，已有C++＋Quick路线继续沿用，无须再选技术栈或视觉风格。

## Global Constraints

- 用户要求“UI 样式几乎和 Paste 一模一样”“字体请用苹方族的”“然后再做功能”；当前仅覆盖剪贴板主面板，新增分组/搜索条件/Stack 等功能排在本组视觉片之后。
- P02a/b已完成实现与隔离验证；P02c/d仍仅列交付与验收，进入时再给各自10–15行方案，不同时改多个业务切面。本轮没有修改类型卡片。
- 用户已确认 Widgets 在底部；此前普通窗口来自 Quick，不能宣称 Widgets 底部定位回归。Quick 具体坐标偏差尚无同次原生窗口几何证据。
- 不改历史格式、原始 MIME、共享采集/发布/取消/前台恢复机制；QML 不接触真实历史路径或完整载荷。
- 不覆盖根目录便携运行包、不停止/重启已有实例、不自动启动系统剪贴板或真实桌面联合验收；构建使用新目录。
- 本机已安装苹方相关字体，优先使用系统字库；不把本机字体文件复制到仓库或发行包，缺失时明确记录回退，不能把回退截图算作苹方验收。
- 用户 2026-11-30 新要求覆盖旧暂留约定：每次更新后清理临时过程材料和全 DONE 的 CSV，最终结果先汇总至正式文档；保留可用构建、正式报告与仍需使用的手工 profile。删除被自动策略拦截须如实交接，不绕过限制或声称已清理；仅暂存当前切片文件，不推送或发版。

## Review Focus

- 字体别名、字重与字形：Windows 可枚举苹方不等于 Qt 已实际匹配；中文、英文、数字及常用标点要核对，emoji 可按系统正常补字。
- 多显示器：负坐标、不同缩放和任务栏预留区均用 Qt 逻辑坐标计算，不能混入原生物理像素后直接传给 QScreen。
- 小工作区：面板宽高受可用区域约束，内容仍能滚动，边距不能把面板推出屏幕。
- 窗口切换：去边框/透明不应影响外部粘贴目标快照、Esc 取消、失败保留与发布后隐藏；沿用 P02 契约。
- 视觉证据：离屏软件渲染可验布局和字形，但不能证明原生玻璃、DPI、前台恢复或真实 IME；报告分别标注。

## 视觉锚点与已核对现状

### 主参考

- 官方页面：[Paste on Mac](https://pasteapp.io/help/paste-on-mac)，2026-11-30 核对；当前页面说明底部横向时间线及 Compact Mode。
- 主参考为该页 Compact Mode 配图，已实际查看：`https://pasteapp.io/_next/static/media/img-2.1b_iz_g7vxoxv.png`。
- 本地仅作工作参考：`build/paste-ui-planning/paste-compact.png`，SHA256 `972DADE5316D01D9EFA1EBDDE95B247B8F48D1974A7640D7F7798ABA1152F24C`；来源/下载结果存于同目录 `reference-evidence.json`。
- 可见结构：底部大圆角透明容器、卡片上方的轻量工具栏、搜索图标、胶囊式当前分组与彩色圆点、横向卡片及蓝色选择描边。卡片顶部叠放类型/时间/来源图标，内容决定底色和版式；不能机械地给每种卡片都加同一条厚色块卡头。
- 官方图是视觉结构参考，不是精确 DIP 测量，也不代表可以把配图中的壁纸、样本应用图标或正文直接打包进产品；实现使用合成内容与现有来源图标。

### 实施前基线（历史）

- `qml/Main.qml` 是 P02 的临时 Basic Controls 面板；`quick/QuickPanelHost.cpp::showPanel()` 在显示前定位，宽度有 1280 上限，QML 未声明无边框标志。
- P02 已有独立 Quick 顶层、搜索/板块/粘贴命令、安全显示角色与图片 provider；本轮不再次抽共享内核。
- `MPaste.cpp::configureApplicationFont()` 当前 Windows 优先微软雅黑；不能只修改 QML 字符串就声称实际使用了苹方，也不为 Quick 美化全局改写 Widgets 的应用字体。
- 本机 2026-11-30 用 `System.Drawing.Text.InstalledFontCollection` 读到 16 个苹方相关族，包含 `苹方-简`、`苹方-繁`、`苹方-港`、`苹方 常规`、`苹方 中等` 等；尚未核对 Quick 原生渲染最终匹配族。
- `tests/quick/ApplicationContracts.cpp::prepareApplicationContractFonts()` 仅为 Windows 离屏测试注册 `msyh.ttc`；该路径不等于本机原生苹方路径，保留两种证据的区别。

## 切片与最小交付

| 顺序 | 切片 | 用户可看到的交付 | 验收重点 |
| --- | --- | --- | --- |
| 1 | P02a 底部面板与苹方排版基座 | 去掉普通窗口边框，底部面板比例与边距稳定，统一苹方字体和基础视觉参数 | 字体真实匹配、底部几何、小屏与负坐标、现有操作契约 |
| 2 | P02b 工具栏与导航视觉 | Paste 式轻量搜索、胶囊分组、图标和层级，历史/收藏绑定现有命令 | 宽度压缩、焦点/IME、点击命令、无虚构可用功能 |
| 3 | P02c 类型卡片与内容层级 | 文本/富文本、图片、链接、文件、颜色等已有类型采用内容对应版式 | 长文本、缺图/透明图、来源与时间、选择描边、懒加载与真实载荷 |
| 4 | P02d 状态、材质、动效与整屏验收 | 补齐深浅色与空/加载/错误状态，统一悬停/滚动/显隐过渡，完成整屏对照 | 100/125/150/200% DPI、任务栏/多屏、对比度、Windows 原生效果及残余差异 |

P02a–d 承接 P03/P04 的主面板视觉内容；每片记录覆盖关系，不能另将原 P03/P04 整项自动勾选。P02 真实 IME/前台/原格式等未验项目继续保留，不以 UI 截图替代。

## P02a 首片方案（12 行）

1. 以本文件的官方紧凑面板图固定参考，记录现有 Quick 合成截图；实际字体、屏幕工作区与窗口几何分别留证，不把旧截图当当前原生现场。
2. 新增 `quick/QuickPanelPresentation.{h,cpp}`，只负责字体族选择和面板矩形纯函数，供宿主使用并可注入测试数据。
3. 以 Qt `availableGeometry()` 计算底部矩形：起始水平/底部边距 16 DIP、高度 360 DIP；取消 1280 宽度上限，小屏约束在工作区内，参数为本地初值而非 Paste 测量值。
4. 在 `QuickPanelHost` 接入矩形并处理显示后实际几何校正与屏幕变化；保持现有唤起屏选择与外部目标快照规则，不在本片扩展工作屏跟随功能。
5. 将 `Main.qml` 改为无普通标题栏的透明顶层，绘制大圆角半透明面板与轻描边/阴影；材质先提供稳定底层，不用桌面截图伪造实时模糊。
6. 字体从 Qt 可用族中优先匹配 `PingFang SC` / `苹方-简` 等实际别名，给 Quick 暴露 `uiFontFamily`；字号/字重/行距经统一参数作用于所有主面板文字。
7. 用原生 `QFontInfo` 与字形检查验证最终族、常规/中等/半粗字重及中英标点；离屏测试用现有可读字体回退并如实标注，不改 Widgets 全局字体。
8. 新增 `qml/PanelTokens.qml`，集中半径、间距、排版、浅深色基础参数；本片重排面板留白，工具栏与类型卡片的完整组件替换分别留 P02b/P02c。
9. 在 `ApplicationContracts.cpp` 先补负坐标/小屏矩形、字体别名优先/缺失回退和 Quick 无边框/字体绑定契约，保留 P02 原始 MIME、预编辑、失败保留与取消回归。
10. 更新 `qml.qrc`、相关 README/文件头，在独立 `build/p02a-ui-build` 构建 Quick，并构建 `build/p02a-widgets-build` 复核回退路径；运行两配置默认隔离验证。
11. 保存固定合成内容的深浅色截图与字体/几何报告；可控制的离屏尺寸先检查，原生 DPI/任务栏/多屏与用户操作按待验矩阵记录，不自动启动系统剪贴板。
12. 运行差异检查，定点提交本片；只有实际构建/隔离回归通过才报告代码完成，真实桌面/视觉仍未验时明确保留，后续片依次给出方案。

## P02a 文件与接口

| 文件 | 职责 |
| --- | --- |
| Create `quick/QuickPanelPresentation.h/.cpp` | `QRect bottomPanelGeometry(const QRect &available, int preferredHeight = 360)`；`QString chooseQuickUiFontFamily(const QStringList &available, const QString &fallback)`，置于 `QuickPanelPresentation` 命名空间 |
| Modify `quick/QuickPanelHost.h/.cpp` | 消费上述函数；增加只读 `uiFontFamily` 属性，保持发布与目标保存逻辑 |
| Create `qml/PanelTokens.qml` | 普通可实例化 QtObject；`dark`/`uiFontFamily` 输入与基础视觉参数，不引入额外依赖或 singleton 注册 |
| Modify `qml/Main.qml`, `qml.qrc` | 无边框透明根窗口、面板外壳、统一字体绑定；资源包含 tokens |
| Modify `tests/quick/ApplicationContracts.cpp` | 新增可验证的几何/字体选择及宿主契约，保留已有应用回归 |
| Modify `quick/README.md`, `qml/README.md`, `tests/quick/README.md` | 与实际文件头、资源、测试证据同步 |
| Create `docs/verification/p02a-panel-typography.md` | 构建/字体/截图/原生待验边界，供下片接续 |

### Task 1: 仅实施 P02a

- [x] 先补有价值的失败契约：`bottomPanelGeometry(QRect(-1920,0,1920,1040),360)` 应为 `QRect(-1904,664,1888,360)`；`QRect(0,0,300,200)` 对应矩形完全包含于该工作区，宽高均大于零；空工作区返回空矩形。
- [x] 字体选择注入 `{ "Segoe UI", "苹方-简" }` 时必须返回 `苹方-简`；缺少苹方时返回真实可用 fallback，不返回未安装的请求名。宿主契约断言无普通标题栏且 `uiFontFamily` 绑定到根 Controls 字体。
- [x] 运行当前测试确认新增行为不满足，再按上述文件/接口最小实现。各高 DPI 的几何输入均为 Qt DIP，测试不将物理坐标再缩放一次。
- [x] 执行以下构建与默认回归，检查本片与 P02 原有断言；不通过则保留现场、定点自愈，同一问题最多三轮。
- [x] 记录原生苹方族、代表字形与实际截图；没有桌面证据时分别写“离屏通过 / 原生待验”，不标整个视觉片验收完成。
- [x] 同步任务/文档、`git diff --check` 与 `git diff --cached --check` 后只提交本片文件；当时依旧约定暂留过程材料，后续改按上方 2026-11-30 新清理约定执行。

### 实施验证命令

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02a-ui-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02a-ui-build'
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02a-widgets-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02a-widgets-build'
git diff --check
git diff --cached --check
```

默认 verify 包含现有 CTest 与隔离 fixture；不添加 `-SystemClipboard`。新构建完成后仅准备明确标识为 **Quick 美化版** 的手工入口，先 `-PrepareOnly`；需要用户启动时说明 `-Ui quick` 与 `-Ui widgets` 的区别，不再把旧界面启动成功当作新界面生效。

## 官方 API 核对与限制

- Context7 解析为 `/websites/doc_qt_io_qt-6`，已查询 `QFontDatabase::families`、`addApplicationFont`、`applicationFontFamilies` 与 `QFontInfo::family`；没有 6.11.2 专版索引，返回当前文档，实施仍以固定工具链头文件/编译为准。
- 已执行公开搜索核对 Qt 官方入口：[QFontDatabase](https://doc.qt.io/qt-6/qfontdatabase.html)、[QFontInfo](https://doc.qt.io/qt-6/qfontinfo.html)、[QScreen](https://doc.qt.io/qt-6/qscreen.html)。本轮直接请求这三页均返回 403，API 正文依据 Context7 返回，不能称三页在线原文已成功复核；请求族名与实际匹配族必须区分，工作区继续沿用现有 `availableGeometry()` 路径。
- Paste 官方页及主参考图请求成功；公开搜索结果和 Qt 直连限制记录在 `build/paste-ui-planning/official-doc-evidence.json`，实施时以固定 Qt 6.11.2 本地头文件和编译结果补核 API。
- Windows 的原生材质、字体光栅化与 macOS 可能有差异；每片用真实截图比对并列出差异，不用未经测量的“相似度百分比”或“像素完全一致”代替验收。

## 实施前规划自检（历史）

- 用户的 UI 优先、苹方、分片要求分别落在顺序、字体证据和四片交付中；P02a 有可实施文件/接口、12 行方案及实际存在的验证入口。
- 没有重新选择已批准技术路线；没有新增业务功能、安装依赖、修改业务/测试源码、启动应用或替换系统剪贴板。
- 本轮仅检查规划文档与引用路径、差异范围；尚未运行上方实施后构建/回归，不宣称 UI 已美化。


## P02a 实施结果

最终Quick28/0、Widgets14/0，两配置各4CTest/119+107 fixture/20根运行文件哈希通过；短卡片纵向查看审查P2有真实滚轮RED→GREEN与禁用滚动反向验证。Windows字体QImage探针实际PingFang SC，原生面板/DPI/IME/前台矩阵未验；本轮仅PrepareOnly，完整run、图像与启动入口见[验证报告](../../verification/p02a-panel-typography.md)。
