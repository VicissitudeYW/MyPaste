# Qt Quick适配与宿主

面板使用固定的 Basic 样式。`PanelMotion.Hint` 直接使用独立的 Basic `ToolTip`，避免 Qt 6.11.2 在初始化调色板时为附加式提示动态导入 `QtQuick.Controls`。验证发布包时清除开发机的 QML 搜索路径，同时检查启动日志和实际悬停行为。

搜索结果的 `Ctrl+G` 和“前往来源看板”调用 `showSearchResultInBoard`。宿主验证看板与条目仍有效后清除条件，界面在布局更新后按双键定位并恢复卡片焦点。仅在面板内响应，不注册系统快捷键。独立文本预览使用现有正文和工作区计算高度，避免长文的首选高度撑大原生窗口。

程序化定位到视口外条目时先由 `ListView.positionViewAtIndex(..., ListView.Contain)` 和布局测量确定真实 `contentX` 终点，再只驱动横向列表过渡，不按卡片宽度估算距离。Ctrl+G、搜索回车和 Shift 范围延伸保留目标双键；普通箭头选择即时到位。人工滚动、拖动、键盘输入或关闭交互动效可中止/接管定位。

`QuickClipboardPreferences.cpp` 管理剪贴板选项、热键注册和状态显示。`PanelClipboardSettings.qml` 提供“清除历史记录”入口；二次确认后仅对未固定、未收藏的历史调用 checked 删除，历史或收藏索引未就绪、有保存任务或无法确认收藏状态时拒绝操作，并回报实际成功/失败数。自定义 Pinboard 不参与清理。`QuickPanelHost` 按有效看板 ID 和本地 ISO 日期驱动搜索，指定看板和全部看板互斥。`QuickExpandedPreview` 与 `QuickLinkActions` 共用单条 HTTP(S) 链接校验，多网址条目保留完整正文。打开网页仅通过显式操作调用系统浏览器。

`QuickNativeDrag` 为图片创建带标记的独立 PNG，并与原图 MIME 一起提供；`pasteImageAsFile` / `copyImageAsFile` 复用同一临时 PNG 导出与 24h 自动清理机制，供图片右键菜单按独立文件粘贴或复制。取消时回收本次导出，成功时留给接收方读取。启动及运行期间每小时清理满 24 小时且标记匹配的导出。浮窗可在主面板隐藏时发起拖动，接收方确认复制才消费队列条目。

Quick 托盘的“面板动效”子菜单可直接切换关闭、淡入淡出、轻滑、缩放，也可打开“动效设置…”。面板内按 `Ctrl+,` 或右击看板可进入同一设置，调整时长（120、180、260 ms）及控件交互动效，默认淡入淡出 180 ms、交互开启。宿主只在偏好写入成功后通知界面。系统减少动态效果、高对比、软件渲染或关闭模式下不等待动画。普通收起由 QML 完成回调关闭原生窗口，另设绑定展示代次的时长加 80 ms 超时兜底。重新唤起会反向续播，发布粘贴时立即隐藏。工具栏、筛选、编辑、预览、菜单与空状态共享 `PanelMotion.qml` 的中断式反馈。

托盘菜单关闭时，Quick 重新排队检查当前失焦状态，避免菜单打开期间被跳过的收起请求永久丢失。测试构建可在禁用系统剪贴板的隔离 profile 中通过 `MPASTE_TEST_ENABLE_QUICK_TRAY=1` 创建 Quick 托盘菜单，不注册应用级热键、不启动窗口跟踪，也不执行拖拽导出清理。系统托盘图标和菜单的自动化不等同于 Explorer 真实右键命中、物理悬停或桌面目视验收。

P04ar 为卡片菜单和加入看板子菜单启用线图标与对齐的操作名列；P04as 已交付 F2、Ctrl+E、Ctrl+Z 菜单快捷键及 Space 激活当前项，动作均按捕获条目身份派发并恢复编辑器焦点，见[快捷键交接](../docs/verification/p04as-menu-shortcuts-handoff.md)。看板菜单保留原布局。隔离宿主的 `quickItemMenuKeepsIconAndLabelColumns` 读取独立 Popup.Window 抓帧，核对图标、文本、宽度、箭头留位、浅深主题状态及每行图标的实际绘制像素；已完成的 P04ar 证据见[菜单列记录](../docs/verification/p04ar-card-menu-columns.md)。

卡头优先用条目采集时保存的来源图标。Windows 宿主首次初始化时，从系统目录的 `notepad.exe` 读取真实图标，作为所有无可用来源图标的文本和富文本卡的显示替代。全透明的来源图不会占用图标位；替代图不进入历史、原始 MIME 或来源名称。

P04at 起，Windows Quick 常规路径只显示圆角 QML 面板，不创建独立 Acrylic 背景 HWND；用户已决定暂停当前 DWM 材质路线。普通浅色表面仍保留原有暖色 alpha，其他平台保留 QML 外侧投影。普通浅色面板的透色与投影历史对照见 [P03n 材质记录](../docs/verification/p03n-panel-material.md)。

P04ad 关闭 Quick 内容窗的 DWM 扩展帧，让 QML 负责面板外沿；P04ak 曾把 Acrylic 移到独立、无 owner、不可激活且非 layered 的原生窗（现位于 `QuickPanelAcrylicBackdrop.*`），并按 Quick HWND 的实际矩形和 GetWindowRgn 复制裁剪。P04at 后，此材质窗仅在测试构建、隔离 profile 和显式 `MPASTE_TEST_ENABLE_QUICK_ACRYLIC=1` 下供历史诊断使用，常规 Quick 不创建该窗；区域契约仍用于验证圆角 QML 表面。横向滚动条通过 attached property 继续同步真实 ListView 状态，但置于卡片下方的独立底栏，卡片视口固定预留 12 DIP。

P04am 增加仅供测试构建使用的探针：显式启用 Acrylic 诊断后，在 Accent 初始化后重新提交已复制的原生区域。它只在隔离测试 profile 中由 `MPASTE_TEST_ENABLE_QUICK_ACRYLIC=1` 与 `MPASTE_TEST_REAPPLY_QUICK_ACRYLIC_REGION=1` 共同启用；桌面对照入口为 `tools/windows/preview-panel-material.ps1 -ShowNative -ReapplyRegionAfterAcrylic`。

