# MyPaste：Paste 桌面体验复刻设计与切片基线

> 2026-12-06 范围修订。按用户指令取消 P18 跨设备同步与共享，后续优先完成样式，再收敛功能。当前中文功能对应及顺序以[剩余切片清单](../plans/2026-12-06-paste-remaining-slices.md)为准。本文中的早期调研与执行条件保留其记录日期。

日期：2026-11-28。源码核对基线：`92c7603`，当前程序版本 `0.8.9`。本文件属于 P00 调研交付，设计待用户批准；没有实施产品代码、安装工具链或验收运行效果。

## 1. 用户目标与本轮决策

- 用户要求在现有项目基础上尽量 1 比 1 复刻 Paste，允许调整架构和技术栈，允许顺序或并行拆片。
- 用户明确选择 **Windows 桌面版优先**；Linux 后续跟进，不将 iOS/macOS 客户端作为 Windows 核心桌面版的交付前提。
- 用户把技术路线选择委托给 Agent。Agent 选择 **保留现有 C++ 数据与平台内核，逐屏引入 Qt Quick/QML**；这是受委托作出的技术判断，没有把该路线描述为用户提出的指定技术。
- 参考范围冻结为 2026-11-28 官方站点所描述的 Paste 6 时代桌面体验，包括 2026 年的搜索、Stack、MCP 和智能推荐变化；公开页面没有提供当前完整构建号，不虚构具体补丁版本。
- 核心桌面、可选 MCP 与可选本地智能分别验收。P18 同步共享已于 2026-12-06 移出范围，当前交付按保留功能与平台差异记录。

## 2. “1 比 1”的验收含义

目标同时覆盖外观、操作路径、内容保真和日常稳定性。底部栏、彩色卡片和玻璃背景只是其中一部分。

| 维度 | 要对齐的内容 | 验收方法 |
| --- | --- | --- |
| 视觉 | 面板位置、工具栏、分组标签、卡片结构、字体层级、间距、选择/悬停/禁用、浅深色与 Compact Mode | 同一合成内容、窗口尺寸和缩放下保存参考图与 MyPaste 截图，记录逐项差异；逐屏确认 |
| 操作 | 唤起/隐藏、键盘焦点、搜索到粘贴、Pinboards、多选、预览编辑、Stack | 固定步骤、输入、选择与目标应用输出，保留可复现记录 |
| 内容 | 文字、富文本、图片、文件、链接、颜色、Office 原始格式 | 校验目标应用实际接收的文本/HTML/图像/文件/MIME，并重启后回读 |
| 稳定性 | 空历史、长内容、失效文件、离线、任务取消、快速连续复制、多显示器/DPI | 合成数据与独立目录回归；不得以构建成功替代真实桌面验收 |
| 性能 | 首次/再次唤起、输入到结果、滚动、预览加载、后台 CPU/内存 | 固定机器和数据集记录 p50/p95、帧耗时与资源；先测基线，再冻结预算 |

公开官网图是视觉证据，不等于实际 macOS 应用的全状态验收。尚未取得原应用交互录像、完整设置截图或实机测量；菜单层级、模糊参数、动画曲线、字体指标等未公开细节保持“待测”，不编造像素值。若后续能在 Mac 实机对照，可补充更高等级证据。

Windows 快捷键需要映射到 Windows 的 Ctrl/Alt/Win 习惯，避免与系统/目标应用冲突；具体映射在 P05 固定，而不是机械替换所有 Command。Apple 的 Quick Look、Liquid Glass、Apple Intelligence 和 iCloud 不能被视为已经存在的 Windows API；相应体验需独立实现并记录差异。

MyPaste 继续保留上游 GPL-3.0 及署名、自己的应用身份和资源。官方截图只用作研究对照，不作为产品打包资源。保持现有 `.mpaste` 兼容、原始 MIME、敏感过滤和后台 I/O 分层。

## 3. 官方证据登记

均于 2026-11-28 通过浏览器直接读取。表内是官方描述与图片观察，不是已经复现的本机结果。

