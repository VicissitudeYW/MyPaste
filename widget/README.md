<!--

input: 依赖 widget 目录的实际结构、界面职责与近期实现变化。
output: 提供 widget 目录说明，记录共享保留期表单、纯文本版本接口、原格式发布来源隔离、卡片与预览、详情来源标题纯文本、checked 复制、预览关闭失效、设置完整快捷键文字及短工作区适配职责。
pos: 界面层目录说明文档。
update: 修改本目录文件时，同步更新本 README。
-->

P12d 的 ActionService 先按现有模型匹配、再按已有指纹索引解析并复制实际稳定名称，批量只提交 checked 磁盘删除成功项，并输出实际成功名称及数量。同步计数通知后重新查找名称定位当前行，纯模型调用继续受支持。Widgets 单项与批量共用结果消费入口，命令期间合并本控件分页刷新，只清理成功项缓存和 OCR pending，并恢复存活项的选择、预览状态及缩略图重试集合。单项成功以删除目标所在页和原位置选择下一项，原选中项与删除目标不同时也遵循此规则；零成功保留原选择。菜单、hover 和批量取消收藏等待 Application 的协调删除结果，失败保留星标和可重试按钮。

# widget

本目录负责 Widgets 界面与宿主适配。共享模型、checked 看板操作与发布控制器现归 [app/](../app/README.md)，声音和目录监听现归 [utils/](../utils/README.md)；下方历史功能记录中的同名类型从各自唯一实现引用。

设置、关于、详情、预览与 Widgets 单张 OCR 的标题栏共用 `AuroraChrome.h` 中的 `CloseButton`。叉号由两条圆头线绘制，颜色跟随按钮文字色，按下时缩短。保留 `auroraClose` 样式、关闭提示和无障碍名称。每个窗口自行处理焦点和关闭动作。

共享应用层的历史 OCR 进度按条目计数，涵盖图片与 Office 条目中的图像。批量补识别和清除历史的设置入口在 Quick 面板中，Widgets 的单张识别入口和后端选择保持原样。

P04ah 为 `WindowBlurHelper` 的 QWindow 入口增加可选原生外沿控制。Quick 主面板自行绘制外沿时关闭 DWM 圆角及边线，Widgets 和其他调用方保持默认原生外沿行为。

P04ai 让 Windows Quick panelSurface 铺满 QML 宿主，并由同一圆角 HWND region 裁切；P04ak 将 Acrylic 从 Quick 的 alpha/D3D HWND 分离到独立非 layered、无 owner、不可激活的原生背景窗。背景窗复制 Quick 的实际 GetWindowRgn 与物理 GetWindowRect，置于其后，并跟随窗口区域、移动、尺寸、屏幕及 DPI 变化更新；Quick 内容窗关闭 Accent。P04al 背景窗启用 Acrylic Accent 时不再请求整窗扩展玻璃；隔离测试构建可隐藏背景窗作对照。`ACCENT_POLICY` 来自 `SetWindowCompositionAttribute` 非公开接口，原生区域契约不能代替对 DWM 最终合成效果的桌面目视确认。其他平台保留原 shadow inset。

P04aj 的自绘 QWindow 路径额外设置 `DWMWA_NCRENDERING_POLICY=DWMNCRP_DISABLED`，关闭边线/圆角属性未覆盖的原生非客户区阴影；Widgets 默认路径保持不变。Quick 的圆角表面同时停止 Windows 整体位移动效。

P04z 的设置窗口采用独立浅深侧栏、蓝底白字导航、页标题与分组层级，隐私说明放在对应开关或应用输入旁。保留六页设置、单滚动区、工作区夹限、长快捷键测宽及已有焦点轮廓。设置的高对比行为沿用原有主题入口。

P04ab 隐私页首轮浅色原型调整 Privacy 页留白，以暖色分组面板区分两组隐私设置，并将屏幕共享、链接预览、敏感内容及应用排除用语贴近参考图。共用侧栏与导航尺寸沿用原有布局，应用排除仍沿用原有逗号分隔输入与保存行为；参考图中没有对应设置行为的“忽略临时内容”未加入，营销合成图不作为原生材质或 DPI 验收依据。

P04r 的 Widgets 预览正文保留只读鼠标选择，并通过 Tab 进入正文。正文局部焦点边框保持原尺寸，Down、PageDown、Home、End 沿用 Qt 导航。当前可见正文实际获得焦点时，Ctrl+Home/End 滚动到首尾，正反 Tab、Space/Esc 关闭及 Enter 粘贴沿用对话框入口。

P10h 为共享 session 的 `updateItemText` 增加打开版本参数，保存前核对当前磁盘与模型。原即时编辑签名继续提供调用时取当前版本的兼容入口，成功保存及 Undo 沿用最新磁盘元信息。

P08c 的共享发布控制器在原格式首次导出失败后，只通过条目记录的非空 `sourceFilePath` 恢复载荷。原文件缺失或损坏时发布失败，条目可在原文件恢复后重试。有效驻留 MIME、v4–v7 原路径 loader、同文件 MIME offset 重定位及原来源的纯文本降级继续复用既有读取与导出逻辑。

P14h 的 `ClipboardBoardModel::NormalizedTextRole` 使用最多 500 个 UTF-16 代码单元的内存摘要，`TextLengthRole` 返回完整规范化正文的准确代码单元数。`DisplayRole` 与正文变更角色判断继续读取完整规范化正文。

P04o 的大预览标题与副标题允许水平收缩，超过实际宽度时右侧省略。标签和经过纯文本转义的 tooltip 继续保存完整原文，短名称沿用原生 QLabel 绘制，长名称不再把布局最小宽度撑到屏幕外。

P04k 将大预览头部的标题与副标题设为 `Qt::PlainText`。别名与来源名中的标签、实体字符按原文显示，原有别名优先、来源回退与类型/时间等信息组合逻辑继续使用。