P04an 增加仅供隔离预览的 DWM System Acrylic 对照：`-SystemBackdrop` 使用 `DWMWA_SYSTEMBACKDROP_TYPE=DWMSBT_TRANSIENTWINDOW`，先关闭同一 HWND 上的 Accent，且只在测试构建、测试 profile、系统剪贴板关闭并显式设置 `MPASTE_TEST_ENABLE_QUICK_ACRYLIC=1` 与 `MPASTE_TEST_QUICK_SYSTEM_BACKDROP=1` 时启用。此入口用于历史诊断，不代表已修复；常规 Quick 不使用材质窗。

P04ao 增加保留背景 HWND 的无材质诊断对照：`-NoBackdrop` 保持同一几何、HRGN、层级和捕获设置，只关闭 Accent/System Acrylic 后继续显示窗口。它仅在测试构建、测试 profile、系统剪贴板关闭并显式设置 `MPASTE_TEST_ENABLE_QUICK_ACRYLIC=1` 与 `MPASTE_TEST_QUICK_NO_BACKDROP=1` 时启用，用于历史窗口路径诊断；不改变常规 Quick 路径。

P04af 将普通浅色常规布局的主面板 QML 前景色不透明度从约 72% 降至约 62%，保持暖色 RGB、边框和原有主题门控；这些 QML token 仍用于当前无 Acrylic 的常规 Quick 表面。P04ax 让普通浅色、非 Compact 的新建与普通文本编辑正文共用富文本编辑的暖白正文区和浅暖边线，深色、Compact、重命名与高对比回退到通用卡片表面。离屏结果只能核对 QML token，不能证明桌面上的真实背景材质效果。

图片的 `displayDetail` 返回条目上已知的原始宽高，如 `1672 × 941`。尺寸未知时返回空串；查询这个展示角色不会打开历史文件或解码原图。展开查看仍使用独立的原图加载入口。

卡头展示采集时随条目保存的应用图标。Windows 采集与 P03r 的不可见来源窗口样例共用 `PlatformRelated::getWindowIcon`，Quick 继续从现有模型和图片 provider 读取，不在滚动或重绘时查询外部应用。

P03u 让 Windows 来源采集在 `WM_GETICON` 大/小图标、窗口类大/小图标和 EXE 资源之间比较实际像素面积，优先保留清晰的候选。卡头 `Image.sourceSize` 按 `Screen.devicePixelRatio` 请求物理像素，`LocalSaver` 历史加载最多保留 256×256 图标；图片 provider 继续限制单请求 4096 像素，Quick 图像缓存仍为 16 MiB/512 项。离屏 DPR 契约验证请求像素，不代表所有第三方应用都提供高分辨率源图。

P03x 从 Windows EXE 的 RT_GROUP_ICON 资源读取原生最大帧，无法读取时回退到现有系统图标提取。历史 64px 及以下图标只在与记事本、Edge、当前运行 Codex 或 DeepSeek Harness 的本机候选 EXE 资源低分辨率帧逐像素相同时，才在 Quick 显示缓存中换用该 EXE 中最大的原生图标帧；不会按来源名称推测，也不回写历史。MyDockFinder 的 256px Shell 缓存是实现参考，不代表 MyPaste 候选帧达到相同尺寸；候选在面板初始化时一次准备，卡片滚动不扫描进程或读应用文件。

P04ah 将 Windows Quick 窗口区域裁成 `panelSurface` 的圆角形状；P04ai 让 panelSurface 与宿主窗口共用同一圆角边界，消除两者间形成直角背景框的外围留边。Windows 不再绘制被原生裁切掉的面板外阴影；窗口大小及显示器改变后重算区域。原生系统区域会同步影响圆角外区域的鼠标命中；离屏契约只核对 Qt 形状，真实 DWM 材质需另作桌面目视。

P03v/P03z 只在 Quick 显示缓存中从来源应用图标提取一个强调色，并通过 `iconAccentColor` 只读角色交给卡片。普通非紧凑、非高对比、非颜色卡片直接使用实际就绪图标的主题色作为卡头色，卡头文本按最终底色选择黑或白。记事本替代图的 PNG 与主题色由同一图像一次准备、共同缓存，经宿主和 Main 透传；真实图就绪时不会误用替代图颜色。无有效图标色时保留原来源/类型颜色，高对比、紧凑和真实颜色卡继续走原路径。该展示角色加入纯展示通知白名单，不触碰来源 MIME、持久化图标或原始剪贴板内容。P03y 让真实图标和记事本回退保留透明像素，不在图标后绘制卡片底色。

P03m 由 Main 显式提供 `compactLayout`，与 `regularLayout` 分别传入 PanelTokens；高 320–359 DIP 且筛选展开的压缩普通布局不会被误判成 Compact。普通浅深共享普通几何，正文/链接使用 15 px、正文固定 19 px 行高；Compact 保持原几何并使用 16 px、正文固定 20 px 行高。P03aa 起正文与链接统一沿用宿主解析的苹方优先字体，避免单独强制 Segoe UI 触发中文衬线回退；短卡、高对比和普通浅色 P03p 外描边门控继续独立。

宿主类型契约使用固定时钟、局部字体注册、真实布局刷新和稳定首卡选择，分别保存四模式 PNG 与几何/字体 JSON。默认运行检查新目标，只有专用 baseline 环境变量允许捕获旧值。原始 MIME、字符计数、六类型媒体和完整 Fit 断言继续执行，观察器首轮隐藏标题误取限制及实际命令见 [P03m报告](../docs/verification/p03m-compact-dark-style.md)。

P03l 只调整普通浅色展示 tokens、卡头比例、正文与链接字阶及同来源参考色。Main 以根高度至少 320 DIP 且未压缩内容为 regularLayout，PanelTokens 再排除深色和高对比。上/下留白、纵向分组距和水平卡距独立；Compact、深色、高对比沿用原尺寸。原始 MIME、稳定 ID、懒加载、图片完整 Fit 及宿主 360 DIP 首选高度不变。固定 1720×368 合成夹具记录字体、DPR、实际几何及各输入的单一等比尺度，见 [P03l报告](../docs/verification/p03l-light-reference-alignment.md)。

