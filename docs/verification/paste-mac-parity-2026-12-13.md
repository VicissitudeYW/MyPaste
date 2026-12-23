# Paste for Mac 功能对照

本地实现与范围更新于 2026-12-15。对照范围为 Windows Quick 主面板及共享剪贴板业务。Paste 功能依据 2026-12-13 访问的官网、帮助及更新记录。对照只涉及公开的交互和本地可确认的行为，不推断 Paste 内部实现、逐像素一致性或真实桌面验收结果。

## 总览

MyPaste 已覆盖本机采集、搜索、选取、编辑和再次粘贴的主流程。定时暂停、指定看板与日期范围、可配置的纯文本粘贴策略现已接入 Quick。注意：纯文本策略可设置，但新配置的开箱值仍为关闭；默认继续保留原粘贴格式。面板内按 `Ctrl+Shift+,` 进入剪贴板设置。写作、MCP、跨设备同步、内置浏览器与团队协作均在当前单机面板范围之外。

本版在 `qml/PanelMotionSettings.qml` 提供四种面板模式、三档时长、独立控件反馈开关和不读取历史的预览。按 `Ctrl+,`、右击看板或从托盘的“面板动效”进入。具体时间与曲线是 MyPaste 的设计取值，官方没有给出可逐帧比对的参数。

[P15ae 桌面安装版](p15ae-quick-desktop-2026-12-15.md) 已在 Windows 私有桌面验证同一窗口的显示、收起和重新显示。桌面快捷方式、九档图标及 P15ad 回滚版已核对。剪贴板设置和托盘共用新的历史保留设置窗口。窄窗操作、短屏滚动、缩短保留期确认、浮动队列、短文预览和搜索结果 `Ctrl+G` 回跳通过隔离交互测试。日常桌面视觉验收仍待完成。

### 前端还差什么

| 区域 | 本版进度 | 仍待完成或验证 |
| --- | --- | --- |
| 主面板 | 淡入淡出、内容轻滑、底边缩放，收起途中可反向唤起。工具栏、卡片选择、滚动指示器、菜单、编辑器和预览共用动效偏好 | 在真实桌面核对连续热键、点击别处、托盘切换和滚动惯性。多屏暂不纳入范围；高对比与系统减少动态效果应优先 |
| 预览及编辑 | 短文本按正文收缩，长文滚动，图片和链接保留各自布局。已核对两种主题的独立窗口。格式按钮提示保留选区、焦点和草稿 | 真实桌面遮暗层、短屏及滚轮手感还需确认。Quick 未发现专用 PDF 页面渲染入口 |
| 菜单及设置 | 设置与清除确认使用圆角表单。历史保留期限可由托盘或剪贴板设置打开，单实例窗口与面板共用配色、字号和动效偏好。窄窗下历史图片补识别操作换行。浮动 Stack 的原生窗口不激活，同线程测试输入框保留焦点 | 保留期缩短仍使用原有安全确认。跨应用队列接收、关于与 Widgets OCR 的实际操作仍待验收 |
| 材质与图标 | 原创暖橙夹板图标含九档 ICO，默认关闭 Acrylic | 真实桌面的字体、圆角、托盘小图标及 Windows 图标缓存仍需目视确认。非 DWM 材质另行评估 |

## 分类口径

- **已具备**：当前源码确认有对应入口或业务能力；仍不等价于 Paste 的所有细节。
- **部分具备**：有相邻能力，但官方描述中的明确行为尚缺或需要桌面验收。
- **值得做**：适合剪贴板面板且在本地证据中缺失的可选差距，不构成默认产品承诺。
- **明确排除**：用户已定产品边界，或是与 Windows Quick 面板不匹配的平台/商业功能。
- **需决策**：技术上可能适用，但涉及产品范围、隐私、复杂度或商业选择，不能由调研代替用户拍板。
- **待核验**：这次只读源码检查不足以确定，不能写成“没有”。

## 已具备