P04x 将 Widgets 详情头部的标题设为 `Qt::PlainText`。来源名中的标签与实体字符按原文呈现，空来源时显示内容类型。

P07h 在共享 session 新增 `copyItemAsync`，用于 Quick 加入看板时等待实际后台保存。Widgets 的普通采集仍通过原 `addAndSaveItem` 与 `pendingItemReady` 回补。共享新建、正文编辑和撤销同时核对复制中的指纹预留。

2026-12-06 移除 P18 共享窗口与设置入口。“存储”页保留本机历史目录的选择与保存。

P04v 解除激活快捷键字段的固定宽度上限，按内部 `QLineEdit` 当前 `displayText()` 的 polished 字体测量完整文字。内部单字符最小尺寸提供样式、文本边距及原生留白，再加入外层实际宽度差与样式光标宽度，得到当前字段最小宽度，窗口继续通过 P04u 的自然尺寸与工作区上限适配。内部文本变化及字体、样式、焦点留白变化排队刷新尺寸，保存时阻塞外层信号的旧值恢复也会重新测量。`maximumSequenceLength(1)` 和既有保存入口继续限制一个组合。

P04u 为完整设置窗口保留固定标题栏，将侧栏与六页设置整体放入透明无边框的 `settingsContentScroll`。窗口按内容自然尺寸、标题和边距计算宽高，纵向内容溢出时预留竖向滚动条宽度，并随显示、目标屏幕及其工作区变化限制到可用尺寸并夹限位置。较大工作区恢复自然高度，较短工作区通过同一个滚动区访问完整内容，Tab/Shift+Tab 沿 Qt 原生焦点滚动揭示控件。卡片风格预览在 `fitToScreen()` 中按实际测量宽度与当前工作区上限动态切换三列或两列（预览仍为 165 DIP），避免高缩放、长文案或跨屏移动时产生横向溢出。

P04e 为完整设置侧栏和主题分段按钮恢复键盘焦点。Tab/Shift+Tab 进出互斥按钮组，方向键沿 Qt 原生组内导航切页和切换主题，Space 沿既有点击连接激活当前按钮。局部透明边框在聚焦时显示蓝色轮廓，侧栏外尺寸保持 180×40 DIP，主题按钮外高度保持 28 DIP。

P04m 为六个完整设置开关补齐 Tab 焦点策略和进出焦点重绘。轮廓位于 44×22 DIP 控件内部，线宽 2 DIP、中心线内缩 1 DIP、圆角 10 DIP。开启状态使用白色轮廓，关闭状态使用深色 `#26262c`，配合现有轨道色提示当前键盘目标。Space 通过基类按钮的既有激活与 toggled 保存连接生效。

P12c 的 Widgets 自动过期清理先保存已选条目的稳定名称，优先保存当前焦点项，再调用共享 session 的 checked 结果，仅清理实际删除项的缩略图状态与卡片缓存。计数通知可能同步刷新分页，包装层在结果返回后通过服务的 `filteredItemIndex` 重新定位第一个仍匹配的选中名称，以当前类型、关键词及异步命中集合的筛选坐标加载其页面，再恢复该页中的原选中项。定位仅遍历现有轻索引。只有失败或暂缓时保留当前选择，诊断由 session 记录数量。连续视图和分页视图共用此入口，普通删除及取消收藏的失败一致性见上述 P12d 实施说明。

P11d 在共享 application 层补充 OCR 图片快照、词框与展示代次。Widgets 继续通过既有正文完成和失败信号显示结果，Quick 使用完整展示信号。

P02：ClipboardAppController 已成为 app/ClipboardApplication 的兼容适配器；ScrollItemsWidget 的 model/service 由 ClipboardBoardSession 持有。共同去重、内容升级、收藏集合、过期历史清理、异步回补与 MIME 合并属于 session；Quick 自定义看板可选择跳过过期清理，分页、选择和预览策略仍由 Widgets 处理。首次装载完成后的当前剪贴板采集由共享 application 单次调度，窗口只观察 warmup 完成。索引构建期间到达的复制会按顺序暂存，并在历史可查后逐条处理。见 [共享应用层](../app/README.md)。

Widgets OCR 弹窗继续观察共享应用的 `ocrStarted`、`ocrCompleted`、`ocrFailed` 与 `lastOcrItem()`。共享调度限制一个手动请求在途，被拒绝的新请求不会替换当前弹窗的来源，缓存命中与后台结果都会核对来源内容。

`ClipboardBoardActionService` 统一文本、HTML 与原图文件保存，以及默认文件名、目录、后缀和格式过滤策略。Widgets `BoardContextMenu` 使用保存对话框实例，在覆盖确认前确定最终后缀。图片编码、文本写入与提交失败会保留既有目标文件。

P13 在 Widgets 面板菜单与托盘提供共享的暂停/恢复采集动作，勾选状态和托盘提示反映应用状态。暂停立即停止 Paste Stack 连续收集，保留已有历史与队列供粘贴；恢复后连续收集需再次主动开启。暂停状态只在本次运行生效。

P13c 在 Windows 的设置 → 隐私提供可选的屏幕捕获排除开关。策略覆盖 Widgets 与 Quick 的 Qt 顶层窗口，并在开关改变时立即应用；系统版本及录屏/共享程序可能影响效果，界面说明了 API 限制。

P01e手动验收仅通过 `desktopIntegrationEnabled()` 开放测试托盘及Alt数字钩子，配合入口中的Win+Alt+V热键与窗口追踪。测试托盘标注“MyPaste 手动验收”，可从退出菜单结束进程；默认自动profile仍无这些桌面能力，设置页的自启动限制和外部同步隔离保持生效。

P01d 的Windows单次发布仍通过 `PublicationBackend` 检查RuntimeProfile许可、`QClipboard::ownsClipboard()` 和同一存活MIME对象；Qt的void返回不代表成功。失败false/清fingerprint与guard/恢复monitor的契约保留。P01e在其上增加 `requestClipboard`：稳定导出快照，每次克隆MIME；最多4次尝试、50/100/200ms间隔、600ms调度预算，原生调用超预算返回后不得发送。无HRESULT时只把失败称为“未确认发布”。