P03p 将普通浅色选中卡片的内容裁切留在 `cardSurface`，外描边由列表外层的 `clipListViewport` 提供 2 DIP 安全带并最终裁切。ListView 保留原尺寸、直接卡片 delegate、attached scrollbar 和稳定身份键盘选择入口。精确宿主契约按 `atXBeginning` / `atXEnd` 与实际 `originX` 检查滚动端点，同时比较完整外描边和经过全部裁切祖先后的可见矩形；末尾导航通过正常选择入口同步 lead。正常 Quick Debug 构建及精确宿主 3/0/0、两组相邻 8/0/0 与 9/0/0 已通过；布局稳定、告警分类、原始失败与原生边界见 [P03p报告](../docs/verification/p03p-light-selection-outline.md)。

P03k 在原角色末尾追加只读 characterCount，复用 ClipboardItem.normalizedTextLength()，沿既有 UTF-16 长度语义提供全文计数。轻量及压缩条目读取该长度不会加载原始 MIME。卡片沿现有缓存展示富文本缩略图，主面板减少留白并以列表可用高度确定卡片尺寸。

P04z 的 QuickPanelHost 通过只读 availableWorkArea 提供当前屏幕全局工作区，换屏或可用几何变化时发送 workAreaChanged。Main 减去根窗口位置得到父项局部工作区，并按稳定来源和条目身份定位卡片锚点。独立正文和预览沿用原编辑、版本和原图加载入口，面板隐藏同时关闭它们。

P04ac 的非 Compact 普通浅色富文本编辑仅使用独立暖色外壳和暖白正文 token，箭头与外壳共色；格式按钮无常驻底色，悬停、按下和焦点状态以圆形反馈显示。普通正文、预览、深色、Compact 与高对比维持现有浮层样式，验证见[整体气泡记录](../docs/verification/p04ac-rich-text-editor-bubble.md)。

P04aq 将 `PanelItemEditor` 顶部 `RowLayout` 约束为固定高度：常规 32 DIP、Compact 28 DIP，避免头栏随对话框扩张而压低正文。剩余垂直空间由 `PanelScrollView` 使用；组件焦点测试断言工具栏尺寸、映射到气泡背景的正文起点及滚动区高度。浅深主题与短窗宿主帧见[头栏几何记录](../docs/verification/p04aq-rich-text-editor-header.md)。

P04ay 在普通浅色布局中统一新建、纯文本和富文本正文的背景、选区及插入光标。编辑器切换深色、高对比或 Compact 布局时恢复调色板选区和默认光标，切换主题保留草稿。取色与隔离组件测试见[正文选区记录](../docs/verification/p04ay-editor-selection.md)。

P03j 的普通卡片采用来源应用彩色双行头部，Compact 采用单行头部。Main 的普通工具栏、留白、半透明表面和随卡高增长的卡宽由 `PanelTokens` 提供。卡宽上限为 320 DIP，根高度低于 320 DIP 使用 Compact，极矮布局以 240 DIP 为阈值，筛选展开且高度低于 360 DIP 时同样压缩留白以保留正文。卡片媒体继续消费现有只读展示角色、缓存 URL 和稳定条目身份，完整图片使用自然比例 Fit 与纵向内容滚动。正常入口的整屏浅深及短窗结果见 [P03j 对照报告](../docs/verification/p03j-paste-panel-and-cards.md)。

P07k 在共享看板表单的颜色 Button 上设置 `autoExclusive: true`，同一 `Row` 下的按钮互斥，重复键盘或鼠标激活当前色维持其 `checked`。颜色显示绑定 `selectedColor`，`onClicked` 更新该值，创建与编辑保存消费此色值。

P04y 的看板新建与编辑表单在 QML 背景内使用 `boardColorKeyboardFocusRing:<index>` 呈现已选颜色的键盘焦点，条件为 `checked && visualFocus`。轮廓采用 4 DIP 内缩、1 DIP 描边和选中点已有的 `#15151b`，颜色数据与选择通过 `boardPalette`、`selectedColor` 和既有 `onClicked` 绑定。内圈尺寸由 24×24 DIP 背景内锚点计算。

P10h 的 `editItemText` 新增四参数版本入口，严格校验完整 SHA-256 的十六进制表示并传给共享 session。三参数即时编辑入口继续可用。普通文本详情返回打开版本，QML 保存时携带该版本，失败状态继续由既有 `status` 提供。

P04w 在 `PanelItemEditor` 正文使用 `KeyNavigation.BeforeItem`，让 Tab 与反向 Tab 在文本框默认处理前转向取消和保存按钮。新建、纯文本及富文本编辑共用该正文控件，普通 Return 换行，Ctrl+Enter 通过编辑器的现有提交入口派发。

P06f 复用宿主的安全 `selectionEntries()` 双键快照，为 `showSearchResultInBoard` 和 `showSearchResultInHistory` 返回的行捕获目标身份。QML 延后定位前按最新快照找行，成功后保留稳定 lead，删除目标或后续用户操作使旧请求失效。来源解析与历史指纹核对继续由宿主负责。

P03f 的只读 `contrastPalette` 在 Windows 高对比启用时提供 `active`、`window`、`windowText`、`highlight` 与 `highlightedText`，颜色取自 `SPI_GETHIGHCONTRAST` 和对应的 `GetSysColor` 系统色。未启用、偏好读取失败或非 Windows 平台返回空 map。系统应用调色板事件及 Qt 6.10 起的高对比偏好信号触发既有 `appearanceChanged`，每次 `showPanel()` 继续刷新外观，使较早 Qt 版本也能在重显时读取当前状态。Qt 6.10 之前的构建通过编译保护跳过 `QAccessibilityHints`。QML 使用这些颜色提供不透明的文字底色，窗口材质沿用现有路径。宿主只读取系统设置。

P14h 的卡片 `previewText` 与 `DisplayRole` 使用最多 512 个 UTF-16 代码单元的内存摘要，颜色回退读取最多 128 个代码单元。链接域名解析与展开预览继续读取完整规范化正文。

P05h 的展示层选择修剪在空模型恢复为非空时补回有效当前行。已有有效 lead 或 current 时继续保持，模型通知仍由现有安全 selectionEntries 快照驱动。