| Paste 能力 | 本地证据与差异 | 官方来源 |
| --- | --- | --- |
| 自动捕获并浏览剪贴板历史、展示来源和时间 | 共享 ClipboardApplication / ClipboardMonitor 负责采集；`ClipboardItem`、`LocalSaver` 持久化 MIME 与条目；`qml/Main.qml` 显示主列表。窗口关闭不代表后台采集停止。多 MIME、延迟载荷和内容去重在实现内另有边界。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac)、[What Paste captures](https://pasteapp.io/help/what-paste-captures) |
| 隐私过滤及忽略来源应用 | `utils/MPasteSettings.h` 提供敏感过滤和 ignored apps 设置；`utils/ClipboardMonitor.cpp` 在采集链路检查敏感内容与应用。行为和检测范围不必与 Paste 相同。 | [What Paste captures](https://pasteapp.io/help/what-paste-captures)、[Exclude apps](https://pasteapp.io/help/exclude-apps) |
| 自定义看板、收藏和归档 | Quick 导航模型和 `QuickBoardMetadataStore` 管理看板。`QuickPanelHost` 提供排序、归档、恢复和将条目复制到自定义板。本机看板与团队共享分开计算。 | [Organize with Pinboards](https://pasteapp.io/help/organize-with-pinboards) |
| 搜索、组合筛选、结果回跳 | `QuickBoardSearchFilter` 支持当前、全部或指定多个看板，叠加关键词、类型、来源、今天、昨天、近 7 或 30 天、本周、上周、本月、上月或含首尾日的自定义范围。按本地复制日期匹配，可返回来源看板或历史。 | [Search and filters](https://pasteapp.io/help/search-and-filters)、[Updates](https://pasteapp.io/updates) |
| 历史保留策略、超期清理 | `MPasteSettings` 以日/周/月/年/永久配置保留期；`ClipboardBoardSession::trimExpiredItemsChecked` 处理实际过期清理并由持久化服务保留收藏项。设置缩短的删除确认有独立 UI。 | [Control history retention](https://pasteapp.io/help/control-history-retention) |
| 手动清空历史 | Paste 有清空入口。MyPaste 在剪贴板设置中二次确认，仅清除未固定、未收藏的历史项，保留自定义看板。加载或保存状态不确定时拒绝执行，处理后报告成功与失败数。 | [Control history retention](https://pasteapp.io/help/control-history-retention) |
| 队列式顺序粘贴 | `FloatingPasteStack.qml` 可在面板关闭后继续收集和逐项操作，支持上下移、逆序、撤销、拖出和全部粘贴。可选 `Ctrl+Alt+Shift+C/V` 控制收集和下一项。减号隐藏并保留，关闭清空临时队列。 | [Using Paste Stack](https://pasteapp.io/help/using-paste-stack)、[Updates](https://pasteapp.io/updates) |
| 编号快速粘贴、单次反转 | 聚焦卡片后按住 Alt 或选配 Ctrl 显示当前结果前九项的编号，配数字粘贴，附加 Shift 反转格式。编辑器和输入法组合时不接管数字。 | [Quick Paste with numbered shortcuts](https://pasteapp.io/help/quick-paste-with-numbered-shortcuts)、[Keyboard shortcuts](https://pasteapp.io/help/keyboard-shortcuts) |
| 暂停采集 | 可选 5、15、30、60 分钟或手动恢复，托盘有倒计时。恢复和重开均等待新复制。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac) |
| 纯文本粘贴策略 | 可在设置中将文本类条目默认按纯文本粘贴，Shift 临时反转；Paste Stack 可跟随设置或单独指定格式。图片和文件保留原始数据。`plainTextByDefault` 新配置初始为 `false`，所以目前是“支持默认纯文本选项”，不是“开箱即默认纯文本”。 | [Paste as Plain Text](https://pasteapp.io/help/paste-as-plain-text) |
| 链接预览 | Space 显示已保存的标题、域名、网址和可用的本地封面。可复制标题、网址、净化链接或 Markdown，外部打开使用默认浏览器。多条网址回退为正文。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac) |
| 编辑、重命名和撤销最近编辑 | `qml/Main.qml` 中菜单和键盘操作调用 QuickPanelHost 编辑 API；`ClipboardBoardSession` 保留受控编辑快照并提供撤销；图片可旋转。文本支持新建和编辑。此实现不限于 Paste 所提供的 Mac 编辑入口。 | [Edit and label items](https://pasteapp.io/help/edit-items-before-pasting) |
| 图像文字识别（OCR）与定位 | OCR 就是读取剪贴板图片像素中的文字。`OcrService`、`ClipboardApplication` 管理识别与侧车；`ClipboardBoardService::buildIndexedItemMeta` 把匹配条目的识别文本加入搜索索引（fingerprint 有校验）；`qml/PanelOcrResultDialog.qml` 显示识别词框并高亮图中文字命中。自动识别默认关闭；自动及历史补识别在本机运行，单张手动识别仍遵循后端设置。这里不是对整份 Office/PDF 文档做全文解析，识别效果还受图像、语言和缓存状态影响。 | [Search and filters](https://pasteapp.io/help/search-and-filters) |
| 图片作为文件拖出 | `QuickNativeDrag` 同时提供图像 MIME 和独立 PNG 文件 URL。已用合成透明图片检查像素和取消回收。不同接收应用的格式选择仍需实测。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac)、[Updates](https://pasteapp.io/updates) |
| 文本、富文本、图片条目保存为文件 | `QuickPanelHost::saveBoardItemToFile`、`quick/QuickFileExport.cpp` 和卡片菜单提供显式文件导出。显式保存不等于拖到目标时一定生成图片文件，也不代表支持任意文件附件的再次导出。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac) |
| 菜单栏/系统托盘入口与全局热键 | `MPaste.cpp` 注册 HotkeyManager；`QuickPanelHost.cpp` 创建 tray 菜单与 Trigger 切换面板。此处是 Windows 托盘类比，不代表 macOS 菜单栏体验。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac)、[Keyboard shortcuts](https://pasteapp.io/help/keyboard-shortcuts) |

## 部分具备

| 能力 | 本地差异 / 边界 | 官方来源 |
| --- | --- | --- |
| 失焦关闭、点击外部后消失 | `QuickPanelHost.cpp` 在失活后复核展示代次和焦点。`qml/Main.qml` 已实现可反转显隐，普通收起等待视觉完成，执行粘贴立即隐藏。实机焦点和视觉观感仍待验收。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac) |
| 关键词搜索与全文索引 | `Ctrl+F` 聚焦搜索，边输入边筛选。`QuickBoardSearchFilter` 先查元数据，再异步搜索延迟加载的正文。类型、来源、日期和看板前缀会给出筛选建议。第一次 Esc 清掉关键词并保留筛选，空关键词时再按 Esc 收起。Paste 的 `Command+G` 回到结果所在的 Clipboard 或 Pinboard，Quick 使用 `Ctrl+G`，从搜索框、卡片或菜单回到所属看板并选中原条目。另有“前往历史记录”按内容匹配历史副本。搜索图片中的文字需要先完成 OCR，文档全文索引与官方排序细节未验证。 | [Search and filters](https://pasteapp.io/help/search-and-filters) |
| Compact 与当前屏幕适配 | `QuickPanelHost::resizePanelHeight` 使用当前 `QScreen` 工作区界限。实现是可缩放面板，但是否自动 Compact、卡片可见数与拖动尺寸是否等价，仍需单屏真实 DPI 验收。多屏适配按用户决定暂不考虑。 | [Paste on Mac](https://pasteapp.io/help/paste-on-mac) |

## 值得做

排序以剪贴板核心工作流、范围清晰和独立离线可用为先；“值得做”仅是产品候选。

| 优先级 | 候选能力 | 依据与初步范围 |
| --- | --- | --- |
| P1 | 验证外部图片接收 | 用 Explorer、浏览器上传和常用编辑器核对 PNG 文件和图像 MIME。普通粘贴为独立文件仍需单独评估。 |
| P3 | 本机备份和恢复说明 | 已有独立的清除历史入口。可梳理现有 `.mpaste` 目录迁移和导出方式，说明怎样保留本机副本，避免重复实现或无提示删除。 |

## 明确排除

- **撤销清空历史**。依照用户决定，清空历史须二次确认且不可撤销。Stack 仍可撤销最近一次成功消费。多屏适配暂不纳入本次范围。
- **内置浏览器**。用户选择本地链接预览。预览本身不发起网络访问，采集阶段原有元数据获取偏好保持原样。

- **本地写作和写作生成**：`LocalWritingService` 与写作设置入口已移除。Paste 的 Apple Intelligence Writing Tools 属于可选 AI 写作辅助，不应被误称为 Paste 核心剪贴板历史缺口；本地写作已由用户明确收缩出产品范围。
- **MCP 服务与 AI 工具连接**。Paste 在 2026 年 6 月发布了该能力。MyPaste 精简版已移除桥接程序、服务、凭据访问代码和界面，旧配置和用户凭据保留。本轮不恢复该功能。
- **同步、配对与设备筛选**。项目记录中 P18 已取消，当前无跨设备数据来源。设备筛选随同步一并排除。
- **iPhone/iPad App、iOS Paste Keyboard、分享扩展、iOS Widget、iPhone 扫描**：其依赖 Apple/iOS 系统，不属于 Windows 面板实现；未来跨平台产品仍可另立项目评估，不把没有 iOS 客户端写作 Windows 前端缺陷。官方信息见 [Paste on iPhone](https://pasteapp.io/help/paste-on-iphone)、[Paste on iPad](https://pasteapp.io/help/paste-on-ipad)、[Updates](https://pasteapp.io/updates)。
- **macOS Spotlight 短历史、macOS Accessibility 权限设置、菜单栏行为以及 macOS/iOS 窗口管理**：平台原生整合，不直接移植。Windows 热键、托盘和粘贴注入须按 Windows 权限/焦点模型独立验收。
- **Paste for Teams / Shared Pinboards / 团队账单与邀请权限**：Paste 官方页面显示协作与付费团队计划依赖同步和账户体系。本地此前明确取消 P18 同步/共享（`.agent/MEMORY.md`）；不应恢复作为本地单机面板的一部分。
- **DWM Acrylic 磨砂**：这不是 Paste for Mac 的功能分类项。用户已决定当前 DWM Acrylic 路线保持关闭；若将来考虑非 DWM 自绘材质，应单独评估而不复开既有失败路线。

## 需决策 / 待核验

- **OCR 的识别质量和负载**。自动识别默认关闭。自动和历史补识别只在本机运行，用户手动操作单张时沿用已有后端配置。已验证合成图和重开后的缓存，仍需评估大批历史图片的耗时和不同语言包的识别质量。
- **“没有条目数上限”是否为正式产品保证**：源码已不使用旧 `maxSize` 变量进行清理，但磁盘空间、索引能力及启动时间仍有限；官方宣传 Paste unlimited 不应自动转换为 MyPaste 的 SLO。
- **Paste Stack 窗口与焦点**。[官方说明](https://pasteapp.io/help/using-paste-stack)描述独立队列面板、逐项粘贴、拖出消费和提前关闭清空。本机浮窗隐藏保留队列，关闭清空队列。拖放只有目标接受复制才消费。仅复制时等待发布成功，自动粘贴还需发送成功，失败保留未处理项。[私有桌面与内存发布验证](paste-stack-focus-2026-12-14.md)核对了 Windows 不激活样式、同线程输入框保有焦点和队列恢复顺序。真实外部应用间的焦点切换及正文接收仍待验证。
- **外部拖入与悬浮容器覆盖**：本地明确创建卡片、拖放至活动看板、卡片拖到外部目标；对当前桌面未做接收矩阵测试。图片拖出实际提供图像 MIME 与独立 PNG 文件 URL；Explorer、浏览器上传和编辑器最终选择哪种格式仍待实机，不应因为有 QDrag 就标为等价。

## 官方证据索引

仅使用 Paste 官方域名的主页、帮助中心、产品页及更新记录。访问日期：2026-12-13。关键时间点：2026-11-17 Stack 升级，2026-06-02 MCP 上线，2026-04-29 Jump to History，2026-03-24 Pinboard Search Filter，2025-12-09 Power Search，2025-10-14 屏幕分享隐私控制，2025-09-15 Paste 6 Liquid Glass，2025-09-02 Teams，2024-07-24 预览/编辑/OCR/图像编辑，2024-05-22 图片作为文件拖放/粘贴，2024-02-20 暂停采集。

- 产品范围见[主页](https://pasteapp.io/)与[Teams](https://pasteapp.io/teams)。
- 产品帮助：[Paste on Mac](https://pasteapp.io/help/paste-on-mac)、[What Paste captures](https://pasteapp.io/help/what-paste-captures)、[Search and filters](https://pasteapp.io/help/search-and-filters)、[Pinboards](https://pasteapp.io/help/organize-with-pinboards)、[Paste Stack](https://pasteapp.io/help/using-paste-stack)、[Quick Paste](https://pasteapp.io/help/quick-paste-with-numbered-shortcuts)、[Keyboard shortcuts](https://pasteapp.io/help/keyboard-shortcuts)、[Plain Text](https://pasteapp.io/help/paste-as-plain-text)、[Edit items](https://pasteapp.io/help/edit-items-before-pasting)、[History retention](https://pasteapp.io/help/control-history-retention)、[Direct paste](https://pasteapp.io/help/paste-directly-to-other-applications)、[Storage / backup](https://pasteapp.io/help/where-paste-stores-your-data)、[iPhone](https://pasteapp.io/help/paste-on-iphone)、[iPad](https://pasteapp.io/help/paste-on-ipad)
- 官方版本时间线：[Updates](https://pasteapp.io/updates)，页面说明其记录每项已发布的新功能和改进。该页是随时间更新的当前列表，具体发布时间按页面发布日记录。

官方部分依据 12 月 13 日读取的帮助页和版本记录。后续更新核对本地代码及合成数据测试，详见[桌面交付记录](motion-desktop-release-2026-12-13.md)。