双击、Enter/数字快捷键、纯文本、详情/预览、链接变体、快速粘贴和OCR入口通过完成回调决定隐藏、发送及按已保存名称重排；复制入口不发送。Windows预览/详情/快速粘贴等待成功再隐藏，耗尽通过现有托盘渠道提示，取消静默。请求发起时固定目标和原生前台HWND/PID/TID，等待期间切窗、关闭、Esc、上下文销毁、新请求或剪贴板序号外部变化即取消。成功先终结请求再隐藏；监听重连定时器按代次隔离。Linux仍同步完成发布。

P01b 的 `ClipboardPasteController` 在 Windows 上持有独立粘贴会话，重复请求先取消旧会话；所有结束路径恢复 `isPasting` 并发出 `pastingFinished`，拒绝/失败另发 `pastingFailed(reason)`。实际发送不再读取恢复时可能变化的全局 previousWindow，也不以固定 100ms 延迟替代原生前台校验。Linux 仍走原有激活/快捷键流程，MIME 导出和敏感过滤保持原样。

P01a 全文搜索从 `ClipboardBoardService` 的完整索引建立 Text/RichText 磁盘候选，不再依赖已经筛选的当前页模型；磁盘检查仍由服务后台执行。索引就绪后重试当前关键词，关键词切换、清空和重新加载均以 token 拒绝旧结果；异步结果保留索引中的 OCR 匹配。分页与连续模式共用匹配集合，类型过滤和当前页内置顶顺序保持现有规则。

P01 测试 profile 默认阻断控制器粘贴和详情/OCR/引导中的直接复制，关闭外部同步 watcher、全局 Alt 数字钩子及托盘显示。设置页不读写开机启动注册表，独立 INI 无法把历史路径改出 profile。`--test-system-clipboard` 仅开放剪贴板与目标窗口粘贴验证，全局快捷键/钩子仍关闭；普通模式沿用原有行为。

> `widget` 目录负责 MPaste 的界面层实现，包括主窗口、设置页、详情弹窗以及剪贴板卡片的展示与交互。

## 目录职责

- 提供主窗口、关于页、设置页和条目详情等界面组件。
- 负责剪贴板卡片、列表滚动、缩略图与链接预览等视觉呈现。
- 处理界面层交互，如悬浮操作、筛选、滚动、快捷选择和上下文菜单。

## 组件说明

- `AboutWidget.*`：关于窗口。
- 看板命令消费 `app/ClipboardBoardActionService.*`；本目录负责菜单、交互与实际结果展示。
- `ClipboardBoardModel` 在正文更新时同步发送文本、长度与类型等角色变更，供 Quick 卡片和搜索结果刷新。正文编辑与撤销会显式传入 `textBodyChanged`，使规范化 URL 相同的原始文本变更也能替换当前条目并通知正文角色，模型比较继续使用轻量字段。
- `ClipboardBoardProxyModel` 遇到由看板模型提供的数据时，通过嵌套代理索引映射到原始行并直接筛选模型持有的条目，避免读取 `ItemRole` 时深复制完整 MIME；其他代理源保留 `ItemRole` 回退。
- `ClipboardItemDetailsDialog.*`：条目详情：顶部一行标签（预览 / 文本 / 原始 / HTML / 格式，没有内容的变灰；文本条目的预览就叫“文本”），下面左边是内容（图片用 `ZoomableImageView`，链接是图加标题，文件是图标、名称和所在文件夹），右边一栏按类型列出事实（图片的尺寸与原图大小格式、文本的字数行数、链接的标题地址网站、文件是否仍在原处），再是来源与技术（格式、指纹）。“格式”页逐个列出格式和大小，同一份数据被几个格式共用时只算一次（虚线、“同上”）。两栏顶边、底边对齐；间距在 4 px 网格上，圆角 20 / 14 / 8 / 6 逐层嵌套。
- `LinkPreviewPane.*`：空格预览里链接的一页，左右分栏：左边是卡片上的网页预览图（按宽度完整显示、顶部对齐；没有图时是站点图标或首字母加域名，铺在来源应用颜色的底上），右边是站点、标题、网址（协议、域名、路径、参数分不同亮度，%XX 解码成可读文字，跟踪参数划掉）、参数表（跟踪参数变淡并标“跟踪”，有就显示“复制干净链接”），底下“复制网址 / 复制为 Markdown / 复制标题”。复制和 Markdown 粘贴走 `ClipboardItemPreviewDialog::copyTextRequested / pasteTextRequested`，以纯文本写剪贴板，不产生新卡片。窗口高度按右栏内容算，图片区手动摆放，不撑高窗口。
- 链接预览的 Markdown 输出转调 `UrlTidy::markdown`，与 Quick 链接动作使用同一标题转义和地址括号编码规则。空标题输出完整编码地址。
- `ZoomableImageView.*`：适合窗口显示图片、滚轮或触控板捏合以指针为中心缩放、拖动平移、双击复原，只画可见部分；空格预览与详情共用。长图可按宽度适合（从顶部读起）。
- `MPasteSettingsWidget.*`：设置窗口。侧栏依次为通用、快捷键、存储、隐私、文字识别、关于；按钮编号即页面顺序，`applyTheme` 的图标列表与之对应。Windows 隐私页还可选择将 MPaste 窗口从受支持的屏幕捕获路径排除。
- `MPasteWidget.*`：主窗口与主要交互入口。
- `PasteStackWidget.*` 提供临时队列视图，可排序、逐项或全部粘贴、撤销及清空。可通过卡片右键手动加入条目，也可选择「开始收集」收起队列和主面板，然后在其他应用内复制。通过主面板或托盘菜单重新打开 Paste Stack 后，可选择「停止收集」并保留队列。显式关闭队列会停止收集并清空。
  队列列表支持把条目拖到其他应用。目标接受复制后移除条目，可用撤销恢复。