P07h 的单条加入看板通过 session 的 checked 复制接口提交。发起时显示中性处理中状态，实际保存成功后显示成功，失败保留旧模型并可重试。完整索引未就绪时提示稍后重试，同内容在途请求复用预留并反馈处理中。每次状态命令推进代次，旧回调同时核对宿主、目标 session 与代次后才更新提示。新创建看板注册模型后启动正常异步载入，使完整索引能够就绪。

P07j 的单条入口使用来源会话条目绑定原路径的 MIME 懒加载器。原载荷读取失败或为空时显示现有错误并返回 false，后续 checked 复制只接收有效来源正文。缺失源与其他内建看板同名条目的定向回归复用 P07i 夹具。

P07i 的 `addItemsToBoard(entries,targetBoardId)` 按传入顺序消费完整来源看板 ID 与条目 ID 快照，相同双键只处理一次，每个身份重新解析当前活动来源。批量入口支持文本、链接、富文本和文件，非法目标或目标索引未就绪时整体拒绝。返回值是本批 `Started` 数，实际保存结果在全部已启动请求完成后统一反馈。跳过数包含目标已有内容、正在处理的同内容请求及目标自身的有效条目，批次内不同身份的同内容也沿用 session 预留计为跳过。原始 MIME 使用条目绑定原路径的懒加载器，原载荷读取失败计为失败并继续处理其余项。新条目按当前异步完成时的既有插入行为呈现。整批使用同一状态代次，晚到回调核对宿主、目标 session 和 application 中的目标映射。

P04i 的颜色卡键盘焦点内圈使用已有合成底色对应的黑白前景，普通卡片使用主题文字色。稳定定位名 `cardKeyboardFocusRing` 供既有色块可读性契约核对正常列表焦点及实际帧。

P04h 的相对时间由 Main 的共享 `displayTimeMs` 驱动，各卡片使用模型的 `copiedAt` 计算显示。单个 `cardTimeClock` 在窗口可见且宿主 `presentationVisible` 为真时每分钟更新，每次开始运行立即刷新，隐藏时停止。显示时钟由 QML 展示层持有。

P04g 的主面板状态同时保存文本与 `StatusTone`。成功完成加入看板、撤销、Paste Stack 入队或复制、图片处理和文件保存时使用 `Success`，图片处理中与重复加入看板使用 `Info`，其余非空调用默认 `Error`。空文本统一复位为 `Info`，文本或语义变化均发送 `statusChanged`。C++ 可读取 `statusTone()`，QML 通过只读 `statusIsError` 选择已有错误色或中性色。

P04s 建立的自然比例图片与滚动预览路径由 P03j 沿用。普通模式将来源配色卡头放在图片上方，Compact 使用固定单行头部，来源图标跟随真实缓存状态切换。高对比配色使用系统卡底与文字色。此前 8 DIP 留边、叠层背板与固定来源页脚的历史布局见 [P04s报告](../docs/verification/p04s-photo-card-composition.md)。

P04c 让卡片来源图标按 provider 实际加载状态切换。非 `Ready` 状态使用既有通用图标，真实缓存与失效 token 的浅深主题回归见 [P04c](../docs/verification/p04c-source-icon-fallback.md)。

P04b 的卡片图片使用 `PreserveAspectFit` 展示缓存缩略图，遵循 `CardPreviewMetrics.h` 的完整展示约定。长图缩略图已带透明留边，P04s 中就绪图片槽的自然高度由缓存宽高比计算，原完整展示验证见 [P04b](../docs/verification/p04b-picture-thumbnail-fit.md)。

2026-12-06 移除 P18 条目快照菜单与托盘共享入口；当前 Quick 保留编辑、OCR、预览、链接操作和 Paste Stack 命令。旧本地服务实现仅在历史验证文档中保留记录。

仅MPASTE_ENABLE_QUICK_UI=ON编译；Widgets默认。Quick直接建立sessions/application/QQmlApplicationEngine，不构造隐藏MPasteWidget。

- ClipboardQuickModel：只读QAbstractListModel，转发插入/删除/移动/重置与显示通知；没有可通向原始model的sourceModel属性。提供稳定ID、512字符预览/标题/别名、类型、来源、时间、状态、颜色和图片URL，不返回ClipboardItem、MIME或QPixmap。P02c增加displayDetail（最多256字符的文件名或HTTP(S)域名）与fileCount，来源是已有轻元数据；不暴露链接账号/路径/查询、不触发MIME加载。颜色可从已有规范化文本还原。
- ClipboardImageProvider：独立共享QImage cache，GUI线程准备快照，请求线程只读加锁缓存。默认同时约束16MiB像素和512项，LRU淘汰，同key更新后旧token失效，sourceSize超过4096拒绝。缩略图经既有后台service。
- QuickPanelHost：窗口/选择/托盘与稳定ID命令，显示前固定目标；Windows 上由当前前台 Quick 面板主动关闭时，确认保存的 HWND/PID/TID 未变化后恢复唤起前窗口；失焦隐藏不抢焦点，发布成功继续由共同粘贴控制器处理恢复与发送。发布确认才隐藏/调用共同粘贴控制器/重排，失败保留面板，隐藏/切板块/搜索/销毁取消等待。日常桌面集成下，失焦延时隐藏只适用于当前显示周期已实际激活的面板；尚未获得前台激活的启动显示继续留在屏幕上，旧周期的延时回调不能关闭新唤起面板。该判定集中在QuickPanelVisibilityPolicy并有纯策略契约。P02b接口navigationBoards只含boardId/title/kind/color：Clipboard、Stared使用既有常量、颜色及中文显示名，未知ID原样显示为普通板块，命令始终保留原ID。
- QuickPanelPresentation：仅几何/字体纯策略。以Qt DIP计算16边距、360首选高度并约束小工作区，支持负坐标且不再限制1280宽；字体优先实际可用的PingFang SC/苹方-简等，缺失时采用已安装回退。QuickPanelHost只向自身QML暴露uiFontFamily，不全局改Widgets字体。
- Quick QML 主窗口将继承字重设为 Medium，使用已选中的本机苹方系列时提高常驻文字厚度；不内嵌字体，Widgets 全局字体保持不变。卡片正文仍按各自排版选择字体和链接字重。