| ID | 官方来源 | 对本项目的约束 |
| --- | --- | --- |
| S01 | [Paste 官网](https://pasteapp.io/) | 底部透明面板、横向类型卡片、工具栏分组；官网还列出智能推荐与 AI 工具连接 |
| S02 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac) | 底部栏跟随工作显示器、拖上边缘改高度、缩小时 Compact Mode；Return/双击/拖出粘贴；Space 预览 |
| S03 | [Keyboard shortcuts](https://pasteapp.io/help/keyboard-shortcuts) | 导航、范围选择、1–9 快速粘贴、纯文本、编辑、新建、撤销和分组快捷键 |
| S04 | [Search and filters](https://pasteapp.io/help/search-and-filters) | 全局搜索包含 Pinboards；类型/来源/日期/设备条件；图片文字；Return 从输入框进入结果，再 Return 粘贴；Show in 跳回原位置 |
| S05 | [Organize with Pinboards](https://pasteapp.io/help/organize-with-pinboards) | 命名/配色/重排、批量 Pin、组内拖排；单个条目至多属于一个 Pinboard，但同时保留历史；固定条目不随保留期过期 |
| S06 | [Using Paste Stack](https://pasteapp.io/help/using-paste-stack) | 从当前复制或多选创建临时队列；逐项消费、全部粘贴、重排/逆序、撤销、拖出消费、关闭清空 |
| S07 | [Edit and label items](https://pasteapp.io/help/edit-items-before-pasting) | 正文编辑保持格式、原位保存；重命名独立于正文；图片旋转与文字提取 |
| S08 | [What Paste captures](https://pasteapp.io/help/what-paste-captures) | 原格式输出；忽略 confidential/transient 与排除应用；颜色只认独立的六位 hex，且有 # 或 A–F，#FFF/rgb()/纯数字不是颜色 |
| S09 | [History retention](https://pasteapp.io/help/control-history-retention) | 默认一个月，可选日/周/月/年/永久；固定条目不被清理；缩短期限与清历史须明确确认 |
| S10 | [Paste MCP](https://pasteapp.io/help/paste-mcp) | 本地 server、主动启用、逐工具批准和撤销；已授权工具可能把读取内容传给自己的模型提供方 |
| S11 | [Intelligent Clipboard](https://pasteapp.io/help/intelligent-clipboard) | macOS 26+ Apple Intelligence，本地建议；需屏幕权限，开启面板时处理当前应用，关闭不保留屏幕上下文；排除应用与密码框不参与 |
| S12 | [Updates](https://pasteapp.io/updates) | 2025-09-15 Liquid Glass；2025-12-09 Power Search；2026-03-24 Pinboard Filters；04-29 Jump to History；06-02 MCP；09-28 智能推荐；11-17 Stack 升级 |
| S13 | [Qt QQuickWidget](https://doc.qt.io/qt-6/qquickwidget.html) | 混合界面可行，但 QQuickWidget 有额外离屏渲染 pass，并禁用 threaded render loop；不预设它为新主面板宿主 |

S01 主面板图片可观察到：圆角半透明底部容器；一行工具栏中有搜索、Clipboard、彩色圆点分组、加号和更多菜单；卡片的类型/时间/来源图标集中在彩色头部，正文与底部标签分层。这里没有从缩放后的宣传图推算产品 DIP 尺寸，也没有把网页 CSS 当作桌面实现。

调研限制：Context7 对 Qt、Paste 的解析及 Qt 的一次精简重试均返回 `TypeError: fetch failed`，未能获取有效库 ID；因此未伪造 query-docs 结果。已通过网络搜索查找 Qt 官方结果，并直接核对 S13。该页当时展示 Qt 6.12.1；本项目现有 release workflow 写的是 Qt 6.11.2 + MinGW 13.1，不能直接按最新网页标题升级工具链。实施时需重新核对所选版本文档与官方归档。

未下载、反编译或运行 Paste macOS 二进制。没有证据证明其当前 UI 框架、数据库、云端私有协议或内部渲染算法；本设计复现公开可观察体验，不宣称掌握私有源码。

## 4. 当前源码能力与差距

以下行号均以 `92c7603` 为核对点，后续以符号和源码为准；“未见”指本次定向审计没有找到相应入口，不代表运行过负向测试。

| 范围 | 已有能力与入口 | 缺口/后续动作 |
| --- | --- | --- |
| 面板 | `MPaste.cpp:256/287/308/320/330`、`widget/ScrollItemsWidgetMV.cpp:144`：底部全宽、鼠标所在屏幕、横向列表与失焦关闭 | 和参考逐项对齐；原应用描述为工作显示器，两者不必然相同；当前淡入 200ms/淡出 50ms（`MPasteWidget.cpp:558`）不是已测的 Paste 动效 |
| 卡片 | `data/ContentType.h:9`、`widget/ClipboardCardDelegate.cpp:1053`、`data/CardPreviewMetrics.h:13`：多类型、5 种风格、256×216 基准 | 原创风格不是参考；重建统一设计 token 和类型模板，核对 DPI |
| 搜索 | `utils/ClipboardBoardService.cpp:51/83/93`、`ClipboardBoardServiceAsync.cpp:467`：轻索引加异步正文回补，含别名/网址/路径/OCR | 当前筛选接口仅 type+keyword+matchedNames（`ClipboardBoardService.h:153`）；补来源/日期/分组等组合条件。前 512 字是轻索引策略，不是全文硬上限 |
| 分组 | `widget/MPasteWidgetUI.cpp:184/190/205`：固定 Clipboard、Favorites；批量收藏、置顶 | 自定义分组、颜色、排序、归属、拖排和保留语义 |
| 键盘 | `widget/MPasteWidgetKeys.cpp:109/217`：左右、Home/End、Tab、Esc、Space、Alt 数字；搜索焦点有独立处理 | 明确搜索/列表焦点状态机；对齐多选与搜索后操作，不混用 Tab 切组和 Tab 切焦点 |
| 粘贴 | `widget/ClipboardPasteController.cpp:99/218`、`utils/PlatformRelated.cpp:420/510`：原格式/纯文本、前台窗口恢复、SendInput | `MPasteWidgetKeys.cpp:165` 多选 Enter 直接返回；补合并及逐项粘贴；校验实际目标程序输出 |
| 拖放 | 当前列表 `QListView::Static`（`ScrollItemsWidgetMV.cpp:147`）；未找到 QDrag/startDrag/dropEvent 等业务实现 | 补拖出 MIME、拖入 Pinboard、组内排序和失败回退 |
| 编辑 | 详情/大预览、图片缩放、别名、部分链接变换和导出 | `ClipboardItemPreviewDialog.cpp:554`、`ClipboardItemDetailsDialog.cpp:612` 为只读；别名不等于正文编辑 |
| 快速栈 | `widget/QuickPasteStack.*`：光标旁最近 9 条/过滤/数字粘贴 | 是最近条目选择器，不是 S06 的临时收集/消费队列；保留已有功能并单独实现 Paste Stack |
| 隐私设置 | `utils/MPasteSettings.h:26` 起、`ClipboardMonitor.cpp:193/842`：热键、保留期、来源过滤、敏感标记等 | 未见暂停采集入口；补产品设置、屏幕共享可见性与更完整状态反馈 |
| 存储与同步 | `data/LocalSaver.cpp:33/104/234` 写 v7、读 v4–v6；`widget/SyncWatcher.h:23` 外部文件夹变化监听 | 保留数据格式；外部同步文件夹不是自有账号、iCloud 或共享权限协议；自定义组需兼容的额外元数据 |
| 性能 | 分页/连续、懒加载、缩略图队列、有界线程池及缓存（`ScrollItemsWidget.h:283`、`BoardPagination.cpp:16`、`ClipboardBoardServiceAsync.cpp:51`） | 现有机制值得保留，但尚无 Windows 实测，不能声称大库流畅 |

一个待测平台问题：唤起用 `geometry()`（`MPaste.cpp:320`），缩放重新定位用 `availableGeometry()`（`MPasteWidgetUI.cpp:633`），需要覆盖任务栏位置和多屏/DPI，当前不能把静态差异宣称为已复现 bug。

## 5. 路线比较与选定架构

| 路线 | 复用/代价 | 判断 |
| --- | --- | --- |
| A：保留 Qt Widgets 重做全部 UI | 采集、列表、预览、IME、平台桥接可复用最多；复杂玻璃/动画需要大量手写绘制与缓存 | 可作回退，不作为长期首选 |
| B：C++ 核心 + Qt Quick/QML 逐屏替换 | 可独立迭代视觉与动效，同时保留 MIME/存储；需要模型、图片、命令接口和窗口焦点桥接 | **Agent 受委托选择**，先做小范围可运行验证，再扩大迁移 |
| C：换栈完全重写 | 重新建立 Office/OLE、敏感过滤、历史兼容和原生粘贴，且仍需 Windows 平台代码 | 当前没有能抵消重写成本的证据，不选择 |

Qt Quick 不会自动生成 Paste 的视觉效果。复刻仍要建立自己的布局、绘制、动效和 Windows 材质适配，并在目标机器验证。P02 的可运行对照若暴露不可接受的焦点/渲染问题，记录证据后再选择 A；不能提前删除可用的 Widgets 路径。

建议结构：

```text
Qt Quick 界面（面板 / 卡片 / 搜索 / Pinboards / Stack）
        ↓ 模型角色、命令、可观察状态；不直接读写磁盘
C++ 应用接口（查询 / 选择 / 编辑 / 整理 / 粘贴编排）
        ↓
已有 BoardService + LocalSaver + ClipboardItem + ExportService
        ↓
Windows 适配（剪贴板/OLE / 热键 / 焦点 / 拖放 / 材质 / OCR）

Widgets 旧界面在迁移期间调用相同接口，作为功能基线与回退。
```

具体边界：

1. **保留核心**：`ClipboardItem`、`LocalSaver`、`ClipboardBoardService{,IO,Async}`、`ClipboardMonitor`、`ClipboardExportService`、`OleClipboardDataObject`、`PlatformRelated`、`HotKeyManager` 等能力按需适配，不全量搬家或换数据库。
2. **解开窗口耦合**：`ClipboardAppController.h:33/55` 当前依赖 `ScrollItemsWidget/QWidget`，不是可以直接绑定 QML 的无界面内核。P02 提供应用接口，逐项迁出视觉对象引用，避免双份业务逻辑。
3. **模型与图像**：`ClipboardBoardModel.h:14` 已是 `QAbstractListModel`，但缺少 QML 的角色名，部分角色返回 QPixmap/自定义值；增加明确的适配模型与图片提供器。QML 只拿安全显示字段、稳定条目标识和资源 URL，不拷贝完整 MIME 到每张卡片。
4. **宿主选择**：优先验证独立 Qt Quick 顶层面板与现有 C++ 服务配合；不默认把所有 QML 塞进 QQuickWidget。旧 Widgets 对话框可分阶段保留；P02 必测前台窗口恢复、IME 与跨窗口焦点。
5. **线程**：GUI/QML 状态更新在主线程；磁盘、索引、网络元信息和 OCR 继续走后台服务。图片缓存、请求取消、过期结果丢弃需有明确所有权。
6. **Pinboards 数据**：计划用独立、版本化的分组元数据保存 board ID、名称、颜色、顺序、条目归属；不为了 UI 改写原 `.mpaste` 载荷格式。P07 再明确原子保存、迁移、缺失文件恢复和旧版本回退策略。
7. **命令状态**：多选、编辑、删除撤销与 Paste Stack 使用显式操作状态；Stack 是独立临时队列，不更改历史时间线的存储顺序。
8. **本地智能/MCP**：默认关闭，独立能力模块；客户端授权/撤销、读取范围和本地处理边界独立设计，不趁 UI 迁移启用外部服务。
9. **本机存储**：保留本地历史目录及文件变更监听。P18 同步、共享协议与身份权限能力已于 2026-12-06 取消。

## 6. 切片路线与可交付结果

P00 为当前调研片。下面每片在进入业务实现前按根规则提供 10–15 行方案和验收命令；完成适用检查、构建、回归后独立提交。没有报告运行证据的条目不能打勾。

| ID | 交付 | 最小验收 | 依赖 |
| --- | --- | --- | --- |
| P00 | 本文、源码差距与首片方案 | 官方证据可追溯、路径正确、设计复核和差异检查 | 无 |
| P01 | Windows 工具链、独立数据/配置/日志与合成样本、基线构建和运行手册 | 本地新构建能独立启动；合成采集→检索→预览→粘贴→重启保留；与真实历史/根运行包隔离 | P00 批准 |
| P02 | 应用接口、QML 模型/图片、最小新面板与 Widgets 回退 | 同一合成条目在两界面可见；原格式粘贴不变；焦点/IME/渲染可运行验证 | P01 |
| P03 | 底部面板、工具栏、尺寸与显示器行为、Compact Mode | 浅深色、100/125/150/200% DPI、工作屏切换、任务栏、唤起隐藏 | P02 |
| P04 | 类型卡片、来源图标、时间/标题、选中/悬停/加载失败 | 固定类型样本逐屏比对，不裁错图、不漏长文本、不把缩略图当载荷 | P03 |
| P05 | 键盘/鼠标操作状态机、上下文菜单、内容拖出 | 不用鼠标走通搜索→选择→预览→粘贴；多选可见；拖出产生真实载荷 | P04 |
| P06 | 全局搜索、内联条件和过滤建议、Jump to History | 多条件交集、中文输入、异步结果不倒退、搜索不局限当前分组 | P05 |
| P07 | Pinboards 与兼容元数据 | 建组/改名/配色/排序/移动/拖排，重启保持；条目历史与分组归属符合 S05 | P06 |
| P08 | 原格式/纯文本和多选直接粘贴 | 记事本、浏览器编辑区、富文本编辑器的实际输出；Office 可用时验证 Office；失败有回退 | P05；分组相关回归 P07 |
| P09 | 真正的 Paste Stack | 收集、多选建栈、重排、逆序、消费、Undo、Paste All、关闭清空 | P08 |
| P10 | 富预览、新建、重命名、正文/图片/颜色编辑 | 编辑载荷后预览/检索/粘贴/重启一致；取消和撤销不损原数据；链接内嵌预览另核依赖 | P07、P08 |
| P11 | Windows OCR 搜索/高亮、颜色分类、内容导出 | 人工确认文字样本；#1A2B3C/1a2b3c 与 #FFF/rgb()/六位纯数字边界符合 S08 | P06、P10 |
| P12 | 历史与采集完整性回归 | 去重、并发复制、MIME、懒加载、旧 v4–v6 读取、v7 回写、保留保护与重启回读 | P07、P10、P11 |
| P13 | 偏好、快捷键设置、暂停、隐私、保留、托盘和屏幕共享可见性 | 设置保存/恢复；暂停不采集；排除和敏感格式不入库；屏幕共享行为单独实测并说明平台限制 | P03–P12 |
| P14 | 统一动效与性能调优 | 固定机器 100/1,000/10,000 条样本测量、合成图片/长文；避免全量载荷驻内存 | P03–P13 |
| P15 | Windows 安装/升级产物与核心桌面验收报告 | 新目录产物、升级保数据、卸载边界清楚；截图与行为矩阵都闭环，列出全部待补差异 | P14 |
| P16 | 本地 MCP 等效能力 | 默认关；新客户端批准、读操作、组织动作、撤销、未授权拒绝 | P07、P12、P13 |
| P17 | 本地智能推荐/写作等效能力 | 先定 Windows 本地模型与资源预算；隐私和质量有独立证据，明确不等于 Apple 实现 | P12、P13；具体方案另审 |

当前顺序按 2026-12-06 用户指令先完成主面板、卡片、已有窗口和动效样式，再收敛核心功能、性能与 Windows 交付，随后处理可选 P16/P17。原编号继续作为历史追踪 ID，详见[当前清单](../plans/2026-12-06-paste-remaining-slices.md)。

每片预算按交付验证修订，不给未经构建/实测的工期承诺。发现新阻断 bug 时先登记更高优先级 bug 片，当前功能片暂停，遵循根协议。

## 7. P01 首个开发切片方案（12 行）

1. 定向核对 Qt/CMake/匹配 MinGW 的可用位置，记录版本；当前 PATH 和常见目录均未发现开发工具链。
2. 参考 `.github/workflows/release.yml` 的 Qt 6.11.2/MinGW 13.1，重新验证官方归档与校验值；用独立工具目录，不覆盖根运行包。
3. 以 `build/` 为构建目录，设置当前进程的 Qt/CMake/MinGW PATH，执行 AGENTS 中 Windows Debug 配置和构建。
4. 先保留 Widgets 基线；只在 P02 开始引入 Qt Quick/QML 模块，P01 不更改用户界面。
5. 在 `MPaste.cpp` 启动阶段和 `utils/MPasteSettings.*` 增加显式测试 profile/data-root，须早于日志、设置单例和单实例锁初始化生效。
6. 同时隔离历史、设置、日志、锁名/IPC、同步目录与启动采集；测试 profile 不导入当前剪贴板、不注册默认全局热键/键盘钩子。
7. 在 `tools/windows/` 新增验证入口和中文/长文本、HTML、链接、颜色、图片与文件合成样本；优先 fixture 注入，不读取真实历史。
8. 保存第一套现状截图及样本元信息，明确“旧版现状”与“Paste 官方参考”，不将现状截图当成复刻验收。
9. 运行合成采集→检索→Space 预览→粘贴到指定测试接收窗口→退出重启回读；校验输出内容和原始格式，记录未覆盖应用。
10. 添加有价值的 profile 路径/默认行为检查，核对根运行文件及真实数据不变；不对生产目录执行清理或迁移。
11. 同步被改文件头及所属 `readme.md`/`utils/README.md`，运行 `git diff --check` 和 `git diff --cached --check`。
12. 按构建、隔离检查、真实桌面回归分别报告；全部适用项通过才完成 P01 并独立提交，失败最多自愈三轮后交接。

P01 预计触及：`MPaste.cpp`、`utils/MPasteSettings.{h,cpp}`、可能的 `utils/SingleApplication.*`、`tools/windows/`、根 `readme.md`、`utils/README.md`、验证文档，以及 `.agent/MEMORY.md` 和临时 TODO CSV。具体以隔离路径审计结果最小化，不能靠仅设置日志目录或后改 saveDir 冒充配置隔离。

仅用独立 profile 不能隔离 Windows 的系统剪贴板：日常实例若仍在监听，合成复制也可能进入日常历史。因此 fixture 注入先用于存储/搜索/预览验证；真实系统剪贴板、全局快捷键与目标应用回归只在确认没有日常监听实例的受控会话进行。不自动退出或暂停日常实例；若当前会话不满足条件，继续独立检查，并把该项明确列为待验收，不能称 P01 全部通过。可优先使用独立 Windows 用户会话/测试机，是否可用在 P01 核对。

独立设计复核已完成（2026-11-28）：没有阻碍 P01 规划的重要遗漏；复核提出的系统剪贴板与全局热键隔离边界已补入上文。架构选择与窗口耦合的现状、官方证据和运行验收的区别均已复核；设计仍待用户批准。

## 8. 验证与事实边界

本轮 P00：只读源码与官方网页、设计文档和项目任务登记；不需要完整构建。执行文档/路径与差异检查，收尾仅提交 P00 文件，不推送。

后续 Windows 业务切片：

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug "-DMPASTE_QT_ROOT=$env:QT_ROOT_DIR" -DMPASTE_ENABLE_WINDOWS_DEPLOY=OFF
cmake --build build --parallel
git diff --check
git diff --cached --check
```

Windows 当前没有现成自动化测试入口或 CTest 注册。`python3 tests/gnome-wayland/run.py --binary build/MPaste` 只适用于 Linux/GNOME Shell 51，不能作为本轮 Windows 检查。P01 建立实际可用的 Windows 验证入口后，各片补相应命令。

本机尚无可用 CMake/Qt 开发版/编译器；Qt 运行 DLL 不等于开发环境。没有启动根目录运行包，没有验收新代码或 Paste macOS 实机，没有验证云同步/本地模型。本次完成的是研究与可审查的设计，不是产品复刻完成。

## 9. 待后续切片处理的设计细节

- P01：工具链确切可下载版本、隔离设置/锁/日志路径和不采集现有剪贴板的入口。
- P02：QML 角色/图片接口、顶层窗口宿主与 Widgets 回退开关；以可运行验证决定细节。
- P03–P05：正式视觉 token、快捷键映射、DPI 截图及菜单/焦点行为。
- P07：分组元数据原子保存、旧收藏迁移和旧版回退含义；涉及迁移前先提供备份与恢复方案。
- P08–P10：混合类型多选的组合规则、Stack 顺序与撤销、编辑影响 MIME 的规则。
- P13、P16、P17：屏幕共享捕获排除、本地推荐与 MCP 授权的剩余平台边界按各片记录。

以上细节可在所属切片批准前收敛；不影响先批准并实施 P01 的独立环境工作。最终交付声明需列出保留的核心功能、可选 P16/P17 状态及平台差异。