- `MTextBrowser.*`：用于卡片正文展示的轻量文本浏览控件。
- `AuroraChrome.h`：「流光」窗口外观：圆角窗体、左上角应用色光晕、细边与顶部高光，以及标题、胶囊按钮、分段控件、输入框、面板的共享样式表；预览、OCR、设置、详情、别名、关于窗口共用。`attachBackdrop()` 让背景与画出的圆角一致：Linux 只模糊该形状；Windows 不开 acrylic（DWM 只能圆 8 px，会在 20 px 圆角外露出），去掉 DWM 圆角与边框，由逐像素透明画出同样的窗体。
- `QuickPasteStack.*`：第二种唤出形态「光标旁堆栈」：最近 9 条，数字键粘贴、Shift 纯文本、输入筛选、Tab 展开完整面板；窗口标题 `MPaste Quick`，GNOME Wayland 下由扩展摆放到光标旁。
- `ScrollItemsWidget.*`：横向滚动的条目列表容器。
- `ToggleSwitch.*`：设置界面中使用的开关控件。

## 维护约定

- 修改 `.ui` 文件时，保持对应的 `.h/.cpp` 行为一致。
- 修改卡片尺寸、滚动策略或窗口结构时，同时检查主窗口布局与交互体验。
- 若本目录结构或职责发生变化，请同步更新本 README。

## 卡片渲染逻辑（ClipboardCardDelegate）

- 卡片风格共五种（`MPasteSettings::CardStyle`）：静物、流光、海报、光晕（`CardGlow`）、极光（`CardBorealis`）。光晕和极光沿用流光的卡片结构（`paintCardContent` 里 `aurora` 为真）：光晕把应用色从卡片顶部晕下来、图标背后打光、边线带应用色；极光的卡片是半透明玻璃，极光本身由 `MPasteWidget::paintEvent` 画在面板上（三团径向渐变加两条光带和一层暗纱，按尺寸和主题缓存成一张 pixmap）。两者的选中环是渐变色加一圈光（`drawSelectionBorder`）；光晕还在面板顶边画一条同色发光细线。设置里的风格预览在 `fitToScreen()` 中按可用工作区宽度与实测布局宽度动态切换三列或两列。
- `cardrenderer/PosterCard.h/.cpp`：「海报」卡片风格（`MPasteSettings::CardPoster`）。卡片外壳与流光相同：`ClipboardCardDelegate::paintCardContent` 画统一的标题栏和底部说明胶囊，把标题栏以下直到卡片底边的区域交给 `PosterCard::paint`，由它按内容分情况画海报——纯文本：短句大字（来源应用色、首字出血，蓝紫色用深底浅字）、数字（撑满，单位红色）、段落（纸面、首字下沉）、多行短句（编号清单）、密钥/哈希（票根、四位一组、由内容生成的条码）、路径（逐级缩进）；代码：单行命令是带 `$` 的荧光终端，多行是带行号和简单着色的编辑器；富文本：引文、标题+正文的文章、含制表符且有缩略图时的「贴在桌上的一页」、draw.io 的蓝图；链接：站点色封面、带图（站点名与标题压在下沿）、裸域名大字、长标题的报纸头条；图片：整幅铺满、长图（高宽比 > 1.6）斜放的一页、小图（≤ 220×150）装裱、Office 形状放在方格纸上；文件：类型色块+巨型扩展名+类型花纹、文件夹、多文件 ×N、图片文件带标签；颜色：印刷色卡。海报自带颜色，深浅主题相同（富文本缩略图用主题墨色，所以那张纸在深色主题下是深色的）。富文本海报只用纯文字，不保留加粗和链接。

### 各类型绘制对比

| 类型 | 有 thumbnail 时 | 无 thumbnail 时（首次/生成中） | thumbnail 生成方式 | 持久化 | 每帧数据开销 |
|------|----------------|-------------------------------|-------------------|--------|-------------|
| **Image** | `drawManagedVisualPreview` → blit | loading 占位动画 | `buildCardThumbnailImageFromBytes` — 图片缩放裁剪 | ✅ | 轻量（pixmap 引用） |
| **Office** | `drawManagedVisualPreview` → blit（contain 模式） | loading 占位动画 | 同 Image | ✅ | 轻量 |
| **RichText-VisualPreview** | `drawManagedVisualPreview` → blit | loading 占位动画 | `buildRichTextThumbnailImageFromHtml` — HTML 渲染截图 | ✅ | 轻量 |
| **RichText-TextPreview** | `drawCoverPixmap` → blit | `drawWrappedText(text.left(500))` | `buildTextPreviewImage` — 白底+前500字渲染 | ✅ | 有 thumb: int 长度；无 thumb: 500 字符串 |
| **Text** | `drawCoverPixmap` → blit | `drawWrappedText(text.left(500))` | `buildTextPreviewImage` — 同上 | ✅ | 同上 |
| **Link** | 已读到网页（有标题）且有 og:image：`drawCoverPixmap` | `CardRenderUtils::paintWebAddress`：左侧网站色「书脊」（图标 + 竖排站名，上下渐隐），右侧站点、位置和粗体页面名（网页标题，或从网址路径整理出的名字）；有网页图片时按图片卡排版 | 不生成；开启「为链接抓取网页标题和图片」后存 og:image | ✅ | 轻量 |
| **Color** | — | `drawRoundedRect` + `drawElidedText(色值)` | 不生成（渲染极轻） | ❌ | 轻量 |
| **File（单文件图片）** | — | `localImageThumbnail`（QCache）→ blit | 内存 QCache，首次解码 | 内存缓存 | QCache 查找 |
| **File（单文件非图片）** | — | `localFileIcon`（系统图标，QCache） | 内存 QCache | 内存缓存 | QCache 查找 |
| **File（多文件）** | `drawCoverPixmap` → blit | 文件图标 + `joinFileNames` + 两行文本 | `buildFileListPreviewImage` — 白底+文件名列表 | ✅ | 有 thumb: URL 列表；无 thumb: 文本布局 |