Quick 面板支持拖动上缘调整高度，底边锚定当前显示器工作区。宿主在本次运行内保留首选高度，并在较矮的工作区裁剪显示高度。低于 240 DIP 时使用紧凑布局，筛选展开且低于 360 DIP 时继续压缩内容留白。P03c 的 QML 握柄在顶部留白内悬停揭示，绘制位置与完整上缘命中区分别计算，正常及紧凑模式都受表面边界约束。

P05f 的 `QuickPanelHost.selectionEntries()` 按当前展示代理行序一次返回含 `boardId`、`itemId`、`contentType` 与 `alias` 的轻量列表，使用已有 ResultBoardIdRole、ItemIdRole、TypeRole 和 AliasRole。alias 由模型轻元信息截断到 512 字符，供 P05g 重命名初值读取。该列表供范围选择、列表全选和模型变化后的身份修剪使用，选择域覆盖当前模型内视口外的行。QML 以来源看板和稳定条目 ID 保存锚点与 lead，Text、Link、RichText、File 可进入显式多选，消费继续沿用 pasteItems 与 pasteSearchResults。新增选择输入检查面板显示、列表焦点、弹层、搜索预编辑与查询同步状态。两组定向契约及执行边界由 tests/quick/README.md 和主流程切片报告登记。

P05g 的列表 F2、Ctrl+E 和 Ctrl+Z 复用既有重命名、正文编辑和单步 MIME 撤销。精确修饰符、自动重复、焦点、展示、弹层、预编辑、查询同步和显式多选门禁由 Main 的键盘入口与延后回调共同核对。目标始终捕获来源看板与稳定条目 ID，回调在当前展示快照重新定位后读取 alias 或执行原命令。正文保留 Text、Link、RichText、Color 菜单能力规则，图片撤销继续受来源看板图片处理忙状态限制。共享菜单派发保留实际命中目标和原焦点，延后执行时核对面板展示与其他冲突弹层。

P02a使用无边框透明Tool窗口，唤起仍按原有光标屏幕选择并在显示前固定外部目标；显示后的单次几何校正、当前窗口屏幕/工作区变化不重新捕获目标。QML基础参数见PanelTokens，小工作区的卡片内容可纵向滚动。P02b完成轻量搜索、胶囊导航和收起图标，268×168搜索展开后的导航滚轮、点击与正反Tab/Space契约已通过；显示名称/提示按纯文本，命令ID不变。实现和验证边界见[P02b](../docs/verification/p02b-toolbar-navigation.md)。类型卡片归P02c。原生字体探针与离屏布局证据分开，见[P02a](../docs/verification/p02a-panel-typography.md)。

ClipboardCard按`sourceApp`稳定识别“微信”“WeChat”和“Weixin”，同名应用即使图标不同也使用相同的主题化品牌绿底色与高对比文字。未知来源保留内容类型颜色，颜色卡保留剪贴板真实色值；深浅主题截图和对比契约见[P02f6](../docs/verification/p02f6-source-brand-color.md)。

P02g面板普通显示/隐藏共享同一组透明度与位移状态，收起中再次唤起会反向恢复；收起一开始即停止采集该面板交互与等待中的发布。发布成功仍即时隐藏并恢复目标。卡片选中边框宽度和悬停遮罩使用同一动效偏好。QuickHost在显示和应用重新激活时刷新Windows客户区动画设置，关闭动画时状态即时完成。离屏契约不代表原生桌面关键帧通过，详见[P02g验证](../docs/verification/p02g-motion.md)。

P14d 将现有 motionEnabled 从 Main/PanelTokens 传到卡片、主列表、展开预览、文本/颜色编辑、OCR 结果滚动区，以及三个筛选下拉的滚动指示器。共享 PanelScrollBar 与 PanelScrollIndicator 继承 Basic 外观和交互，通过独立动画组保留 450 ms 暂停与 200 ms 淡出，并在偏好关闭时立即停止和重算终态。PanelScrollView 沿用 Basic 滚动条几何及活动联动。定向契约名称和覆盖范围见 tests/quick/README.md，运行结果由本切片统一验证记录提供。

主卡片过渡在 ListView 的实际布局槽位上增加 18 DIP 显示偏移，重排按 `ViewTransition.destination` 计算相对偏移。完全离屏的缓存卡片在索引变化时清除旧过渡，滚回时恢复布局位置和不透明状态。关闭交互动效或面板动效会同步关闭委托的显示过渡，保留滚动原点。此时移除中的委托立即透明且不可交互，浮动 Stack 立即完成进退场。浮窗仍不接收焦点，隐藏保留队列，关闭清空队列。合成回归见 `tests/quick/tst_mainMotion.qml` 和 `tests/quick/tst_floatingStackMotion.qml`。

Ctrl+G、搜索栏回车与 Shift 范围选择的视口外目标会按稳定 `boardId + itemId` 重新解析，并由 ListView 测量 Contain 终点后平滑滚动；只动画实际 `contentX`，不按卡宽推算远跳。模型插入、删除、移动、reset 或 layout 更新会重算活动目标，目标删除时取消。鼠标/触屏按下和拖动、水平或垂直滚轮、水平滚动条按下会停止旧定位；左右键开启新选择时取消旧动画并即时到位。关闭面板或交互动效会立即完成当前目标定位；ListView 不再隐式跟随 current item，确保滚动由定位过渡单独控制。

P02f2恢复搜索、导航和收起控件作为一个居中组合，导航名称使用自然宽度；名称无法全部落入窄视口时仍可横向滚动并自动揭示选中项/焦点项。底部状态栏仅在存在实际状态或错误信息时显示，不再提供左下角快捷键说明。截图与隔离回归见[P02f2验证](../docs/verification/p02f2-toolbar-centered-labels.md)。

engine拥有provider；模型/provider共享缓存状态，不持有易悬空的provider指针。请求线程不读盘/懒MIME/QPixmap。淘汰图片可在显示时重新准备，URL不含正文/路径。Windows非部署Quick构建生成build-local qt.conf，部署开启时windeployqt扫描qml，包实测留P15。当前搜索限载入预览，P02a–d承接P03/P04视觉范围而不自动勾选整片。见[工具](../tools/windows/README.md)及[验证](../docs/verification/p02-qml-adapter.md)。