### paint() 数据获取策略

| 数据字段 | 获取条件 | 开销 |
|----------|---------|------|
| `normalizedTextLength` | 总是获取 | O(1)，int |
| `normalizedText` | 仅当 `thumbnail.isNull()` 且非 Image/Office/Color | 字符串拷贝（Qt 隐式共享） |
| `normalizedUrls` | 仅当需要 text data，或类型为 Link/File | QList\<QUrl\> 拷贝 |
| 其他字段 | 总是获取 | 轻量（隐式共享/int/bool） |

### 设计原则

- 所有类型的预览都生成 thumbnail 并持久化到 `.mpaste` 文件（Color 除外，渲染本身极轻）。
- `paint()` 有 thumbnail 时只做 pixmap blit（~0.1ms），不做文本布局、渐变渲染或 URL 解析。
- thumbnail 在 `processPendingItemAsync` 后台线程生成，不阻塞 GUI。
- 下次启动时 `loadFromFileLight(path, true)` 从磁盘加载 thumbnail，无需重新生成。
- `previewTextForCard()` 对所有文本类型截断到前 500 字符，即使走 fallback 渲染也快。

## Recent Notes
- UI components now listen to ThemeManager for theme updates instead of coordinating via the main window.
- System tray context menus now receive the themed dark palette and stylesheet to keep text/icon contrast consistent.
- Auto-paste now attempts a disk rehydrate fallback when clipboard MIME data is missing, keeping favorites usable.
- Favoriting now tries to rehydrate full MIME data before persisting, reducing light-item paste failures.
- Renames/pin toggles now reload persisted offsets to keep post-edit pastes working.
- Alias edits now sync across boards so favorites and clipboard stay consistent.
- Metadata-only saves now rehydrate full items to avoid MIME loss after edits.
- Clipboard paste now falls back to plain text when MIME payloads are missing or empty.
- Alias/pin edits now update only metadata on disk, leaving MIME blobs untouched.
- Type filters now include Office shapes for editable PPT/Word objects.
- 预览 / 详情 / 检查器相关说明已统一整理，避免界面层文档出现乱码。