P02d新增searchQuery/loading通知、设置/系统色系变更刷新，装载仅转发现有pending/index/deferred信号，不轮询或改I/O。Windows客户区动画偏好只读，显示时刷新；不修改系统设置。搜索/切组清理过期错误，仍走原取消生命周期。

P07a的QML创建入口使用QuickPanelHost.createBoard(title,color)的布尔结果控制表单关闭；boardPalette提供八色，navigationBoards通知成功创建后的动态导航，选择始终使用稳定UUID。保存失败的panel.status显示在模态表单内，输入保持可重试；打开时仅禁用QML根Escape隐藏快捷键，宿主Alt+V/失焦与粘贴路由保持既有行为。自定义空板显示后续归类提示，不借用历史或收藏内容。

P07a把最右侧收起按钮替换为创建加号；Escape、Alt+V和现有失焦路径继续负责关闭面板。导航缓存覆盖最后测得的完整内容宽度，使裁切视口外的看板也能参与Tab导航并滚入视口。

P07b只允许用规范形式的小写、无花括号 UUID 更新已登记的自定义看板。宿主复制元数据列表并调用 `QuickBoardMetadataStore::save`，后者经 `QSaveFile` 校验后提交文件；成功后才替换内存列表并发出 `navigationBoardsChanged`。失败不发布候选状态，当前板块会话、选择及 UUID 保持不变。内建板块和非规范/未知 ID 均不能编辑，详见[P07b验证](../docs/verification/p07b-edit-pinboard.md)。

P07c在 Quick 元数据中读取旧版 v1、写入带 `archived` 的 v2。归档看板从普通导航隐藏并在创建对话框的归档列表中保留标题、颜色与 UUID；归档当前看板后回到 Clipboard（不可用时回退到首个内建板块）。恢复保留原会话和条目文件，不主动切换当前板块。归档与恢复仅在原子保存成功后发布状态，失败时保留旧元数据和内存状态。验证边界见[P07c](../docs/verification/p07c-archive-pinboards.md)。

P07d为自定义活动看板右键菜单增加上移/下移，按元数据数组中相邻活动板块调整位置并保留归档项位置。边界、非法方向/ID与原子保存失败不会改变导航、选择、会话或条目；真实菜单契约和验证状态见[P07d](../docs/verification/p07d-order-pinboards.md)。

P07e 从 Quick 卡片右键菜单把当前条目复制到活动自定义看板的 UUID 目录，P07h 将提交接入 `ClipboardBoardSession::copyItemAsync`，按实际 `.mpaste` 保存结果更新模型并按内容指纹去重。已归类条目跳过 Clipboard 历史过期清理。来源、目标与归档边界及早期验证见 [P07e](../docs/verification/p07e-add-items-to-pinboards.md)。

P07f允许把卡片拖到PanelToolbar中的活动自定义看板，以复制语义添加条目并保留来源。拖放复用QuickPanelHost.addItemToBoard与现有持久化路径，内建、归档和来源板块不接受投放；验证状态见[P07f](../docs/verification/p07f-drag-cards-to-pinboards.md)。

P07g在当前活动自定义看板中拖动卡片可按目标卡片中线前后排序，并调用QuickPanelHost.moveItemWithinBoard。Quick看板元数据v3按稳定条目ID保存排序，读取v1/v2时保留默认顺序；提交失败时模型顺序不变。历史与收藏板不启用该排序入口，工具栏跨看板仍按P07f语义复制条目。离屏验证见[P07g](../docs/verification/p07g-reorder-pinboard-items.md)。

P08a通过Ctrl+点击选择多条文本、链接或富文本卡片，按当前看板顺序以空行连接为纯文本并直接粘贴。P08b增加本地文件卡片多选，按展示顺序合并为一次原生文件列表，重复选择和文件URL只保留首次出现的位置。混合类型、无效或缺失条目会整体拒绝，并提示使用Paste Stack逐项粘贴。Quick宿主使用已捕获的目标窗口和原发布确认/窗口恢复路径；单条原格式与Shift纯文本行为保持原规则。P08a验证见[报告](../docs/verification/p08a-multi-select-paste.md)。

P04a把类型/时间、可滚动正文和固定来源应用元信息分成三块，应用图标置于右上角。常规布局按内容高度调整宽度以贴近方形，短窗保持较宽卡片并减少文本行数；预览不可用时保留图标和文案，并使用主题预览底色。原选中边框与深浅主题 palette 不变，验证见[P04a](../docs/verification/p04a-quick-card-layout.md)。

P09 Quick 工具栏显示临时 Paste Stack 数量，卡片右键可将当前单条或多选按当前过滤结果顺序加入队列。队列视图可重排、逆序、撤销、逐项或顺序 Paste All；消费只通过 ClipboardApplication 共享队列和粘贴生命周期，发布失败保留当前及剩余项。自动粘贴关闭时提供单项复制，不允许 Paste All；显式关闭队列视图会清空，粘贴过程中收起视图则保留队列。

Quick 队列的连续收集状态来自 `ClipboardApplication`，开始收集会收起面板。停止后可继续整理队列或粘贴已收集的条目。

Quick 展开预览按稳定 ID 读取看板模型的显示数据，通过 `boardId` 与 `itemId` 标识当前条目，正文最多展示 65,536 个 UTF-16 单元。`imageUrl` 保留卡片缩略图地址，Image 条目还通过命名为 `quickExpandedImageLoader` 的后台线程读取原始图片载荷，完成后提供 `originalImageUrl`、`imageWidth` 与 `imageHeight`，加载和失败分别通过 `imageLoading` 与 `imageError` 反映。已加载的 MIME 若只有原生 `QImage`/`QPixmap`，则在 GUI 线程校验 64 MiB 上限并分离出独立 `QImage` 像素快照，后台不访问 MIME 或 `QPixmap`。编码载荷始终在后台解码。

原图使用独立的 64 MiB `ClipboardImageCache` 和 `image://expanded/<token>` provider。编码载荷沿用 `LocalSaver::loadMimePayloads` 的 160 MiB 定向读取上限，解码前按尺寸、像素深度及行对齐预检 64 MiB 上限，未知尺寸拒绝解码，解码后再次核对实际内存。未知输出像素格式按 128 位深度预估。Qt 的全局图片分配设置沿用进程既有配置。读取或解码失败时保留缩略图，错误信息不会暴露文件路径。