- `ClipboardItemPreviewDialog` now provides a larger centered preview window for rich text, plain text, images, and files; it is read-only but still allows selection and copy, can be opened from the item preview menu action or the Space key on the current supported selection, and pressing Space again closes it.
- `ClipboardItemPreviewDialog` now uses a tuned body font size and hides the text caret by disabling focus, while keeping mouse selection/copy behavior.
- `ClipboardItemPreviewDialog` now decodes Qt serialized image payloads when standard image bytes are unavailable.
- `ClipboardItemPreviewDialog` now reuses ContentClassifier helpers for HTML image source detection and image payload decoding.
- `ClipboardItemPreviewDialog` now supports image zoom with Ctrl+wheel and +/-/0 shortcuts in image previews.
- Clipboard card typography has been reduced slightly to make list items feel lighter.
- `ClipboardCardDelegate` 现在会缓存头部主色、头部图标和链接占位预览，并把单文件卡片的本地图预览读取移到后台线程，避免在 `paint` 里同步解码磁盘图片。
- `ClipboardCardDelegate` 现在把单文件卡片的系统文件图标提取移出 `paint`，改为事件循环中按队列回填，减少滚动时的同步图标提取卡顿。
- `ClipboardCardDelegate` 现在会给卡片内生成的标题、正文、页脚和占位预览文本显式指定 UI 字体族，减少 Windows 下落到 `Fixedsys`/DirectWrite fallback 时的首帧抖动。
- `ClipboardCardDelegate` 现在把运行时 pixmap 缓存预算收紧到更保守的范围，并移除了单文件图标的一层重复缓存，避免滚动优化把常驻内存顶到数百 MB。
- File-type cards now show image thumbnails when they contain a single local image file.
- File-type cards now show the single file path in the footer info line.
- Single-file paths in the footer now use middle elide to keep filenames visible.
- Footer spacing now adapts to shortcut text width to keep the path closer.
- Link card URL rows now reserve space for shortcut text.
- Multi-file cards now use a file-icon + two-line filename summary preview aligned with the legacy file thumbnail style.
- Single-file cards now keep the file icon centered even when the system icon renders smaller than the slot.
- Link preview fallback images no longer render the small caption line inside the generated preview block.
- Link previews now use OpenGraph/first-image thumbnails when available; favicon-only fallbacks render a larger badge.
- Link cards now trigger OpenGraph fetches on selection to populate missing thumbnails in delegate mode.
- New link items now start OpenGraph fetches immediately so thumbnails arrive without needing extra navigation.
- Delegate mode now uses a single reusable hover action bar to show card tools without per-item widgets.
- Hover action bar now uses a translucent painted background instead of a native acrylic child window, avoiding geometry overflow warnings and reducing scroll-time UI-thread interruptions on Windows.
- Hover action bar now anchors to the stable board host instead of the scrolling viewport, avoiding coordinate drift on very long horizontal histories.
- Card headers now use YaHei UI with a larger gap between type and time, and a slightly larger type label.
- Clipboard board model now refreshes rows when link preview metadata (thumbnail/favicon/title) changes.
- Arrow-key navigation now keeps the selected card at the edge until it needs to scroll.
- Favorites are now treated as a separate preserved board: deleting an item from Clipboard no longer affects Favorites, deleting from Favorites behaves like un-starring, and time-based history cleanup skips the Favorites board entirely.
- `MPasteWidget` currently prints clipboard-update and sound-play diagnostics so repeated copy prompts can be traced from app-level updates to actual sound playback decisions.
- `MPasteWidget` 和 `ScrollItemsWidget` 现在会输出启动、窗口 show、延迟历史加载和后台条目补全的阶段耗时日志，方便定位卡顿发生在哪一步。
- `MPasteWidget` 现在会在监控器首次观察到有效复制动作时立即播放提示音，不再等待后续 WPS settle / 抓图完成。
- `ScrollItemsWidget` 会把纯文本粘贴请求继续转发给主窗口。
- `ScrollItemsWidget` 现在支持“分页 / 连续列表”两种历史浏览模式：默认按固定 50 条做页窗口显示，只加载当前页所需的历史条目；切到连续列表模式后恢复按滚动延迟补载，主窗口只在分页模式下显示手动页码选择。
- `ScrollItemsWidget` now uses the service-layer light-item index cache for page reloads and filter switches, so pagination does not need to re-read every history file just to rebuild the visible slice.
- In paged mode, type/keyword switches now slice directly from the service-layer light-item index instead of repopulating the full board model and letting proxy filters trim it afterward, reducing rich-text category switch stalls.
- Managed visual-preview cards (image / office / rich-text snapshot) now expose a unified preview state through the board model, so the delegate renders one consistent ready/loading/unavailable state machine instead of inferring behavior separately per card type.
- Paged mode now keeps delegate-side visual caches on a much tighter budget and clears them on page/filter boundary changes, so off-page image previews do not linger as aggressively in memory.
- Switching to non-visual filters (for example plain text) now also strips visual thumbnails out of the current board model, so hidden image/rich-text previews stop retaining pixmaps even before the next page rebuild.
- `ScrollItemsWidget` no longer performs automatic on-disk deletion while loading, filtering, replacing richer duplicates, or applying retention cleanup; only explicit user delete actions should remove persisted `.mpaste` files.
- `ScrollItemsWidget` 现在会在主窗口卡片右键菜单中开放保存功能：图片导出为图片文件、富文本导出为 HTML、纯文本导出为 TXT，其他类型暂不开放保存。
- `ScrollItemsWidget` 现在支持 `Ctrl/Shift` 多选，并在右键菜单中提供批量收藏、批量取消收藏和批量删除；多选时会隐藏单卡片悬浮工具条，主窗口计数区会显示“已选/总数”。
- `ScrollItemsWidget` 现在会在搜索/类型筛选切换后重新触发可见条目的缩略图回补，避免富文本/图片结果一直停留在 loading 占位。
- `ScrollItemsWidget` 现在在窗口隐藏阶段只做 light-item 预热，不触发缩略图调度、首选中和视口刷新；这些 UI 相关工作会在首次真正显示时再补上。
- `ClipboardBoardView` 现在会在滚动/重绘期间每秒输出一次 `board-fps` 日志，包含 `fps`、`maxFrameGapMs`、`maxPaintMs` 和长帧计数，方便直接观察列表是否接近 60Hz。
- `ScrollItemsWidget` 现在按“进入/离开可见区”的差量方式管理缩略图，不再在每次滚动后按总条目数全量扫描整个模型。
- `ScrollItemsWidget` 的 loading shimmer 现在只重绘当前可见且仍缺缩略图的卡片区域，减少滚动过程中的整视口重绘。
- `ClipboardBoardModel` 现在维护 `name -> row` 索引，并在缩略图/元数据变更时只发相关 roles，降低回补完成后的查找和重绘成本。
- 富文本卡片现在统一回到截图缩略图预览，避免 `QTextBrowser` / 文字预览在卡片区域内出现排版和观感问题。
- 富文本卡片继续消费数据层给出的 `PreviewKind`，但当前策略固定为视觉缩略图，界面层不再走文字预览分支；新复制条目若首次缩略图未及时生成，会自动补做异步快照而不是长期停留在 loading。
- `ScrollItemsWidget` 现在会先快速插入轻量条目，再在后台线程补做缩略图和保存落盘，减少复制大图时卡住界面。
- `ClipboardItemDetailsDialog` 现在提供更完整的条目检查视图，可查看归一化结果与原始 MIME 数据。
- `ClipboardItemDetailsDialog` 现在锁定了检查器宽度，并让概览页长链接/长标题优先在窗口内换行，避免详情窗口被内容横向撑开。
- `ClipboardItemDetailsDialog` 现在移除了外层卡片阴影，让详情窗口里的组件视觉更干净。
- `ClipboardItemDetailsDialog` 现在整体调大了标题、字段值、标签页和编辑器字号，提升可读性。
- `ClipboardItemDetailsDialog` 现在会显示当前条目在当前列表里的序号，方便确认它是第几个条目。
- `ClipboardItemDetailsDialog` 现在会在主预览图下方额外显示横向缩略图，并在摘要里标出缩略图尺寸。
- `ClipboardItemDetailsDialog` 现在会按标签的 device pixel ratio 先缩放主预览和缩略图，减少高分屏下的发糊。
- `ClipboardItemDetailsDialog` 现在会对带缩略图的富文本条目直接显示其快照缩略图，而不是退回默认图标。
- 图片与富文本缩略图现在统一按目标卡片框做 `KeepAspectRatioByExpanding` 的居中 cover 裁切，避免长条图生成过窄的缩略图。
- `MPasteWidget` 现在会在短时间内抑制重复提示音，减少一次复制触发多次响声的问题。
- `CopySoundPlayer` 不用 Qt Multimedia：Windows 上用 `PlaySoundW` 从内存异步播放内嵌的 WAV，Linux 等系统上把它写到缓存目录，交给独立的 `pw-play`（没有则 `paplay`）进程播放；声音总走系统当前的默认输出设备。两者都没有时不响，并在日志里说明。
- `MPasteSettingsWidget` 现在会在快捷键输入框里主动记录 `Win`/`Meta` 组合键，避免 `QKeySequenceEdit` 在 Windows 下录不进 `Win+...`。
- `MPasteSettingsWidget` 现在将设置页重构为“常用设置 / 快捷与预览 / 同步与维护”三页签布局，提升操作按钮高度，并改为固定宽度 + 按内容自适应高度，避免底部空白和按钮裁切。
- `MPasteWidget` 现在会在设置窗口打开期间临时停用全局唤起热键，避免编辑快捷键时被当前热键立即抢走。
- `ScrollItemsWidget` 现在会在列表左右预留呼吸边距，并在视口边缘绘制接近主窗口淡灰玻璃底色的轻雾渐变遮罩，让横向滚动时更接近贴边淡出的效果。
- 文件类卡片现在也会像链接卡片一样隐藏底部 `infoWidget`，让缩略图区域更完整。
- `ScrollItemsWidget` 现在会在新增图片条目时按 `CardPreviewMetrics` 提供的逻辑尺寸和较高 device pixel ratio 生成横向居中缩略图，减少首个图片条目发糊。
- 链接预览图和图片卡片现在都优先占满可用高度，只在宽度超出时做左右居中裁剪。
- 卡片底部 info 条高度已压缩，减少预览被占用的垂直空间。
- 富文本/文本卡片预览现在保留少量内边距，避免内容贴边过紧。
- 列表现在按可见范围按需加载缩略图，离屏条目会释放缩略图以降低内存占用。
- 列表加载中会显示居中 loading 提示，加载完成后自动隐藏。
- 缩略图在滚动过程中按可见范围附近约 50 个条目动态加载与释放，避免全量常驻。
- 链接预览缩略图现在也会像图片/富文本一样在离屏后释放，并在重新进入可见范围时按需从磁盘恢复，减少滚动到末尾后的常驻内存。
- 图片/富文本在缩略图未就绪时显示加载占位，避免文字与图片闪烁切换。
- 设置里新增了预览缓存数量配置，可调整缩略图预取数量。

- ScrollItemsWidget now delegates persistence, deferred loading, and background item completion to ClipboardBoardService.
- ScrollItemsWidget now routes item metadata persistence, export, favorite toggles, and delete mutations through ClipboardBoardActionService instead of directly mutating model/persistence code everywhere.

- Card headers now show custom aliases above the type/time line when provided.

- ClipboardItemRenameDialog provides the themed rename prompt used by card context menus.
- ClipboardItemRenameDialog now activates the window and focuses the input on show.

- Settings expose the local history storage folder.
- Settings now expose current-category preview cache maintenance actions for repairing broken previews, rebuilding preview cache, and clearing persisted previews.

- The main window watches the local history folder for file changes and reloads history with a debounce.

- Cards can be pinned to the top via the hover bar or context menu.

- `ClipboardBoardProxyModel` now supports pagination with `setPageSize`/`setPageIndex`/`pageSize`/`pageIndex` methods.
- `ClipboardCardDelegate` cache overhaul: `cardPixmapCache` now uses a count-based `QCache` (60 entries, cost=1 each) instead of byte-size budgeting; cache key simplified to just item name, with selection border and shortcut text drawn as overlays.
- `ClipboardCardDelegate` now provides `preRenderAll()` to eagerly cache all visible cards, then release intermediate data (thumbnails, icons, favicons); separate `clearIntermediateCaches()` preserves `cardPixmapCache` across page reloads.
- `ClipboardCardDelegate` now provides `invalidateCard()` for targeted cache invalidation (e.g., after og:image fetch) and `isCardCached()` / `drawSelectionBorder()` / `drawShortcutOverlay()` query/draw helpers.
- Link cards draw the address (`CardRenderUtils::paintWebAddress`: a band in the site's colour down the left with its icon and its name sideways, beside it the site, where on it and the page, from its title or read from its path; a link with its page's picture is laid out like a picture card); the page's og:image is drawn only once the page was read (it gave a title). Reading pages is the `privacy/fetchLinkPreviews` setting, off by default; link card footer shows the URL.
- Icon shadow now rendered as a black silhouette with alpha mask; header type text uses Microsoft YaHei font; app icon enlarged to 40px (downscaled to max 64px on load).
- `ScrollItemsWidgetMV`: after `preRenderAll`, releases thumbnail/icon/favicon from model items and clears intermediate caches; pagination enforces `PAGE_SIZE` when new items arrive.
- `ScrollItemsWidgetMV`: duplicate detection now checks `boardService` index with content-based fallback when the model is not fully loaded.
- `ScrollItemsWidgetMV`: multi-select delete fix falls back to `selectedIndexes()` when `selectedRows()` returns empty.
- `ScrollItemsWidgetMV`: scroll performance improved by using `loadingPhase` only in cache key for loading cards and avoiding unnecessary page reloads.
- `MPasteSettingsWidget` now emits `historyViewModeChanged` signal.
- `MPasteWidget` now defers `primeCurrentClipboard` until board loading completes.

## Native Wayland panel behavior

- `ClipboardBoardSession` 统一保存纯文本和受支持的 HTML 正文，使用精确 MIME 版本核对并支持单步撤销，更新模型时显式刷新正文与缩略图。
- 共享会话支持后台原图旋转与翻转，以一致 PNG 替换图片载荷并复用完整原 MIME 撤销。
- 共享会话的颜色专用编辑核对完整 MIME 版本，原生颜色支持 Alpha，纯文本颜色保持六位 HEX，并沿用完整 MIME 单步撤销。旧 color-only 文件的卡片色块通过轻量颜色 hint 读取，绘制阶段保持轻量状态。

- `MPasteWidgetUI` applies X11 bypass-window-manager flags only in X11 sessions.
- `MPasteWidget` skips unsupported top-level opacity animation with the native Wayland Qt plugin, while preserving show/hide selection behavior.
- `ClipboardPasteController` synchronizes the Wayland selection before hiding the focused panel. This prevents the target window from pasting the old clipboard during focus restoration. Window-ID logging is portable across Linux and Windows.

- 主面板在支持 ext-background-effect-v1 的 Wayland 桌面上使用原生背景模糊和半透明主题底色；不支持该协议的平台保留不透明底色。