关闭预览、切换看板、移除条目、重置模型和宿主销毁都会使原图请求失效并释放独立缓存，旧 URL 随即不可用。条目内容指纹或类型变化会废弃旧结果并重新读取，缩略图和元信息通知只更新显示。宿主析构等待后台线程结束，晚到结果通过请求代次丢弃。图片 provider 可以从 QML engine 获取，以原图 URL 的 token 查询原始尺寸与缓存释放状态。

当前看板搜索优先匹配已加载条目的全文和元信息，磁盘文本 MIME 使用共享异步扫描。输入停顿 120 ms 后开始扫描，全看板同一时刻只运行一次。查询或范围失效、当前扫描看板刷新及 filter 析构时设置请求级取消标记，当前文件读完后停止后续文件。取消仍以原 token 完成，完成回调释放进行中请求并推进当前查询，取消请求的全部命中作废。其他看板刷新仅重置该板缓存，当前有效扫描继续回填。结果以稳定条目 ID 匹配延迟加载的卡片。

拖出卡片时，Quick 按来源看板和条目 ID 解析快照并使用共享 MIME 导出。系统拖放使用复制操作。

输入查询后可开启“搜索所有看板”。结果按导航顺序聚合历史、收藏与活动 Pinboard。每条结果同时保留来源看板和条目 ID，磁盘扫描每次处理一个看板。

`showSearchResultInHistory` 将收藏或活动 Pinboard 的匹配条目定位到 Clipboard 历史板。来源始终按看板 ID 与条目 ID 解析，同 ID 还须内容指纹一致，否则按指纹查找历史中的实际 ID。只在已加载历史模型中找到一致内容后复用来源定位的清查询、清筛选与切板流程，失败保留搜索和选择并显示未找到或仍在载入状态。普通 Quick 会话通过现有 40 项延迟批次持续载入全部轻元数据，跳转不会重排或修改条目时间。

搜索代理取正文查询、类型、来源应用和本地复制日期的交集。清空正文后，仍可按元信息筛选当前看板或全部活动看板。

Paste Stack 条目通过独立队列 ID 发起复制拖放。应用层收到成功的复制操作后消费条目。

`WindowBlurHelper` keeps the QWidget/QWindow Acrylic entry points used by existing surfaces and a native-HWND overload retained for Quick diagnostics. Normal Windows Quick disables Accent on its alpha/D3D content HWND and uses the rounded QML fill without creating a backdrop popup. The former non-layered popup, copied HRGN and physical-bound synchronization remain available only in test builds through an explicit isolated diagnostic opt-in. Native-region contracts check the rounded content window; they do not measure DWM-composited pixels.

P04aj disables DWM non-client rendering for the self-painted Quick panel, in addition to the native corner/border attributes. On Windows the QML surface fades without translating, so its rounded outline stays aligned with the native region throughout show/hide. Native region and non-client property checks do not replace final desktop composition inspection.

Quick 编辑命令按活动看板和条目 ID 寻址，持久化成功后刷新搜索和预览。托盘的暂停采集开关作用于共享监控器。

`canUndoBoardItemEdit` 与 `undoBoardItemEdit` 将来源看板和条目 ID 交给共享会话的单步 MIME 撤销。宿主转发会话撤销状态变化，卡片菜单打开时重新核对资格，失败通过现有状态栏反馈。

`QuickImageEdit` 将图片菜单的四种旋转与翻转操作交给来源看板的 `requestItemImageTransform`。`transformItemImage` 返回是否接受异步请求，`boardItemImageTransformBusy` 提供来源看板的处理状态。宿主在看板登记时连接状态和完成信号，按 application 中的看板 ID 转发，处理成功或失败后更新状态栏。图片菜单在处理期间禁用变换和撤销，保存后通过共享条目通知刷新图片预览。

`QuickOcrPresentation` 通过共享 application 的 `requestItemOcr(boardId,itemId,false,viewGeneration)` 发起识别，`refreshItemOcr()` 对当前来源传入 `forceRefresh=true`。宿主只接收完整 `ocrPresentationChanged`，按真实来源看板、条目 ID、当前指纹与展示代次核验。请求前建立来源状态，缓存命中的同步正文即时可用，后到图片继续补充同一次展示。搜索代理监听 `localPersistenceChanged`，侧车更新会刷新当前磁盘查询。

OCR 图片使用 application 提供的实际输入 `QImage` 快照，独立 64 MiB `ClipboardImageCache` 与 `image://ocr/<token>` provider。`ocrResult` 提供 `imageUrl/imageWidth/imageHeight/imageLoading/imageError/words`，词框使用最终正文的 UTF-16 `start/length`、行号和四个 `{x,y}` 点。application 先核对图片尺寸、像素 digest 与内容绑定，宿主序列化前继续核对来源指纹、图片尺寸和词框范围。图片无法展示或几何绑定不全时词框为空，正文及复制反馈保持可用。

同一次 OCR 展示中，宿主记录源 `QImage::cacheKey()` 和已发布 token，图片身份相同且 token 仍在缓存时复用 URL，识别状态更新保留图片视口的缩放和平移。图片内容变化即使尺寸相同也重新发布。空图、展示清理和发布失败会清除对应记录，避免沿用过期图片。身份比较不保存额外图片或在 GUI 线程遍历像素，独立分配的相同内容图片可保守地重新发布。

关闭结果、隐藏面板、切换看板、重新识别、移除条目、模型重置、来源归档和宿主销毁均清除 OCR 图片 token，并使旧展示代次失效。来源指纹或类型变化会清理展示，同指纹的缩略图与元信息通知保留当前结果。OCR 复制沿共享发布确认路径，成功才标记 `copied`，取消与失败由请求级回调按展示代次回填 `copyError`。

OCR 弹层在新 `copyFeedback` 非空时清理旧查找提示，保证宿主的复制状态能显示。用户随后再次查找时，页脚可继续呈现新的查找提示。

OCR 弹层等待标识消费窗口传入的共享动效偏好。Pending 时在同一 22×22 DIP 槽内切换转圈与静态 image 图标，关闭动效即停止 BusyIndicator，等待文本及“正在识别”的可访问名称继续提供状态。Ready 与关闭清理会结束等待标识。

`QuickFileExport` 将来源看板与条目 ID 交给共享 `ClipboardBoardActionService` 保存文本、HTML 或原图。文件选择器在覆盖确认前确定默认后缀，图片按最终扩展名编码。选择器打开时通过 `mpasteFileDialogOpen` 阻止失焦隐藏，并绑定 Quick 窗口为 transient parent。确认后再次核对来源指纹，原子写入成功才显示保存反馈。原图载入及编码沿用同步共享服务。

itemEditorData 的 canEditRichText、html 与 editRevision 为受支持的 HTML 条目提供富文本编辑草稿和原始 MIME 版本。editItemRichText(boardId, itemId, html, expectedRevision) 按来源身份及版本提交，HTML 和纯文本由共享会话的同一个 QTextDocument 生成。QML 对未修改的规范化格式文本直接关闭，实际修改的保存失败时保留草稿，编辑成功后沿用单步正文撤销恢复完整原始 MIME。

`QuickColorEdit` 的 `itemColorEditorData` 读取来源看板的颜色、原生 MIME 标记和完整 MIME 版本。`editItemColor` 校验六位 HEX、整数 Alpha 和 64 位十六进制版本后交给共享会话保存。文本颜色固定 Alpha 255，原生颜色保留独立 Alpha，保存与导出采用大写 HEX，半透明文本使用 `#AARRGGBB`。无变化提交仍交会话核对版本，成功后保留原始文件和已有撤销。颜色沿用同一单步 MIME 撤销，宿主显示颜色编辑反馈。 `PanelColorEditor` 在 HEX 或 Alpha 聚焦及输入视口、内容高度变化后，延后按实际几何滚动揭示当前字段。

`QuickLinkActions` 的 `itemLinkActionDetails` 从活动来源看板完整加载条目 MIME，核对单个 HTTP(S) 地址并提供四项动作能力。URL 列表优先，完整正文次之，二者均为空时兼容旧 URL 元数据。派生输出支持长地址，干净链接和 Markdown 使用共享 `UrlTidy`，标题取 `getTitle().simplified()`。`performItemLinkAction` 通过 application 发布纯文本，确认成功后隐藏面板，Markdown 粘贴沿已捕获目标发送并按来源身份重排。`linkActionPending` 禁止重复请求，隐藏、切板、搜索及其他发布入口先递增代次并清 pending，终态回调仅处理其对应代次，失败保留可重试状态。

Quick 托盘提供显示面板、暂停或恢复剪贴板采集、历史保留设置和退出。旧版本的本地服务设计和验证记录保存在 `docs/superpowers/` 和 `docs/verification/` 中。


## P13d1 历史保留设置

剪贴板设置与托盘通过 `QuickHistoryRetentionDialog.cpp` 的 `QuickPanelHost::openHistoryRetentionSettings()` 打开同一个无边框对话框，复用 `HistoryRetentionSettingsWidget`。它从 `presentationTokens` 读取字体尺寸、圆角、主题颜色与动效偏好，按工作区约束尺寸。标题栏可拖动，内容区可滚动，关闭按钮和 Esc 均不提交草稿。打开前完成面板隐藏并取消 publication，以 showCycle 使旧回调失效。设置和缩短确认期间，show/toggle/热键共用激活门禁且在目标捕获前返回。Windows 排除自身进程粘贴目标，保留既有目标身份及焦点恢复校验。关闭设置保持面板关闭，host 在释放 QML engine 前销毁设置及所属确认窗口。日常桌面前台激活效果仍需验收。

首次调用 `QScrollArea::setWidget()` 前先应用已有表单样式，避免原生下拉框在初始尺寸测量时把像素字体的 `pointSize() == -1` 作为有效字号。原生回归除检查结果外，还须检查 `application-contracts.txt` 中没有 `QFont::setPointSize` 的无效字号警告；不屏蔽其它日志或更改全局字体。开发修复与已交付版本的区别见 [P15ae 交付后诊断](../docs/verification/p15ae-quick-desktop-2026-12-15.md)。

## P04j 归档看板名称

`archivedBoards` 提供的原始标题在 Main.qml 归档列表中按纯文本显示。Label 使用稳定看板 ID 定位，保留标题中的标签、实体原文和右侧省略布局。


P14l 为 QuickPanelHost 增加只读 selectionChangeNeedsPrune(roles) 判定。只有明确非空且全部属于 ImageUrlRole、IconUrlRole、IconAccentColorRole、FaviconUrlRole、PreviewStateRole 的通知可跳过选择快照。ClipboardQuickModel 仅将底层精确单个 PreviewStateRole 映射为这五个公开展示角色，因为刷新预览状态时仍会刷新已请求的图像缓存。空角色、未知或混合角色，以及带通用 ItemRole 的 updateItem 均继续公开全角色更新，保留身份、类型、别名和正文元信息的修剪。结构通知沿用原行为。P14l 原验证报告记录的是本片加入前的四角色基线；P03v 对新增角色的更新映射另有定向契约。

P03o普通浅色正文和链接的局部可用字体选择位于QML tokens/card内，宿主uiFontFamily及全局字体优先序不变。参考合成契约的方法作用域临时注册本机Segoe UI Regular/Semibold，host/engine销毁后移除；记录文件SHA、实际字体与行数、固定渐隐像素A/B和合成滚轮，不改变全局offscreen字体准备器。详见 [P03o报告](../docs/verification/p03o-light-card-polish.md)。

## 检索状态所有权

`QuickBoardSearchFilter.*` 唯一持有跨看板检索范围、过滤条件、磁盘命中缓存、去抖计时器和取消/请求代次。它依赖共享 session 与显示模型，不引用 QuickPanelHost、窗口或 QML；宿主只调用搜索命令并发布界面通知。`SearchPeriod` 只在搜索模型定义，宿主仅通过整数属性和方法向 QML 暴露周期值，不再重复转发枚举类型或常量。每次仅一个扫描在途，取消仍保留原 token 完成语义和稳定 board/item 身份，正文与 MIME 不穿越显示接口。