- 顶部标签按钮在实际布局尺寸变化时重新计算圆角，并留出边框余量，避免字体、缩放或布局压缩后 QSS 因半径超出按钮边界而退回直角背景。

- 快捷键编辑限制为单组组合键，并在编辑完成后注册；注册失败时显示提示并恢复原值。GNOME 会话的快捷键设置页说明桌面注册方式和扩展要求。

- File card icons use a 120 logical-pixel target at 100% item scale, centered above a separate filename area. Icon requests pass logical size and DPR separately; oversized platform bitmaps are reduced and painting is clipped to the icon slot to prevent overlap with headers and footers on HiDPI Linux desktops.

- Hover tools retain their header position. Buttons use explicit vertical centering and uniform padding-free hit areas, and all five refresh on theme changes. The child toolbar preserves Qt parent-background propagation and paints only its translucent rounded body; it must not clear the shared backing store or use top-level translucent-window flags.

- Top-level surfaces (Space preview, details, About, settings, OCR, page selector and rename) use native background blur plus a readable translucent tint when supported, with an opaque fallback otherwise. Blur regions follow each surface’s corner radius and inset. Context menus retain compact Fusion metrics; opening a context menu hides the hover toolbar.

- Preview has its own `MPaste Preview` compositor title, resets to Windows’ 980×760 logical size on opening, and only shrinks to fit a small work area. Details, OCR and the page popup also have distinct identities so the GNOME panel handler cannot stretch them across the bottom of the screen.

- Context menus use a fixed 13px normal-weight font and 28px content rows, a minimum logical width of 180px, and a padding-free icon column so native GNOME font metrics cannot stretch rows or push icons into labels. Save uses a light icon in dark mode.

- Context menus request real compositor backdrop blur through `ext-background-effect-v1` when available (GNOME 51). The blur region follows the 8px rounded corners in logical coordinates; native objects are recreated and destroyed with each Wayland surface. Menu text/icons are not blurred. Unsupported compositors get a more opaque translucent tint. Preview dialogs share the same capability-aware background treatment.

- The main panel and menus share `WindowBlurHelper::enableNativeBlur`; resize, hide/show and native-surface recreation update the rounded blur region. Panel tint is translucent only after compositor support is confirmed, leaving card/text rendering sharp.

- HoverActionBar blurs a padded snapshot of the sibling card viewport using QGraphicsBlurEffect, clips it to its own rounded shape and then paints the tint/buttons. The snapshot never includes the toolbar itself; refreshes are bounded during mouse movement. Desktop/compositor blur alone cannot blur content inside the same Qt surface.
- `OnboardingDialog.*`：首次启动引导，约一分钟：欢迎 →（仅 GNOME Wayland 且扩展未启用时）启用扩展 → 全局快捷键（真按一次，键帽亮起打勾；在这里选“底部面板 / 光标旁堆栈”、跳到设置改快捷键）→ 练习区（四张虚构卡片：方向键、Enter、按住 Alt 看编号、Alt+2）→ 找到它（打字搜索、空格预览、Tab 收藏、右键）→ 最后确认（开机自启、隐私、图片文字识别的状态与安装命令）。随时可跳过；跳过或完成都写入 `main/onboardingVersion`。引导打开时全局快捷键交给它（`MPasteWidget::consumeHotkeyForOnboarding()`），不弹面板。设置 → 关于 →“重看新手引导”可再打开；`MPasteSettingsWidget::showPage()` 按页打开设置。

当前设置页按通用、快捷键、存储、隐私、文字识别和关于分组。隐私页管理敏感内容与应用排除，文字识别页管理本机或远程 OCR，存储页管理历史目录与保留策略。旧版写作配置键的兼容行为见 [utils 说明](../utils/README.md)。

## P13d1 历史保留设置

`LayoutMode::Embedded` 维持 Widgets 设置页原来的横排布局。Quick 独立窗口选用 `LayoutMode::Standalone`，将时长标签、数值和单位、策略说明、保存反馈与保存按钮分行。两种布局使用相同的校验、保存和确认路径。

`HistoryRetentionSettingsWidget` 是 Widgets 与 Quick 共用内容，提供 1..9999 的日/周/日历月/日历年以及永久，独立草稿、明确保存、缩短确认、原地错误重试和保存成功反馈。确认归属设置窗口，取消保留草稿，确认期间运行策略变化须重新比较并按需再次确认。Widgets 设置页嵌入此内容，关闭再开初始化草稿。窗口系统最小化与恢复产生的 spontaneous hide/show 保留当前草稿和已有确认，普通关闭继续取消确认。父页的通用保存及程序性刷新均不提交保留草稿，也不触发历史重载。

P04n 恢复 Widgets 大预览头部五个动作的 `TabFocus`，关闭自动默认按钮，并在动作和关闭按钮的原外尺寸内使用 2 DIP `#5B8DEF` 焦点轮廓。显示后焦点落回对话框，初始 Space 关闭，Tab 到动作后 Space 单次激活，Enter 沿用预览粘贴入口。

P04q 的链接正文标题、参数名和参数值采用局部 `WrappingLinkLabel`。外层保留 QLabel 的原文和样式身份，内层无焦点 QTextBrowser 通过 `WrapAtWordBoundaryOrAnywhere` 展示可选择的完整纯文本。高度随实际宽度计算，额外正文通过现有外层滚动区访问。参数列首选宽度上限为 176 DIP，浅深色正文显式沿用父标签的主题颜色和字体。长内容不新增 tooltip，复制信号继续使用原始数据。
P14m 在大预览 reject、close 与显式 hide 时推进请求代次并清除待首显状态。尚未显示时 QWidget 指针的 hide 同样失效请求，旧后台结果、400 ms fallback 和两处 0 ms 图片适配均受请求代次保护。关闭后可继续 showItem，show 事件同步关闭或换项后也会中止原请求的激活流程。
