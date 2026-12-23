# P02应用与Quick契约

`tst_clipboardSettings.qml` 在 240×200 DIP 窗口内验证 Tab 到保留期限入口后按 Space，检查编号、清除、OCR 操作均不越过滚动条，使用合成宿主按 Space 启动、鼠标点击停止识别。`historyRetentionSharedHostsAndCaptureContracts` 覆盖中英文表单、明暗主题、独立窗口焦点、双入口、缩短确认、未保存草稿及宿主销毁。以滚动视口而非外层对话框的矩形检查控件，防止保存按钮被滚动条遮住。

`tst_mainMotion.qml` 检查两行短文、富文本换行、变窄重排、100 行长文滚动、320×200 工作区和重新打开。`quickFloatingSurfacesFitWorkAreaAndCloseWithPanel` 检查浅深主题的独立短文预览，`quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus` 检查长文窗口上限、滚动范围、Esc 与焦点恢复。`tst_itemEditorFocus.qml` 和 `tst_toolbarFocus.qml` 检查提示中断、反转、长标题及焦点保持。

`quickLocatedResultKeepsIdentityAcrossDeferredChanges` 使用真实 `Ctrl+G` 覆盖搜索框、结果卡片、当前看板和独立菜单。不同看板有同 ID 的条目，验证清空条件后的正文、看板、稳定 ID 和卡片焦点，并检查输入法预编辑与多选保护。`quickSelectionRangesFollowStableDisplayedIdentities` 等首个窗口收起和探针取得焦点后再发送一次全选和回车。`quickPanelReordersCustomBoardsAndPreservesArchivedEntries` 等待重排后的按钮生成再开菜单。

`quickPanelStaysVisibleWhileTrayContextMenuIsOpen` 使用测试构建的 `MPASTE_TEST_ENABLE_QUICK_TRAY=1`，在系统剪贴板关闭的独立 `--test-profile` 中创建真实 `QSystemTrayIcon` 上下文菜单，打开动效子菜单并切换样式。用失焦状态覆盖确认菜单打开时面板仍可见、菜单关闭后自动补做收起检查；仅在该定向契约内创建托盘，不启用应用级集成或热键。offscreen 与 Windows 平台契约都运行，但 Windows 仍由代码弹出菜单，不模拟 Explorer 托盘图标的物理右键/悬停。`quickPanelActivationAndInactiveHideContracts` 和 `quickPanelKeyboardFocusAndHorizontalSelectionContracts` 分别覆盖展示代次门禁与搜索框 Down 后左右移动卡片。
`quickPanelTrayHoverKeepsMenuAndPanelAlive` 通过 `QMenu::windowHandle()` 的 `QWindow*` 鼠标事件覆盖父菜单进入、动效子菜单进入/离开/重开和样式动作点击，检查菜单树关闭前面板存活、关闭后收起，避免 `QWidget*` 重载移动真实光标；仍不宣称覆盖 Explorer 托盘图标的物理悬停。

`tst_clipboardSettings.qml` 用 240×200 DIP 和空白合成宿主检查设置及确认窗宽度、两键可见范围与文字、默认取消焦点、Tab、Esc 和鼠标取消。普通浅深色检查按压缩放，两套合成高对比配色检查描边和立即反馈。Windows 下用 `FontLoader` 加载本机 `msyh.ttc`，不复制字体。没有这份字体时明确跳过。设置 `QT_QPA_PLATFORM=offscreen`、`QT_QUICK_BACKEND=software`、`QML_DISABLE_DISK_CACHE=1`，将 `QT_QPA_FONTDIR` 指向空目录，在独立工作目录用 `qmltestrunner.exe -input <测试文件绝对路径>` 运行。检查标准错误中是否有初始化绑定循环，四张 `confirmation-*.png` 保存到工作目录。

`settingsButtonsSupportKeyboardFocus` 对浅深色设置窗检查关闭按钮的无障碍名称、矢量叉号四臂和鼠标关闭。取样使用整窗图像和 DPR 映射后的控件坐标，避免透明按钮单独抓图导致背景与成像不符。`quickClipboardPreferencesAndFloatingQueue` 还检查取消和清除按钮的文字颜色、圆角与默认焦点。真实清除结果与保护范围由 `quickHostClearsOnlyEligibleHistoryWithCheckedResults` 覆盖。

`quickClipboardPreferencesAndFloatingQueue` 检查剪贴板设置与清理确认使用共享 form 表面/圆角，并验证浮动 Stack 的共享表面/圆角和标题字重；`quickPanelEditsCustomBoardTitleAndColorFromContextMenu` 还检查动效设置表面。各弹层内距通过角色 token 声明并在 QML 中使用，Stack 对话框的对应表面由 Paste Stack 菜单契约检查。

2026-12-15 交互验证中，`tst_toolbarSearchWidth.qml` 在普通浅/深色及高对比浅/深色为 46/0/0。`cardsMatchLightReferenceGeometryAndContent` 抓取基准帧前检查五张卡片实际选中描边的宽度与颜色已到达目标值，渐隐区外仍须零变化。编辑看板的契约在首次表单完全显示后才输入，保留两次鼠标操作、单次触发、目标身份、保存失败和恢复检查。私有桌面 D3D11/basic、关闭垂直同步的两组复跑为 37/0/0 和 8/0/0。默认渲染设置在私有桌面曾出现动画超时，真实桌面及动画中立即提交重开仍待验证。

菜单的 Space 与搜索回跳均使用真实键盘事件。`restoreOffscreenPopupFocus` 仅在 `offscreen` 平台仍将焦点留给刚关闭的不可见弹窗、所属窗口可见时请求激活所属窗口。Space 等父菜单取得窗口焦点后仅按一次，搜索定位始终检查卡片活动焦点。Windows 原生路径不执行此辅助激活。1200×1000 软件离屏应用契约为 286 通过、0 失败、7 跳过。环境、独立 OCR 结果与最初失败证据见[交互验证](../../docs/verification/motion-desktop-release-2026-12-13.md)。

契约测试会复用命令行传入的隔离 profile，但每个可重复运行的用例必须自行隔离数据。清空历史契约在开始和结束时仅清理其专属的 `Clipboard`、`Stared` 看板目录；编辑契约为 history 与 favorites 使用唯一类别后缀，避免前一轮的条目、指纹或撤销状态影响当前断言。该清理不触及日常 `.MPaste` 数据。

卡片几何契约把 `clipListViewport` 的选中描边外扩与横向滚动条 12 DIP 预留作为布局的一部分，卡片尺寸按实际列表高度核对方形关系；主题契约区分通用 `surface` 与主面板 `mainPanelSurface`，高对比恢复同时覆盖主面板角色。高对比夹具保留工作区纠偏后的可见卡片，不用缩小窗口制造过时的固定宽度断言。

剪贴板增强可用独立 `--test-profile` 运行 `quickClipboardPreferencesAndFloatingQueue`、`focusedSearchRoutesShiftEnterToPlainTextCommand`、`quickDragUsesOriginalBoardMimeInIsolatedProfile`、`quickGlobalSearchKeepsDuplicateItemIdsScopedToTheirBoards`、`quickLinkMenuPublishesDerivedTextAndKeepsSource` 和 `quickSearchCombinesTypeSourceAndLocalCopyDate`。`quickHostClearsOnlyEligibleHistoryWithCheckedResults` 同时验证取消、收藏加载期间拒绝删除、固定/收藏保护及部分删除失败。覆盖偏好落盘、浮窗关闭、快捷编号与反转、透明 PNG、多链接正文和日期边界。`tst_linkPreview.qml` 仅使用合成链接和本地图片。`windowsTiltedOcrPersistsAndReopens` 在同一隔离目录分 `prepare` 和 `restore` 两次运行，检查历史补识别、索引及重开后跳过缓存。

Windows Quick 的 `quickFloatingStackConfirmsEachConsumption` 用合成条目和内存发布器检查拒绝、模拟前台变化、仅复制成功、消费撤销和批量发送受阻。使用空白 `--test-profile`，禁用系统剪贴板与桌面集成。offscreen 仅跑业务和浮窗交互。使用 `windows` 插件时，启动器须在独立的 `MyPaste-Focus-<唯一标识>` 桌面创建测试进程，把不含窗口站的桌面名写入其 `MPASTE_FOCUS_TEST_DESKTOP` 环境变量。未指定时跳过，名字与线程桌面不符时失败。测试以同线程输入框检查 `GetActiveWindow` 和 `GetFocus`，不模拟物理鼠标或外部应用接收。

`quickClipboardPreferencesAndFloatingQueue` 等待设置和确认框的表面尺寸与可见按钮就绪，保存 `clipboard-settings.png`、`clear-history-confirmation.png` 后实际点击取消。不要仅依据 `opened` 和透明度抓图，离屏窗口的 Overlay 可能稍后才取得尺寸。上述 Stack 契约另存 `floating-stack.png`。三张图均位于独立配置的 `artifacts/`，详见[焦点与消费验证](../../docs/verification/paste-stack-focus-2026-12-14.md)。

`tst_mainMotion.qml` 使用合成队列核对入口悬停时的计数、焦点、移出收起以及按下拖柄时隐藏提示，不启动原生拖放。`tst_itemEditorFocus.qml` 逐一悬停四个富文本格式按钮，检查文字、延时、字体、正文选区、焦点和草稿。

`tst_mainMotion.qml` 验证淡入淡出、轻滑和缩放、反向唤起、减少动画、弹层同步关闭与重开、独立交互开关、预览中断和保存失败。`panelAnimationOffPreferenceDisablesHostMotion` 用独立配置核对三项动效偏好、非法值和关闭终态。`quickPanelEditsCustomBoardTitleAndColorFromContextMenu` 强制启用动效，覆盖看板菜单到队列、动效设置与看板编辑器的焦点交接。离屏运行时把工作目录设为临时输出目录，并向 `qmltestrunner` 传入绝对测试路径，避免合成 PNG 落入仓库根目录。

`tst_mainMotion.qml` 的定位组使用合成条目和真实 `ListView`，验证两向完整远跳、搜索回车、定位回显、Shift 键盘与鼠标范围延伸、前插/移动后按双键保持重复 ID 目标、删除与重置取消、列表间隙拖动/双向滚轮/键盘/滚动条接管及关闭交互动效的立即终态。拖动先记录动画进行中的位置，再从可见相邻卡片间隙启动并校验后续用户位移，避免将动画自身进度计作拖动。夹具先装入模型、归零视口再显示，避免整套执行时创建视口委托的时序竞争；不访问系统剪贴板或日常历史。隔离宿主契约 `quickLocatedResultKeepsIdentityAcrossDeferredChanges` 另覆盖 C++ 宿主的 Ctrl+G 延迟期间板/历史插入、重排、删除及重复身份。

`tst_mainMotion.qml` 另用多条真实 `ClipboardCard` 委托核对插入和重排中的映射显示坐标、连续插入打断淡入、移除中的横移与释放。关闭面板或交互动效后检查同步终态、后续中间帧、再次开启和超过原时长的稳定性。长列表滚动并删除视口前条目后核对非零 `originX` 不被重排覆盖。缓存用例对照单纯滚动与离屏后再次前置插入，滚回时核对同一委托的身份、实际显示位置和透明度。`tst_floatingStackMotion.qml` 覆盖浮窗进入/退场中关闭动效时的终态、退场反转、非激活窗口、减号隐藏保留队列及原生关闭清空队列。窗口 opacity 的真实系统合成不由 offscreen/software 插件模拟。

P04ar 的 `quickItemMenuKeepsIconAndLabelColumns` 通过真实合成富文本卡右键打开独立菜单窗，在浅深主题检查图标和文字列对齐、文字可见宽度、子菜单箭头留位及六行图标实际绘制的像素，并保存两张菜单截图；结果见[菜单列记录](../../docs/verification/p04ar-card-menu-columns.md)。P04as 在此基础上验证 Space 原生激活，并由 `quickEditKeysUseStableItemTargets` 覆盖 F2、Ctrl+E、Ctrl+Z、多选右键目标、富文本/重命名/撤销及焦点恢复。两个定向契约最终 4 PASS / 0 FAIL / 0 SKIP。富文本样例会先持久化，避免编辑模式检查读取不存在的文件；快捷键契约使用 `Qt::Key` 防止 QTest 将按键枚举误选为字符重载。构建、日志与范围边界见[菜单快捷键验证记录](../../docs/verification/p04as-menu-shortcuts-handoff.md)。

P04aq 在 `tst_itemEditorFocus.qml` 中核对常规 32 DIP、Compact 28 DIP 的编辑头栏，以及映射到气泡背景后的正文起点和有效滚动区高度；覆盖新建、纯文本、富文本和重命名可见性。宿主 `quickFloatingSurfacesFitWorkAreaAndCloseWithPanel` 同时检查普通及短工作区的头栏数值，继续覆盖分窗焦点与关闭行为，结果与浅深截图见[头栏几何记录](../../docs/verification/p04aq-rich-text-editor-header.md)。

P04ae 从工具栏移除新建文本与 Paste Stack 按钮；看板加号保留。新建文本继续由看板右键菜单提供，Paste Stack 计数与队列管理也移至该菜单；卡片菜单继续负责入队。`tst_toolbarFocus.qml` 和 `tst_toolbarSearchWidth.qml` 覆盖尾部焦点、释放后的搜索/导航宽度及按钮缺席；宿主契约覆盖看板菜单打开队列对话框。

P04af 将普通浅色常规布局的 `mainPanelSurface` alpha 从 `#b8f2e6d5`（约 72%）降为 `#9ef2e6d5`（约 62%），暖色 RGB、边框、卡片和其他布局路径不变。复用 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 核对浅色目标值及浅/深、常规/Compact 多模式契约；offscreen/software 只验证 QML 表面。P04at 后常规 Quick 不使用 DWM Acrylic，旧材质只能通过独立原生窗口诊断显式启用。

P03v/P03z 在模型契约中以纯蓝合成来源图核对 `iconAccentColor` 由显示图标产生，缺图返回空角色值；真实宿主卡片契约要求有效蓝色图标成为卡头色，并核对记事本图 URL 和同图取色的宿主注入。`tst_cardLightPolish.qml` 覆盖浅色和深色卡头文字对比度、无图标回退、记事本替代图自身颜色、无彩色真实图不误用替代色、颜色卡、高对比与 Compact 排除，并用带透明中心的图标断言空像素显示卡头主题色，没有额外白色底衬。图标强调色角色加入 P14l 的纯展示更新白名单。

P03w 将 Quick 主窗口继承字重改为 `QFont::Medium`，既有本机 PingFang 字体优先策略和其他已安装字体回退保持不变。`quickHostBindsItsOwnFontWithoutChangingWidgets` 同时核对主窗口与搜索框继承 Medium，并确认 Widgets 应用字体未变。

`CardLightPolish::test_sourceIconPrecedenceAndRecovery` 用两张不同色块区分来源图和替代图，在同一张卡上检查缺图、错误 URL、异步加载和恢复，并采样最终类型图形的像素。用 `qmltestrunner -input tests/quick/tst_cardLightPolish.qml CardLightPolish::test_sourceIconPrecedenceAndRecovery` 执行；宿主可用 `--quick-host-smoke` 的三条无图标合成历史核对 Windows 记事本图标。

P03s 在已有六类型面板用例中区分原图和缩略图尺寸，并核验轻载、读取原图后的尺寸提示，以及四种面板模式中的封面和标签。QML 像素用例用蓝、红、绿三段色带区分居中裁切、拉伸和留白，同时检查底角。对照图和运行结果见 [图片卡验证记录](../../docs/verification/p03s-photo-card.md)。

P03r 将 Notepad、Edge 和 Explorer 的系统图标交给仅接收消息的窗口，连续两次从生产取图入口复制像素并与原图逐像素比较，再送入已有卡头契约。夹具不启动这些应用、不读取系统剪贴板；非 Windows 仍使用原主题图标路径。

P03q 复用 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 输出同一组四模式卡片截图，并断言浅色普通布局的共享表面 token 保持原值、主面板专用 token 使用暖色。Windows 截图夹具从本机 Notepad、Edge 和 Explorer 可执行文件读取应用图标；Edge 同时搜索用户级 `%LOCALAPPDATA%` 安装位置。契约要求每张卡的真实来源图标可见且通用回退图标隐藏，MyPaste 样本读取应用资源中的 SVG 图标。图片卡片读取固定原创照片 `tests/quick/fixtures/p03q-coast.png`，避免使用几何占位图或真实剪贴板内容。Windows 系统图标版本可能随安装更新而变化。该方法继续使用隔离 profile、hidden/offscreen/software，故不能验证 Windows Acrylic 背景模糊或硬件投影。

P03l 新增 `cardsMatchLightReferenceGeometryAndContent`，在普通浅色、1720×368 DIP 的真实 Quick 宿主中使用固定 UTC 时间及已安装的宿主 `uiFontFamily`。五张合成卡按 Maps、Safari、Notes、Photos、Books 的参考顺序排列；Notes 使用参考图中可确认的英文正文，其余缩略图与来源图标均由 QPainter 原创绘制，不嵌入参考截图。链接实际经过模型和图片 provider 进入有媒体布局，图片保留 PreserveAspectFit。原有六类型、字面标记、无媒体链接和四边回归样本及断言不变。

同方法输出 `profile/artifacts/p03l-reference-light.png` 和 JSON，记录固定文本、时间、平台、请求和实际场景图后端、字体请求/解析名称及字号、DPR、截图实际尺寸与缩放、面板/工具栏/已选看板胶囊/列表/五卡/卡头/来源图标/正文/媒体的场景坐标。链接标题只匹配实际可见文本，并要求位于媒体下方，避免记录隐藏的图片说明；正文、媒体和标题另外记录实际可见区域。运行时设置 `MPASTE_P03L_CAPTURE_BASELINE=1` 仅跳过新增的目标值断言，同时把 `baseline=true` 写入 JSON；结构、实际媒体 Ready、完整可见、PlainText、原始 MIME 与稳定身份检查仍运行。默认 after 要求工程目标为 255 DIP 卡宽、25 DIP 列表间距、56 DIP 普通卡头、15 DIP 正文和链接标题、链接标题 DemiBold，以及五种同来源浅色头色；面板顶部留白 17 DIP、工具栏和胶囊高 30 DIP、工具栏到卡片 24 DIP、底部留白 26 DIP。368 DIP 只是固定视觉夹具的窗口高，不改变生产宿主高度；参考统一归一化锚点仍为卡宽 256，截图对照应按实际卡宽统一等比缩放，不将这些数值称为官方 DIP。原始 v1 before 的隐藏标题观测错误须保留并限定，v2 使用可见标题及工具栏观测重新捕获 before/after；构建、实际执行及图像对照结果由主流程报告登记。

P03k 复用类型、轻元数据、图片边缘、短卡、高对比和筛选方法。类型方法增加真实 HTML 及合成缩略图样本，六种类型经过正常 Quick 模型和图片 provider，浅深整屏分别保存 1720×360 与 Compact 1440×300 的 p03k-types 图。来源图标和景物均为合成测试素材。轻元数据方法核对 2048 个中文字符及一个 emoji 的全文 UTF-16 长度、512 单元摘要和 MIME 未加载状态。

P03m 扩展同一 `cardsUseTypeSpecificLayoutsAndLiteralTitles`，保留六类型、字面标题、原字符计数、原始 MIME、媒体 Ready、完整 Fit、类型/时间/来源图标完整可见及 P04h 共享时钟动态断言。Windows offscreen 中仅在本方法注册本机 `segoeui.ttf` 与 `seguisb.ttf`，记录路径、SHA256 和字体族，QuickPanelHost 销毁后释放注册。共享 Timer 的真实触发检查结束后停止 `cardTimeClock`，把复制时间固定为 `2026-12-07T08:00:00Z`、展示时间固定为 `2026-12-07T09:00:00Z`；四模式六卡均要求显示“1 小时”。

P03u/P03x 增加 `sourceApplicationIconsRetainHighDpiPixels`，用临时 `.mpaste` 核对 256×256 来源图标轻载后保持原分辨率，并用 Windows 记事本 32px EXE 图标核对旧历史精确命中后会提升到高清显示帧；来源应用名与 MIME 轻载状态不变。六类型宿主契约核对 `Image.sourceSize` 等于可见图标 DIP 尺寸乘宿主 DPR。它验证资源读取、精确匹配、存储边界和 QML 请求，不声称完成物理 DPI 目视验收。

P04aj 在 `quickPanelCapturesFixedLightDarkAndNarrowLayouts` 中读回 `DWMWA_NCRENDERING_ENABLED=false`，并核对 Windows 不再平移圆角背景。现有 Qt/native region 探针保留；这些属性与 QML 截图不证明 DWM 最终桌面角落像素。

P04at 的默认路径契约由 `quickAcrylicBackdropCopiesRoundedNativeRegion` 使用真实 Windows QPA 检查：常规启动没有 Acrylic 背景 HWND，内容窗保留圆角原生区域，并在首次显示、移动、缩放、隐藏/重显、最小化/恢复及原生窗销毁重建后继续成立。旧 Acrylic 路径可在隔离测试 profile 中通过 `MPASTE_TEST_ENABLE_QUICK_ACRYLIC=1` 显式启用，同一方法再核对背景窗的样式、owner、物理矩形、层级和复制区域；它仍不测量 DWM 合成后的角落像素。两种路径均由测试在独立 Win32 桌面和临时 profile 中运行，不切换用户桌面，也不访问系统剪贴板。`quickPanelCapturesFixedLightDarkAndNarrowLayouts` 继续核对浅深主题和窄窗布局。

在已加载 Qt/MinGW 环境、打开 Quick 和 Tests 的 Windows 构建中运行（按实际构建目录替换二进制路径）：

```powershell
$env:QT_QPA_PLATFORM = 'windows'
$env:MPASTE_APPLICATION_CONTRACTS_FILTER = 'quickAcrylicBackdropCopiesRoundedNativeRegion'
$profileDir = Join-Path (Resolve-Path build).Path ('quick-default-' + [guid]::NewGuid().ToString('N'))
Remove-Item Env:MPASTE_TEST_ENABLE_QUICK_ACRYLIC -ErrorAction SilentlyContinue
$run = Start-Process .\build\dev\MPaste.exe -ArgumentList @('--ui=quick', '--test-profile', ('"{0}"' -f $profileDir), '--application-contracts') -WindowStyle Hidden -Wait -PassThru
Get-Content -LiteralPath (Join-Path $profileDir 'artifacts/application-contracts.txt')
if ($run.ExitCode -ne 0) { throw "Default Quick window contract failed ($($run.ExitCode))" }

$env:MPASTE_TEST_ENABLE_QUICK_ACRYLIC = '1'
$profileDir = Join-Path (Resolve-Path build).Path ('quick-acrylic-diagnostic-' + [guid]::NewGuid().ToString('N'))
$run = Start-Process .\build\dev\MPaste.exe -ArgumentList @('--ui=quick', '--test-profile', ('"{0}"' -f $profileDir), '--application-contracts') -WindowStyle Hidden -Wait -PassThru
Get-Content -LiteralPath (Join-Path $profileDir 'artifacts/application-contracts.txt')
if ($run.ExitCode -ne 0) { throw "Isolated Acrylic diagnostic contract failed ($($run.ExitCode))" }
Remove-Item Env:MPASTE_TEST_ENABLE_QUICK_ACRYLIC -ErrorAction SilentlyContinue
```

P04ah 在固定浅深主题及 1440×360/300×200 DIP 面板契约中检查圆角 surface 与 QWindow mask 一致。在真实 Windows QPA 下还读取 HWND region，核对外沿 gutter 与圆角外点被裁去、面板内部保留；离屏模式不声称已应用原生 region。

每模式先按 root→list 顺序 `ensurePolished()`，调用真实 `forceLayout()`；捕获前再通过 `chooseSelectionItem` 同步第一卡的 current 与稳定 lead，重新 polish、`forceLayout()` 和 `positionViewAtBeginning()`，检查 `atXBeginning` 及 `contentX≈originX`，且六卡实际可见宽高均至少为完整卡片尺寸减 0.5 DIP。保持首端真实视口完整位于窗口内，普通浅色第一卡保留 P03p 外描边，其余模式外描边关闭。原可见性阈值未放宽。

每模式在隔离 `profile/artifacts` 保存 `p03m-types-light.{png,json}`、`p03m-types-dark.{png,json}`、`p03m-types-compact-light.{png,json}`、`p03m-types-compact-dark.{png,json}`，同时保存相同帧的旧 `p03k-types[-compact]-{light,dark}.png` 兼容名称。JSON 记录实际 root、面板、工具栏、列表和视口、逐卡/卡头/正文视口/current/外描边与可见范围，以及每个可见文字项的文本、几何、基线、请求和解析字体、字号、权重、行高模式/数值及行数；另记录 token 几何、共享时间、稳定 lead、DPR、实际抓帧缩放与请求/场景图后端。链接标题仅匹配实际可见、PlainText 原文一致且完整位于 `cardContentViewport` 内的文字项，避免误取隐藏 caption。初版观察器新增的 `linkTitle` 查找曾命中隐藏 caption；旧 before JSON 保留此误观测限制，比对须改取同卡 `texts` 数组内实际可见的“阅读清单”，修正查找由最终 after 构建验证。短正文继续使用原两行合成内容，不改字面标题与字符计数。

`MPASTE_P03M_CAPTURE_BASELINE=1` 仅用于 before 捕获，跳过本片新增的几何/字阶目标断言并写入 `baseline=true`，原结构、媒体、时间、首端与完整可见保护仍执行。默认 after 要求普通浅深共享 25/17/26 DIP 横向/顶部/底部留白、24 DIP 工具栏纵距、25 DIP 卡距、56 DIP 卡头、20 DIP 圆角与 30 DIP 工具栏；Compact 要求 18 DIP 留白、16 DIP 纵距/卡距、36 DIP 工具栏、196×196 DIP 方卡与 22 DIP 同行头。普通正文/链接为 15 px、正文 FixedHeight 19 px，Compact 为 16 px、正文 FixedHeight 20 px，两者链接均 600 权重；普通正文/链接使用可用的 Segoe UI 回退，Compact 保持宿主字体。深色与 Compact 数值是工程一致性选择，不是官方深色逐像素结论。精确筛选仍为 `MPASTE_APPLICATION_CONTRACTS_FILTER=cardsUseTypeSpecificLayoutsAndLiteralTitles`，由主流程使用 Hidden/offscreen/software、新 GUID profile 和独立 TEMP 构建与运行，短卡与高对比保护由相邻组件/宿主契约覆盖，真实原生材质及物理 DPI 验收继续开放。

P03m 相邻运行与旧 before 二进制对照复现了两个存量夹具前提错误。`normalPhotoCaptionAndSwatchesRemainReadable` 的左内圈采样位置保持 1.5×8 DIP，颜色容差各通道 ±2、聚焦至少 4 个前景像素、失焦前景为零且至少 4 个底色像素均不变；全宽图片 Ready 且实际 painted 矩形及可见区域完整包含探针时，失焦底色取合成原图的 `#60a49c`，不再误取图片下方的卡片 `previewWell`。浅深主题分别保存 `p03m-photo-ring-{light,dark}-{focused,unfocused}.png`，并以 `p03m-inner-ring-probes.json` 记录场景探针、实际图片 painted 区域、抓帧像素范围/缩放、预期底色、逐色计数及前景/底色命中数，失败信息也带最后的原始探针 JSON。`sourceApplicationCardsUseStableAccessibleBrandTint` 保留原双卡截图，再将六张合成卡持续挂载在同一可见窗口的完整网格内，逐卡验证父项、有效可见性和完整可见范围，核对 `cardSurface` 可见后读取真正的 `headerFill.isVisible()`；所有模式检查结束才 detach/hide，日志记录每个品牌卡的父子及卡头有效可见值。没有以只读布局布尔值替代有效可见性，也未修改 P03p 选中外描边或业务显示逻辑。修后动态结果见下方最终复验记录。

P03m 两处夹具修正最终在同一r5二进制的视觉组11/0/0通过，输入保护9/0/0通过。32项内圈探针、12条品牌有效可见日志及完整原始失败均保留于[P03m报告](../../docs/verification/p03m-compact-dark-style.md)。`tst_cardLightPolish.qml` 新增就绪图片别名标题四模式短卡→高对比→恢复→完整卡断言，保持PlainText和alias原文；先34/3/0准确复现遗漏短卡回退，修复后37/0/0。外描边6/0/0、动效22/0/0通过。以上为合成离屏验证，原生材质和物理DPI保持待验。

P04z 的浮层契约 quickFloatingSurfacesFitWorkAreaAndCloseWithPanel 使用真实 Main 和独立合成历史检查正文与预览的 Popup.Window、工作区夹限、双向 Tab、实际富文本四种格式、IME 禁用和隐藏清理。短工作区取真实屏内 720×220 子矩形再换算为父项局部负原点，避免独立窗口被 Qt 重新夹限到真实屏幕。既有 tst_itemEditorFocus.qml 补普通 Up/Down 的正文焦点、光标移动及草稿保持断言。通用指针助手与相关按键改派发至 item.window，覆盖分窗后的正常输入入口。设置既有焦点、短屏和快捷键方法继续复用，截图均写入隔离 profile/artifacts。

P04av 让普通浅色、非 Compact 的展开预览复用编辑气泡的暖色外壳与暖白正文 token；深色、高对比、窄窗和预览自身 Compact 路径继续使用原浮层/卡片色。该切片只改变语义颜色与测试对象名，不改变头栏、元信息、原图懒加载、只读选择、焦点恢复或工作区夹限。quickFloatingSurfacesFitWorkAreaAndCloseWithPanel 增加浅深颜色门控断言，并继续保存预览截图。离屏截图不能替代真实桌面和物理 DPI 验收。

P04aw 让普通浅色、非 Compact 的富文本编辑 Popup.Window 保持 modal/focus 但关闭背景 `dim`，使气泡外的主面板与卡片保持明亮；深色、Compact、普通文本、重命名和高对比继续使用原遮暗。quickFloatingSurfacesFitWorkAreaAndCloseWithPanel 断言浅色/深色编辑门控，并在短工作区确认 Compact 回退重新启用 `dim`；焦点、格式、关闭和原始条目字节断言保持。离屏截图不能替代真实桌面和物理 DPI 验收。

P03j 适配现有视觉契约。普通卡使用双行彩色类型/时间头和右侧大来源图标，compact 卡保留同行基线。普通来源页脚与分隔线隐藏，来源信息继续保留在展示角色中，跨看板来源按现有入口呈现。图片保持 PreserveAspectFit、按实际宽度与缓存图比例得到自然高度，严格 RGB 四边采样和短卡正文滚动可达检查继续执行。高对比检查普通卡头的 highlight/highlightedText 配对、正文系统色以及关闭后的恢复，微信普通来源彩色头与 compact 底色分别断言。

`cardsUseTypeSpecificLayoutsAndLiteralTitles` 同方法保留 1440×360 的 `p02c-types-light.png`、`p02c-types-dark.png`，增加 1440×300 的 `p03j-types-compact-light.png`、`p03j-types-compact-dark.png`。P03j after 精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=cardsUseTypeSpecificLayoutsAndLiteralTitles,shortCardsKeepHeaderTimeAndBodyVisible,photoCardsKeepThumbnailEdgesAtDifferentHeights,quickHighContrastPaletteMapsAndRestores,toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout,quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`。本轮构建与 Hidden/offscreen/software 隔离运行结果由主流程登记，以下 P04s 等段落保留对应历史时点的几何与执行记录。

P03j 审查回归在既有方法内补充展开过滤区的 800×240、800×260 与 800×280 几何，要求卡片区至少 64 DIP，卡头和正文可见后恢复原尺寸。四边图片方法额外运行一组 compact 高对比色板，按实际头部下沿检查图像起点，保留 RGB 各通道差值小于 20 的采样；同方法以一个缺缩略图实例检查 `<b>photo</b>` 别名及字面来源 tooltip 的 PlainText 和正文可达。构建与运行结果由主流程登记。

P04v 新增单方法 `settingsShortcutTextRemainsFullyVisible`，为浅深主题分别创建独立的真实完整设置窗口，检查默认 `Ctrl+Shift+V` 与使用 `Qt::META` 生成的长组合 `Ctrl+Meta+Shift+F12`。内部 `QLineEdit::displayText()` 必须逐字等于当前组合的 `NativeText`，polished 字体的完整文字及光标必须容纳于实际样式内容区与文本边距内，字段通过正反 Tab 可达并完整揭示，横向滚动范围为零。每种组合分别把光标置于首尾并保存实际输入框 PNG，按 DPR 映射排除两个光标矩形后比较其余像素，要求文字不随光标横滚。

同方法经正常 `editingFinished` 保存入口拒绝裸键并恢复已保存的长组合，核对外层 `keySequenceChanged` 被阻塞时内部文字和宽度仍完整更新。内部字体通过局部样式放大，先以 `QTRY` 断言实际字号达到原字号 1.5 倍的取整值且确实增大，再检查重新测量，并在 Tab 离开后的失焦留白下再次核对文字区域。每个主题保留默认、长组合、恢复值与放大字体的首尾帧及一张完整设置帧，文件名均以 `p04v-light-` 或 `p04v-dark-` 开头，日志保留实际 NativeText、字体、外层及内部尺寸、文字区域、首尾光标和变化像素数。

精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=settingsShortcutTextRemainsFullyVisible,settingsFitShortWorkAreaAndRevealFocus`，每轮使用一个 1200×480 Hidden/offscreen/software 隔离宿主，并等待显示及排队样式尺寸更新后检查。首轮含初始化清理共 3 PASS / 1 FAIL，相邻 P04u 通过，P04v 在第二个主题复用隐藏窗口的激活前提失败。浅色默认、长组合与恢复值的宽度和首尾像素检查通过，字体阶段日志仍为 13px，尚未覆盖实际字体放大。夹具现按既有成功方法改为每主题独立窗口，并以局部样式及实际字号断言修正字体前提，第二轮使用同一筛选由主流程执行。构建和执行结果由主流程登记，原生桌面、物理热键和实际目标应用接收仍待对应验收。

P04u 新增 `settingsFitShortWorkAreaAndRevealFocus`，直接创建真实 `MPasteSettingsWidget`，把窗口放到工作区外后经正常 show 检查完整 frame 被夹限到实际 `QScreen::availableGeometry()`。契约核对完整侧栏与页面栈共享单个无边框滚动区、标题位于滚动区外，随后把同一窗口缩短到至多 320 DIP，检查产生实际纵向溢出。侧栏方向键逐一进入六页并核对当前页显示。回到通用页后先把低位卡片尺寸滑块置于视口外，再用真实 Tab 和 Backtab 分别重新进入，要求整个焦点控件进入视口，标题几何保持固定。首显与重显均要求横向滚动范围为零，首显 frame 高度小于工作区高度时还要求纵向滚动范围为零，捕获控件横向裁切及额外横条占高引出的纵条。最后 hide/show 恢复首显适配高度和滚动范围，并重新夹限工作区外的位置。隔离 profile 的原主题由 guard 恢复。现有 `settingsButtonsSupportKeyboardFocus` 继续承接浅深主题、开关及保存行为。

本机 Qt 6.11.2 离屏插件从 `QT_QPA_PLATFORM=offscreen:configfile=build/p04u/offscreen-short.json` 读取启动屏幕配置，工作目录固定为仓库根。JSON 的 `screens` 使用 1200×480 或 1200×1000、`logicalDpi=logicalBaseDpi=96` 和 `dpr=1`，两档各自运行新方法，较大屏进程同时运行相邻旧方法。精确筛选分别为 `MPASTE_APPLICATION_CONTRACTS_FILTER=settingsFitShortWorkAreaAndRevealFocus` 与 `MPASTE_APPLICATION_CONTRACTS_FILTER=settingsFitShortWorkAreaAndRevealFocus,settingsButtonsSupportKeyboardFocus`。沿用独立 profile、显式平台插件路径及 Hidden/offscreen/software，日志记录真实屏幕和工作区几何、DPR、实际应用字体、首显与恢复 frame、视口尺寸、内容自然尺寸及双向滚动范围。契约覆盖启动屏幕配置及同实例缩短后重显，运行时屏幕或工作区变化的信号路径通过源码审查核对，原生桌面与实际多屏变化仍待动态验收。构建、运行与正式结果由主流程登记。

P04t 新增 `tst_colorEditorFocus.qml`，相对导入真实颜色编辑组件，在浅色、scale 1、268×168 和本机 Segoe UI 字体下，经 `openColor`、Tab 和 Backtab 检查 HEX/Alpha 的完整可见范围。无效 HEX、持焦 Alpha 校验、220→168 高度压缩及关闭重开均检查实际 Flickable 几何，合成宿主保存调用保持零。Qt Quick Test 反向导航发送 `Qt.Key_Backtab` 搭配 Shift。执行入口为 `qmltestrunner.exe -input tests/quick/tst_colorEditorFocus.qml`，需配合显式插件路径、Hidden/offscreen/software 和 `QML_DISABLE_DISK_CACHE=1`。真实桌面与字体环境边界见 [P04t 报告](../../docs/verification/p04t-color-editor-focus.md)。
P04s 复用 `cardsUseTypeSpecificLayoutsAndLiteralTitles`、`photoCardsKeepThumbnailEdgesAtDifferentHeights`、`normalPhotoCaptionAndSwatchesRemainReadable` 与 `quickHighContrastPaletteMapsAndRestores`。Ready 图片以 8 DIP 内边距和缓存缩略图比例自然高度呈现，契约核对完整图像范围内的唯一固定标题、隐藏的图片分隔线，以及普通黑色约 75% backing 配白字。高对比沿用 P03f 原两套色板与浅深主题矩阵，增加一张图片，检查 backing 与类型/时间实际像素使用成对系统色，以及关闭高对比后恢复普通叠层色。普通卡片的标题正文间距、来源图标、元信息和图片说明与焦点内圈继续由原断言覆盖。

四边契约保留真实 provider、严格 RGB 边缘比较及原八张 `p04b` 实际帧。每档高度先核对 222 DIP 图宽与自然高度，滚动把边缘揭示到视口约 85% 处，并核对标题位置和完整时间始终固定。原 `p02c-types-light.png`、`p02c-types-dark.png` 与高对比帧继续保留。相邻文本短卡沿用 `shortCardsKeepHeaderTimeAndBodyVisible`。两轮 Quick Debug 均 exit0，最终五方法含初始化清理共 7 PASS / 0 FAIL / 0 SKIP、11663ms。首轮高对比合并像素检查失败，第二轮日志确认首显排队校正将窗口改为768宽，末卡仅可见64.88 DIP；图片Ready后恢复1100×360并确认完整可见后通过，原阈值保留。两轮所属进程均退出，画面、证据及边界见 `docs/verification/p04s-photo-card-composition.md`。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=cardsUseTypeSpecificLayoutsAndLiteralTitles,photoCardsKeepThumbnailEdgesAtDifferentHeights,normalPhotoCaptionAndSwatchesRemainReadable,quickHighContrastPaletteMapsAndRestores,shortCardsKeepHeaderTimeAndBodyVisible`。

宿主首显的 `visibleChanged` 会排队执行一次窗口几何校正。P04s 高对比夹具保留首显和图片 Ready 等待，在等待后记录实际窗口、列表与末卡裁剪几何，再固定为 1100×360 并要求末卡横向完整可见，然后记录最终几何。原像素检查失败时，guard 仅保存已有抓帧一次为 `p04s-hc-failure-<theme>-palette<index>.png`，同时输出窗口和末卡几何。最终记录已确认从768宽、末卡可见64.88 DIP恢复到1100宽、末卡完整203.04 DIP，修正后五方法7/0/0，原始记录见上述P04s报告。

P04r 新增 `widgetsPreviewBodySupportsKeyboardScroll`，浅深主题分别覆盖 240 行纯文本和富文本，通过真实焦点与 Tab 进入正文，核对焦点边框、Down/PageDown、Ctrl+Home/End、原生 Home/End、正反 Tab、无焦点陈旧投递及 Return/Enter/Space/Esc。合成样本仅运行于独立 offscreen 测试 profile，执行结果与原生边界见 `docs/verification/p04r-preview-body-keyboard-scroll.md`。

P03h 新增独立 Qt Quick Test `tst_toolbarFocus.qml`，通过相对导入加载真实 PanelToolbar 与 PanelTokens。普通浅深及两套合成高对比色板分别覆盖内建历史、自定义看板的正反 Tab 焦点像素、外尺寸稳定和 Space 单次派发。窄工具栏检查每个经过的看板均完整揭示，选中焦点轮廓可见，Tab 本身不切板。高对比关闭时核对普通焦点帧恢复。

Windows 工具链准备完成后运行 `qmltestrunner.exe -input tests/quick/tst_toolbarFocus.qml -o build/p03h/results.txt,txt`。沿用 Hidden/offscreen/software、显式平台插件路径和 QML_DISABLE_DISK_CACHE=1。夹具通过 FontLoader 读取本机 C:/Windows/Fonts/segoeui.ttf 作为合成英文样本字体，未复制或打包字体文件。完整窗口抓帧经 mapToItem 定位按钮采样，相关红绿证据及原生边界见 [P03h 报告](../../docs/verification/p03h-selected-board-focus.md)。

P03g 新增独立 Qt Quick Test `tst_filterPalette.qml`，直接导入生产 `PanelSearchFilters` 与 `PanelTokens`，在隔离 offscreen/software 进程中运行。六个数据组合包括正常浅深主题，以及 P03f 两套高对比色板叠加两种主题。三个筛选框分别检查高亮、普通、指针按下、禁用选项和禁用框体的颜色配对、PlainText、实际键盘打开与选择信号，并核对关闭高对比后的 Basic 背景、边框及箭头恢复。高亮、按下和仍带背景的禁用行通过完整窗口抓帧及场景映射检查背景像素，在正文区域查找更接近前景色的抗锯齿文字像素。每组文本/背景色属性对比度至少 4.5，阈值用于本组合成数据。

原始红契约只运行 `FilterPaletteStates::test_highlightedContrast:hc-dark-on-light`，固定复现 1.1776 的原有对比度。完整源组件命令为 `qmltestrunner -input tests/quick/tst_filterPalette.qml`，设置 `QT_QPA_PLATFORM=offscreen`、显式平台插件路径、`QT_QUICK_BACKEND=software` 和 `QML_DISABLE_DISK_CACHE=1`，把工作目录设为独立证据目录以保存截图。该夹具用 Control 复刻 Main 的局部 palette 映射，并补上 ThemeManager 的正常 window 背景值，未启动完整应用。完整应用的 268×168 正反 Tab、Space/Down/Return 筛选与清除继续使用 `quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`。构建、应用回归及独立审查结果见 `docs/verification/p03g-filter-state-palette.md`。

P11f 新增精确单方法 opt-in `windowsTiltedOcrPersistsAndReopens`，仅 Windows Quick 构建、隔离测试 profile、系统剪贴板及桌面集成关闭时执行。`MPASTE_APPLICATION_CONTRACTS_FILTER` 必须精确为该方法名，另以 `MPASTE_P11F_PHASE=prepare` 与 `restore` 在同一全新 `--test-profile` 中分别启动两个独立进程。prepare 生成 1200×700 白底黑字 Arial 80px、中心顺时针 11° 的 `PASTE SAMPLE` 新图，将 `tilted-ocr-image` 正常保存到 `P11f-tilted-history` 与 `P11f-tilted-favorites` 后，仅经应用公共入口发起一次 Windows 本地 OCR。内存 backend、自动识别及主题由 guard 恢复，真实装载与完整服务索引就绪后读回应用实际写出的 v3 侧车，结果断言前保存输入 PNG、原 Result、像素摘要、指纹、词框及两份文件和侧车摘要。

restore 经正常轻量磁盘装载与索引就绪后打开真实 OCR 弹层，检查跨进程正文、词框、普通搜索命中与缓存路径零 OcrService 实例，并比较打开前后的侧车原始字节摘要。弹层查找 `SAMPLE`，分别在适应窗口与非默认缩放平移下保存实际 `grabWindow()` 帧及无叠框基准帧。按持久化词框映射出的场景多边形，在各边内部五个位置、2 DIP 邻域内寻找相对基准有变化且接近 accent 的实际像素，至少命中 12 处并覆盖三条边。固定证据为 `artifacts/p11f-input.png`、`p11f-prepare.json`、`p11f-restore.json`、`p11f-fit.png`、`p11f-zoom-pan.png`，另保留两张 baseline PNG。契约分区交付源码及定点静态检查，统一构建、两阶段隐藏运行与正式报告由主流程登记。正式结果见 `../../docs/verification/p11f-tilted-ocr-persistence.md`。

P11e 新增精确单方法 opt-in `windowsLocalOcrRecognizesSyntheticText`，仅 Windows 的隔离 profile、系统剪贴板关闭及桌面集成关闭时执行。临时内存 backend 设为 `OcrWindowsBuiltin` 并由 guard 恢复，以 960×180 白底黑字 `HELLO WORLD` 单图调用一次公共 `requestOcr`，等待预算 45 秒。一次请求内部会逐一使用已安装识别语言，按非空白 UTF-16 代码单元数量选择候选，严格更大才替换，同分保留现有枚举顺序，返回正文、词框和角度来自同一完整结果。结果断言前保留 `artifacts/p11-local-ocr-input.png` 与 `p11-local-ocr-result.json`，核对正文、完成次数、主线程回调、requestId、输入尺寸和像素摘要，以及非空词框的范围、顺序、四点有限坐标和图内非空边界。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=windowsLocalOcrRecognizesSyntheticText`。Quick Debug 构建 exit 0，单次真实本地识别含初始化清理共 3 PASS / 0 FAIL / 0 SKIP，635 ms。JSON 正文为 HELLO WORLD，Ready、614 ms、主线程单次回调、尺寸摘要与两个词框均通过。PID 54828 及观测到的 PowerShell/conhost 子进程均退出，OCR 临时目录残留为零。完整证据与单样本、倾斜叠框及原生边界见 `docs/verification/p11e-windows-local-ocr.md`。

P11g 将同一 `windowsLocalOcrRecognizesSyntheticText` 方法参数化为 `hello-world`、`chinese`、`mixed` 三行，固定正文分别为 `HELLO WORLD`、`剪贴板历史记录`、`Paste 剪贴板 2026`。每行各调用一次公共 `requestOcr`，沿用精确单方法 opt-in、隔离 profile、系统剪贴板与桌面集成关闭、45 秒预算、主线程单次回调、输入尺寸和像素摘要及词框范围检查。三图均为 960×180、64px、白底黑字，英文保留 Arial，中文及混合行使用宿主已注册的 Microsoft YaHei，绘制几何须完整落在图内。英文继续按 `simplified()` 精确比较 `HELLO WORLD`，中文及混合行先用 `simplified()` 归一 Unicode 空白，再移除归一后的分词空格，与固定源文字按相同规则处理后的结果精确比较。原始正文与词框完整保留，JSON 增加行名、源文字、请求字体、实际解析字体、字号、源文字几何和归一结果。英文保留 `artifacts/p11-local-ocr-input.png` 与 `p11-local-ocr-result.json`，中文使用 `p11-local-ocr-chinese-input.png` 与 `p11-local-ocr-chinese-result.json`，混合行使用 `p11-local-ocr-mixed-input.png` 与 `p11-local-ocr-mixed-result.json`。三行共用上述精确 FILTER。首轮中文与混合图暴露日语、中文同分时误选，P11g 将同分候选优先级改为 Windows 用户首选识别语言，其余同分保持原枚举顺序。最终 Quick Debug exit 0，三行含初始化清理共 5 PASS / 0 FAIL / 0 SKIP、1734 ms。倾斜图 prepare 相邻为 3 PASS / 0 FAIL / 0 SKIP、1799 ms，两组所属进程及观测子进程均已退出。首轮失败、根因、用户语言同分规则及独立审查见 `../../docs/verification/p11g-chinese-local-ocr.md`。

P10h 新增单组 `quickPlainTextEditorRejectsStaleRevision`，12 个数据行为 save-undo、disk-body、disk-current-noop、model-body、model-whitespace、disk-whitespace、disk-mime-formats、stale-light-header、metadata、noop-keeps-other-undo、legacy-api 和 invalid-revision。每行将双 text/plain 原始字节保存到 GUID 分类，经 S00a 的异步索引就绪前置条件后创建真实宿主，使用实际 `openText`、正文控件和 `submit` 检查 64 位十六进制打开版本及严格保存。正常编辑逐字节核对完整 MIME 与 Undo，元信息行在打开后经正常路径重命名、置顶，再更新磁盘时间和来源，保存及撤销均保留最新值。

冲突行覆盖磁盘正文替换、草稿恰为当前磁盘正文、物化模型正文变化，以及 fingerprint 相同的空白字节和 MIME 集合变化。打开前轻量 header 与磁盘已冲突时检查编辑禁用、空版本和可见错误。失败及无变化提交核对精确文件、原始完整 MIME、模型行与头字段，轻量模型保持未物化，已物化模型另核对原始载荷。真实编辑器保留草稿、来源双键、旧版本与错误，另一条目此前有效的 Undo 仍实际恢复精确 MIME。兼容行连续调用 session 旧签名及 host 三参数入口，原 QML 草稿随后拒绝过期版本。非法版本行覆盖空值、非十六进制、长度错误和格式有效但不匹配的版本，并检查严格 session 重载拒绝非法字节长度。

精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickPlainTextEditorRejectsStaleRevision`。两轮 Quick Debug 构建均 exit 0，独立 profile 的 hidden/offscreen/software 首轮中，本组 12 行与既有文本撤销、富文本组完整通过。旧文本编辑组补齐索引前提后，第二轮仅复验该组，3 PASS / 0 FAIL / 0 SKIP，176 ms。四组完整通过记录分属两轮，两个所属 PID 均退出。完整证据见 `docs/verification/p10h-plain-text-draft-revision.md`。系统剪贴板、原生输入与真实桌面仍待对应验收。

相邻 `quickTextEditorPersistsTheSelectedBoardAndCompleteText` 在构造宿主前，对 history 与 favorites 分别启动服务索引并等待 `isIndexReady()`，使其后正常新建条目的重命名满足当前索引门禁。原跨板、完整长正文、格式拒绝及检索断言继续执行。

P08c 新增单组 `originalPublicationKeepsExactSource`，八行数据为 missing、corrupt、no-origin、resident 与 v4–v7 offset。前三行将真实普通文本保存后轻读到 GUID 来源模型，分别删除原文件、截断原文件，或从真实字节轻读但不提供来源路径。在隔离 profile 的 Stared 与 Clipboard 中保存同 ID、不同正文的双诱饵，通过正常 `ClipboardApplication::requestItemClipboard` 请求原格式，等待失败通知恰为一次、成功回调零次、内存 publisher 零次调用。失败后核对来源模型顺序、行、ID、路径、指纹与未物化状态，以及原文件和两份诱饵的实际字节。missing/corrupt 随后将原字节恢复到同一路径，对同一模型条目重新请求并核对只发布原正文一次。

resident 行使用已驻留的文本、HTML 与含 NUL 的自定义二进制 MIME，来源路径为空，核对发布后完整原始格式字节。四个 offset 行复用 v4–v6 helper 和 v7 正常保存器，轻读后重写同一文件的更长头部，确认模型仍捕获旧 offset，再经同一应用请求核对原正文和自定义 MIME。旧版本文件名与头部 name 不同，断言轻读保持 canonical 文件名身份。成功和失败均核对原模型、文件字节与双诱饵保持可核对的状态，测试断言不调用 `rehydrate` 或私有导出函数。

精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=originalPublicationKeepsExactSource`。本组在 Quick 条件编译之外使用 Windows 内存 `PublicationBackend` 和 monitor double，全部前台、身份、sequence、ESC 与发布查询由合成值提供，target=0，未初始化 UI 宿主。Quick Debug 构建 exit 0，独立 profile 的 hidden/offscreen/software 执行连同初始化清理共 10 PASS / 0 FAIL / 0 SKIP，78 ms，所属进程已退出。完整记录见 `docs/verification/p08c-original-publication-source.md`。系统剪贴板、原生输入及真实接收应用仍待相应验收。

P06f 新增单组 `quickLocatedResultKeepsIdentityAcrossDeferredChanges`，使用真实 `QuickPanelHost` 初始化并显示面板，以 GUID 分类的三条历史和三条收藏合成数据形成全局查询。两个看板含相同 `shared` ID 的不同正文，收藏另有不同 ID 的历史内容副本。正常 `showSearchResultInBoard` 或按指纹解析的 `showSearchResultInHistory` 返回后，同步调用真实 `revealLocatedItem`，在其 `Qt.callLater` 执行前通过正常 `addOneItem` 插入或模型移动改变目标行，检查最新 current 和 lead 的完整双键、实际 currentItem 的双键、正文及列表焦点。

18 个数据行覆盖两个入口的插入、重排、目标删除、切到含同名 ID 的另一板、切板往返、查询改后清空、筛选条件往返、全局范围往返、隐藏重显、合成 IME 预编辑开始后取消、第二次成功或失败定位、主动 toggle/全选及编辑弹窗门禁。第二次成功定位额外核对延后队列仅产生一次 lead 变化，取消场景保持原 sentinel 卡片和预期 lead/焦点。两行通过实际全局结果卡片右键打开菜单，核对菜单双键与全局上下文、目标动作可见启用及其所属菜单。来源动作直接获取真实焦点，历史动作使用最多 menu.count 次真实 Down 导航，让菜单内部列表滚动到初始视口外的目标。动作焦点与 `activeFocusItem` 从 `action->window()` 所属的独立 `Popup.Window` 检查，真实 Down/Return 也派发到该菜单窗口；不读取主窗口的 `activeFocusItem` 作为菜单焦点。确认导航期间零次 triggered，再发送 Return，等待真实 triggered 恰为一次与菜单自然关闭，随后检查完整定位身份、正文及列表焦点。测试复用正常选择修剪排空延后队列，断言不读取定位代次，scope guard 负责隐藏宿主。

首轮执行为 19 PASS / 2 FAIL，两条失败均为原鼠标点击菜单夹具。日志显示动作几何在点击辅助函数 polish 时变化，其中历史动作的可见范围归零，原夹具缺少 triggered 观测。第二轮使用 Return 激活后为 3 PASS / 1 FAIL，来源菜单行通过，历史行在获取焦点前的视口可见断言失败。第三轮将历史行的视口检查放在真实 Down 导航之后，保留最终可见及完整定位断言，仅复验该行为 3 PASS / 0 FAIL / 0 SKIP，147 ms。18 个新增数据行的完整通过记录分属三轮，最终二进制仅复验历史菜单行。两轮失败及证据分析见 `build/p06f/menu-failure-analysis.md`，鼠标点击菜单定位仍待验证。

精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickLocatedResultKeepsIdentityAcrossDeferredChanges,quickJumpToHistoryRequiresMatchingContentAndKeepsFailedSearch`。本分区仅交付契约源码与指定文件 `git diff --check`，构建及独立 profile 的 hidden/offscreen/software 执行结果由主流程登记。系统剪贴板、原生输入、物理 IME、真实桌面和实体目标应用接收仍待相应验收。

2026-12-15 复核：最初 offscreen 菜单定位失败是测试拿主窗口的焦点项与 Popup.Window action 比较，并将 Down/Return 派发给主窗口；切到 action 所属菜单窗口后，合成目标身份及真实菜单输入在原生私有 Win32 桌面通过。offscreen 在 Popup.Window 关闭后若没有 `QGuiApplication::focusWindow()`，无法表达系统窗口焦点归还；此条件只跳过菜单分支的宿主卡片焦点结论，不跳过真实 action、菜单双键、触发次数、菜单关闭、搜索定位和正文断言。原生 Windows 私有桌面仍强制断言菜单 action 与定位后的卡片焦点。结果与证据位置由本轮交接更新。

P03f 新增单组 `quickHighContrastPaletteMapsAndRestores`，通过正常 `QuickPanelHost` 与 Main 的实际 `presentationTokens`，只向 token 的 `contrastPalette` 写入完整合成 map。普通文本、微信来源文本、浅色颜色与图片样本均带共同 `HC` 别名，正常搜索后在真实搜索框全选该文本。两套非默认浅底深字与深底浅字色板分别覆盖浅深主题，核对面板、普通与微信卡片的实际背景和文字像素、类型/时间/来源文字可见，以及搜索选择的 `palette.highlightedText`、`selectedTextColor` 和实际选择文字/背景像素。选中导航仅检查背景、边框颜色与宽度属性，并记录裁剪后的实际几何，导航边框像素归属与标题可见性仍待独立核对。颜色样本保留原色及黑色文字，稳定 ID、来源看板与原始 MIME 字节逐项保持。

每个主题完成合成色板检查后清空 map，核对普通与微信卡片、面板及相关 token 恢复到注入前的该主题配色，并比较根窗口 `palette.window`、`palette.toolTipBase`、`palette.toolTipText`、`palette.highlightedText` 四字段的原值恢复。保留两张 `p03f-high-contrast-light.png`、`p03f-high-contrast-dark.png` 合成截图。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickHighContrastPaletteMapsAndRestores`。契约分区交付源码与定点静态差异检查，构建及独立 profile 的 hidden/offscreen/software 动态结果由主流程记录。本组验证 token 注入路径，宿主原生 getter 与通知由独立静态审查核对，真实 Windows 高对比主题切换与物理 DPI 留待桌面验收。

P04l 仅扩展 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 与 `shortCardsKeepHeaderTimeAndBodyVisible`。常规组在同一正常宿主的文本、链接、图片、文件与颜色五张卡片上切换浅深主题，核对类型与时间的完整可见范围、横向互不覆盖、通过 `mapToScene(QPointF(0, baselineOffset))` 得到的基线位置，以及收紧后的标题区高度与正文视口间距。原类型正文、字面标题、来源、稳定身份、复制时间、共享时钟与精确 MIME 断言继续执行，保留 `p02c-types-light.png` 并新增 `p02c-types-dark.png`。

短卡组复用 268×168 正常宿主及其 184 DIP 宽卡片，将合成条目设为置顶，检查类型、时间、置顶与来源图标完整可见且按横向顺序互不覆盖，并核对同一文字基线、标题区与正文视口间距。浅深主题均检查同一 delegate，保留正文滚动与显示/隐藏/重显时钟断言、原 `p02a-short-card-body.png`，新增 `p04l-short-card-dark.png`。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=cardsUseTypeSpecificLayoutsAndLiteralTitles,shortCardsKeepHeaderTimeAndBodyVisible`。契约分区交付源码与定点静态差异检查，构建及独立 profile 的 hidden/offscreen/software 动态结果由主流程记录，真实桌面和物理 DPI 验收继续开放。

P14h 新增 `compressedLightTextPreservesUtf16AndStateTransitions` 与 `persistedLongLightTextKeepsModelsPreviewMergeAndMime`。前者直接构造超过压缩门槛的轻量长文，核对首 BOM、嵌入 NUL、跨 511/512 边界的代理对和未配对代理项，完整 getter、有界及负长度摘要、准确长度、尾词/元数据搜索、复制赋值和再次轻载，再验证 MIME 物化切换为新正文。计数 loader 确认轻量读取不物化 MIME，既有 `createLightweight()` 同时覆盖新接口。

持久化组使用有效 Unicode 长文和自定义二进制 MIME，核对文件/原始字节轻读的全文、指纹、同步尾词、Widgets 摘要/全文/长度、Quick 摘要、按模型顺序合并与 Widgets 正常异步大预览。最后逐字节核对 MIME 物化，另一个合成文件保留有效原头并将 MIME 格式数设为零，直接验证 `loadMimeSection()` 的完整缓存正文回退，以及原持久化文件字节。两组使用独立 profile、关闭系统剪贴板，构建及 hidden/offscreen/software 结果由主流程记录。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=compressedLightTextPreservesUtf16AndStateTransitions,persistedLongLightTextKeepsModelsPreviewMergeAndMime`。

S00a 为四项既有编辑契约补齐重命名前的索引条件。初始合成文件保存并 appendLoaded 后、构造宿主前，五个服务实例各调用 `startAsyncLoad(1, 0)` 并用 `QTRY_VERIFY(isIndexReady())` 等待完整索引。颜色组分别准备 history 与 favorites。服务级加载保留现有模型，同名首批条目由 appendLoaded 拒绝重复插入，图片组继续使用刻意设置的 2×1 轻量缩略图。原编辑、重命名、撤销、元数据、像素及精确 MIME 字节断言全部保留。

颜色与图片组通过菜单触发撤销后，使用 `QTRY_VERIFY(!canUndoItemEdit(id))` 等待 `requestItemEdit` 的 `Qt.callLater` 派发。该菜单路径要求面板窗口及 presentation 可见，并要求其他弹窗已关闭。图片组在宿主初始化后显式选择 history、显示面板并等待窗口可见。颜色组沿用已有显示路径，颜色编辑器的 sourceBoardId 清空等待发生在 onClosed 清理后，随后再派发撤销。撤销后的原始 MIME、像素及元数据检查继续执行。

四组一次运行的精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickTextEditUndoRestoresMimeAndKeepsLaterMetadata,quickRichTextEditorPreservesMimeAndRejectsStaleRevision,quickColorEditorKeepsSourceAlphaAndExactMimeUndo,quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo`。本分区交付夹具源码与定点差异检查，构建及隔离 hidden/offscreen/software 动态结果由主流程登记。

P07j 扩展 `quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus` 尾部既有缺失来源与两个内建同名正文诱饵夹具。在目标完整索引就绪后先调用单条 `addItemToBoard`，检查返回 false、中文失败状态与 Error、目标零行及空 `.mpaste` 文件集合，来源行的指纹、原路径和轻量 MIME 状态保持，原文件仍不存在。随后继续执行原批量成功/失败汇总与全部既有断言。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickPanelAddsCardToActiveCustomBoard,quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus`。契约分区仅交付源码与定点差异检查，构建和 hidden/offscreen/software 执行结果由主流程登记。

P03e（历史行为记录；当前覆盖见下方 P04au）将临时几何探针收敛为 `quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`。沿用单一主题与 268×168 合成窗口，通过真实点击搜索框和筛选按钮展开筛选区，检查三个 ComboBox 至少 120 DIP 宽、正文字区域和当前文本无截断，筛选行保持 24 DIP 且卡片列表与当前卡片至少 24 DIP 高。三个当天条目包含 ScopeA 文本、ScopeB 文本和 ScopeA 链接，首条带 `aliasunique`。从 `globalSearchToggle` 固定焦点起点后，实际 Tab 逐一进入类型、来源和时间，每次等待焦点与完整可见，再以 Space 打开真实 popup，检查其 contentItem 左右边界位于筛选视口内，并用 Down、Return 选择索引 1。宿主条件依次成为 Text、ScopeA、Today，结果数按 3→2→1→1 变化并核对末项身份。弹窗关闭后才继续 Tab，已启用的清除按钮及三个筛选控件均覆盖完整正反 Tab 揭示，最后 Space 清除恢复默认条件和三条结果。失败通过 scope guard 隐藏面板，独立 profile 仅保存一张 `p03e-narrow-search-filters.png` 与聚焦几何 JSON。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`。契约分区仅交付源码与定点差异检查，构建及 hidden/offscreen/software 动态结果由主流程登记，真实桌面、物理 DPI、多主题和其他尺寸待后续验收。

P04x 新增单方法 `widgetsDetailsHeaderKeepsLiteralSource`，在 Quick 条件编译之外复用隔离 QApplication 契约入口与 `sample()` 合成 Text 条目，通过真实 `ClipboardItemDetailsDialog::showItem()` 和 `auroraTitle` 覆盖三种来源。先以空来源取得当前语言的非空类型标题，再分别传入 `<b>Editor</b>` 与 `Code&lt;Lab`，逐字核对来源、分隔符与类型组合。每次显示后检查标题可见、`Qt::PlainText`，并与同字体、text、contentsMargins、margin、indent、wordWrap、alignment 的独立 PlainText `QLabel` 比较 `sizeHint()`，随后正常关闭，scope guard 负责失败清理和延迟删除交付。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=widgetsDetailsHeaderKeepsLiteralSource,widgetsPreviewHeadersKeepLiteralAliasAndSource`。本方法沿用单一主题与默认合成尺寸，构建及 Hidden/offscreen/software 执行结果由主流程登记，原生桌面、实际 DPI 和其他主题留待对应验收。

P04k 仅新增 `widgetsPreviewHeadersKeepLiteralAliasAndSource`，在 Quick 条件编译之外复用 QApplication 契约入口与合成内存 Text 条目。两次正常 `showItem` 分别覆盖带标签和实体的别名与来源名，以及空别名时的来源标题回退。每次等待实际 QTextBrowser 正文和对话框可见，再核对标题原文、副标题中的完整来源原文、两个 QLabel 的 PlainText，以及同字体、text、margins、indent、wordWrap、alignment 的独立 PlainText QLabel 的 sizeHint。无别名时还检查来源不重复进入副标题，每次检查后关闭对话框，scope guard 保证失败清理并交付已排队的延迟删除。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=widgetsPreviewHeadersKeepLiteralAliasAndSource`。源码与定点差异检查由契约分区交付，构建及 hidden/offscreen 执行结果由主流程登记。本组沿用单一主题和默认合成尺寸，真实桌面、物理 DPI、多主题和图片或富文本正文的预览仍待后续验收。

P07i 新增且仅新增 `quickPanelAddsSelectedSnapshotToCustomBoard` 与 `quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus`。菜单组先持久化两个看板中同名 ID、不同纯文本和富文本正文的来源，并经真实 deferred load 等待完整索引、完成信号与模型，再将目标自身条目一起纳入全局查询。通过实际 Ctrl+A、卡片右键与目标子菜单点击，核对三项标题、完整双键及展示顺序快照、混合来源时目标可见与归档目标排除。菜单打开后清除当前选择，点击仍消费原三项快照，最终显示 added=2/skipped=1/failed=0 和 Success。全部来自目标板的多选则排除此目标。目标文件逐项读回原始 MIME、别名、置顶、时间和来源应用，两个来源文件逐字节保持。

宿主组以八项快照验证传入顺序、重复完整双键只消费一次、不同双键同内容 Pending 跳过、失效来源和不支持图片的部分失败，以及 Text/Link/RichText/File 四类真实后台保存。开始返回 Started=4 时目标模型仍为空且提示为 Info，等待实际保存完成后核对 added=4/skipped=1/failed=2 和 Error。当前展示集合为空仍消费完整传入快照，先传入的收藏来源保留共享 ID，另一正文获得独立 UUID。后续检查已有内容与目标自身纯跳过、独立新请求仍 Pending 时的纯跳过提示、旧批次完成后不覆盖新提示，以及目标索引未就绪、内建/未知/非规范/归档目标拒绝。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickPanelAddsSelectedSnapshotToCustomBoard,quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus`。源码与定点差异检查由契约分区交付，构建和 hidden/offscreen/software 执行结果由主流程登记。单批真实磁盘部分失败、宿主/会话销毁及目标映射替换未另建夹具，既有 P07h 保存失败、身份、原始 MIME 和生命周期断言继续保留，真实桌面验收待后续完成。

宿主组末尾另加独立两项批次。GUID 来源经持久化、轻读并加入模型后删除源文件，直接核对来源行仍在且 MIME 尚未加载。在隔离 RuntimeProfile 的内建 `Stared/`、`Clipboard/` 中保存同 ID、不同正文的有效诱饵，逐项读回 MIME 并确认旧 `rehydrate` 会选中 Stared 诱饵。正常批量入口最终只复制另一有效来源，核对 added=1/skipped=0/failed=1、Error、原来源行仍在、目标精确文件集合与有效正文，并排除两份诱饵副本。scope guard 清理本批次的两个诱饵文件，原八项汇总与全部既有断言保留。

P05h 扩展 `emptySearchAndLoadingStatesFollowActualHost` 与 `quickSelectionKeysRespectTextFocusImeAndPopupScope`。空态组先调用真实 `scheduleSelectionPrune` 并等待完成，确认空模型的 current 为 -1、currentItem 为空，再通过正常首条插入验证 current 恢复为 0 且命中 `present`。无结果搜索、实际清除按钮和重载为空分别检查当前项恢复与清空。键盘组保留原输入与弹层断言，在无结果后恢复 `match`，核对四条结果、current 为 0 且命中 `key-0`，显式选择、anchor 和 lead 均为空。随后正常模型别名更新触发 dataChanged，分别验证无 lead 时有效 current 为 2 且命中 `key-2`，以及完整 `history/key-2` lead 与当前卡片保持。各轮通过 `selectionPruneScheduledChanged` 记录自然调度与完成，待 scheduled 为 false 后检查结果。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=emptySearchAndLoadingStatesFollowActualHost,quickSelectionKeysRespectTextFocusImeAndPopupScope`，源码与指定文件差异检查由契约分区完成，构建和 hidden/offscreen/software 执行结果由主流程登记。

P07h 扩展 `quickPanelAddsCardToActiveCustomBoard` 并新增 `checkedBoardCopiesPreserveIdentityPayloadAndOwnerBoundaries`。菜单组先将合成来源持久化，经正常异步加载等待完整索引、完成信号与两行模型后才初始化 QML 宿主，并检查过期来源仍为轻量 MIME。菜单组保留真实右键入口、成功提示、重复、无效或归档目标及过期保护，在新目标索引就绪后以同名普通文件阻挡空目标目录，检查接受请求后模型仍为空且提示为 Info，实际保存失败后为 Error，解除阻挡重试才新增行并显示 Success，同时逐字节核对来源文件和全部 MIME。会话组用 GUID 分类验证索引未就绪拒绝、两来源同 ID 不同内容连续复制、处理中按指纹去重、仅完整索引占用的身份与 Windows 大小写冲突，核对精确文件集合、重载与新会话中的原始 MIME 及元数据。该组同时检查 checked 路径不发 `pendingItemReady`、普通捕获立即入模型且随后正常发信号、回调所属线程、晚到结果保留新提示，以及宿主和会话销毁边界。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickPanelAddsCardToActiveCustomBoard,checkedBoardCopiesPreserveIdentityPayloadAndOwnerBoundaries`，使用现有隔离 profile 并关闭系统剪贴板，源码及定点静态检查由契约分区交付，构建和 hidden/offscreen/software 执行结果由主流程登记。取消检查沿用现有生命周期与晚到提示边界。

P04j 复用 `quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems`，将合成看板名设为 `<b>工作</b> &amp;`。通过原有菜单归档并实际打开归档列表后，在点击恢复前检查 `archivedBoardTitle:<boardId>` 的名称原文和 PlainText，并复用现有 `QQmlComponent` 模式，以相同 font、width、elide、wrapMode 的独立 PlainText `Text` 比较 contentWidth，容差小于 2 DIP。归档、菜单恢复及宿主 API 失败后重试恢复均重新读取 JSON 并核对标题原文，原会话、条目行数、导航回退和保存失败字节保留断言继续执行。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems`，源码和定点差异检查由契约分区交付，构建及 hidden/offscreen/software 执行结果由主流程记录。本组沿用单一合成窗口与主题，真实桌面、物理 DPI 和多主题视觉验收继续开放。

P04i 复用 `normalPhotoCaptionAndSwatchesRemainReadable`，在同一真实 Main.qml 宿主中切换浅深主题，保留完整图片说明、原五色色块正文至少 4.5 的对比度和透明色不透明 backing 检查，并加入与两种主题 ink 相同的 `#26262c`、`#f6f6f8`。通过正常 `clipList.forceActiveFocus()` 和 `searchField.forceActiveFocus()`，检查当前卡片的 current/keyboardFocused、内圈宽度 1/0，以及普通图片卡沿用 ink、颜色卡复用黑白 foreground。鼠标停在透明留边，实际 `grabWindow` 帧按 surface 比例采样内圈左边中段的 1.5×8 DIP 区域，入焦点须出现对比前景像素，失焦须清除前景并恢复 backing，避开文字与圆角。两张 `p04i` 截图保存主题同色色块的聚焦帧，主题由 scope guard 恢复。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=normalPhotoCaptionAndSwatchesRemainReadable`，源码及定点静态检查由契约分区交付，构建和 hidden/offscreen/software 执行结果由主流程记录。

P14g 新增 `asyncKeywordCancellationKeepsOriginalCompletionAndQueuedBoundary` 与 `quickKeywordSearchCancelsObsoleteFileScans`。服务组使用三个仅额外 XML MIME 尾词命中的小型持久化文件和一个空路径候选，检查预取消零文件读取、原 token 空集合完成，在 worker 的 `finished` 直接连接屏障后、GUI queued 结果交付前取消仍为空，以及取消后同一服务的三参数兼容调用完整命中。正常完整正文、长 MIME/HTML 与跨板同 ID 保护继续复用 `quickSearchFindsFullMemoryAndPersistedMime`、`persistedSearchScansLargeMimeAndHtmlAcrossTags`、`quickGlobalSearchKeepsDuplicateItemIdsScopedToTheirBoards`。

Quick 组包含替换查询、清空查询、切换范围、正在扫描看板刷新、其他看板刷新与销毁宿主六个数据行。两个看板各三个合成持久化文件，包含同名 ID、短纯文本头和额外 XML 尾词。清空查询且没有其他筛选条件时，预期集合由实际 `selectedBoard()` 生成，展示当前看板的三项；随后重新输入查询仍按已启用的全局范围搜索。读后 hook 的快照在旧扫描完成第一个文件后暂停，后续请求替换 hook 以独立计数。屏障期间推进正常事件循环跨过防抖，核对全板最多一个扫描；释放后检查取消行只读一个文件、其他看板刷新时旧扫描继续读完三个，原 token 完成、完整看板/条目结果身份、无旧命中回填，以及清空或销毁后新查询可继续。正在扫描看板刷新还先替换已读文件的 XML 尾词，防止旧命中重新出现。worker 屏障最多等待五秒，失败退出的 scope guard 在会话析构前释放。测试 hook 仅测试构建可用，并受隔离 test profile 和实际 offscreen 平台门禁保护。

精确新组筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=asyncKeywordCancellationKeepsOriginalCompletionAndQueuedBoundary,quickKeywordSearchCancelsObsoleteFileScans`，沿用关闭系统剪贴板与桌面集成的独立 profile。契约分区只完成源码与定点差异检查，主流程统一构建和 hidden/offscreen/software 执行后记录结果。取消检查发生在文件之间，正在读取的文件会完成，本组不测输入延迟或真实桌面表现。

P04h 复用 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 和 `shortCardsKeepHeaderTimeAndBodyVisible`。前者通过 Main 的正常 `displayTimeMs` 属性，在同一持久 delegate 上推进固定复制时间后的 59 秒、60 秒、3599 秒和 3600 秒，核对“刚刚”“1 分钟”“59 分钟”“1 小时”、稳定 ID、来源看板及模型和会话中的原复制时间。随后检查唯一共享 `cardTimeClock` 的默认 60000ms 与 repeat/running，将同一 Timer 间隔暂改为 10ms，等待实际 `triggered` 调度更新根时间和两张既有 delegate，再恢复 60000ms，沿用原类型卡片合成截图。

短卡组检查首次显示前停止、显示时立即刷新、隐藏后停止及再次展示时立即刷新。启动刷新用不超过 1000ms 的 QTRY 预算等待正常事件循环的首触发。在 268×168 合成窗口中通过正常时间属性核对“刚刚”和“2 分钟”的完整头部几何与无截断、正文滚动可达，并沿用原短卡截图。重新展示还检查同一 delegate、原复制时间和短卡时间完整可见。两组使用隔离 profile，源码和定点静态检查由契约分区交付，构建及隐藏 offscreen/software 的执行结果由主流程记录，真实桌面和物理 DPI 验收继续开放。

P05g 仅新增 `quickEditKeysUseStableItemTargets` 和 `quickEditKeysRespectFocusImeAndSelection`。前者先将真实纯文本与 HTML 合成 MIME 保存至 GUID 分类，再等待异步索引与载入完成，验证 F2 读取并保存已有别名、Ctrl+E 保存纯文本及 Ctrl+Z 从磁盘逐字节恢复原始 MIME。全局结果含两个看板的同名 ID，检查单项显式选择优先于当前行、富文本能力、实际右键并点击重命名/编辑/撤销菜单后的命中身份与原搜索焦点恢复，以及派发前重排、移除或过滤离开展示域后的稳定目标。既有 P05f 的快照精确键断言同步增加轻量 `alias`，保留原有身份断言。

后一组扩展既有 `selectionCommandProbeSource` 的编辑命令边界计数，使用真实 Main.qml 合成按键聚合搜索焦点、正文局部 Ctrl+Z、IME/preedit、查询尚未同步、弹层、空结果、多选/单选、额外修饰符、自动重复、图片忙门禁及取消后列表焦点。正文局部撤销先由真实按键产生可撤销输入，F2 额外检查零正文读取。probe 的合成条目仅用于 UI 派发计数，真实持久化与原始 MIME 由前一组覆盖。两组使用隔离 profile，不访问系统剪贴板，源码静态检查由契约分区完成，构建及 hidden/offscreen 执行结果由主流程记录，原生输入法、物理按键与桌面焦点验收仍待后续验证。

P04g 仅扩展 `liveThemeAndErrorRecoveryRefreshPresentation` 和 `quickPanelAddsCardToActiveCustomBoard`。前者在同一实际宿主中切换浅深主题，核对表面与当前 token 一致、加入 Paste Stack 的 Success/muted、发布失败的 Error/error，以及搜索清空后的 Info、空文案和隐藏状态，同时通过元对象读取 `statusIsError`。后者在真实右键加入菜单关闭后检查 Success 提示可见、指纹重复加入为 Info/muted、无效目标为 Error/error，保留来源数据和独立持久化保护。两组使用现有隔离 profile 与合成数据，保存带 `p04g` 标识的三张结果帧。源码扩展与定点静态检查由本分区交付，构建和执行结果由主流程记录。同文案切换语义的通知路径只做静态审查，现有公开 API 缺少低成本的动态复现入口。

P04f 复用 `quickPanelCreatesBoardFromChineseTitleAndPaletteWithoutPaste`，在实际创建的自定义空看板中检查当前右键加入提示、PlainText、完整可见几何与无截断，沿用原有失败重试、中文输入和零粘贴检查及空态截图。

P04c 扩展 `missingProviderImageShowsUnavailableInsteadOfBlank`，保留主预览失效断言，并在浅深主题依次设置空来源 URL、合成有效图标、非空失效 URL 和有效恢复。通过真实 provider 核对实际状态、互斥可见性、22/18 DIP 尺寸、右上位置及实际帧墨色，执行结果见 [P04c](../../docs/verification/p04c-source-icon-fallback.md)。

P04b 新增 `photoCardsKeepThumbnailEdgesAtDifferentHeights`，使用普通彩色四边缩略图和经过生产 `cardPictureThumbnail` 生成的透明留边长图，经真实 provider 与 QML 卡片，在浅深主题、238×240 和 238×104 局部窗口检查 painted 尺寸及实际帧边缘像素。短视口把采样位置揭示到视口约 85% 处，并核对头部位置及时间完整固定可见。相邻宿主回归沿用图片说明与短卡片正文契约，执行结果见 [P04b](../../docs/verification/p04b-picture-thumbnail-fit.md)。

P03d 扩展 `toolbarCapturesLightDarkAndInteractionStates`，先填已提交搜索文字再发送合成预编辑，覆盖浅深主题及 1440×360、300×200。检查清除、看板导航、新建文本的 enabled/内容透明度、被禁点击零命令、搜索与几何稳定，结束组词后恢复。导航正文的实际像素从完整墨色变淡后才保存禁用截图，结果见 [P03d](../../docs/verification/p03d-toolbar-disabled-feedback.md)。

P12d 增加两组复用 `HistoryExpiryFixture` 和既有 Windows 无删除共享句柄探针的业务契约。`explicitDeletionCommitsActualResults` 覆盖 standalone、Widgets 连续/分页入口的真实锁失败和重试、已匹配失败、去重部分成功、延迟保存、未物化同内容不同名副本、纯模型兼容及公开包装的通知/重复命令语义。连续和分页 Widgets 还以 A/B/C 合成条目验证选中 A 后从单项入口成功删除 B，磁盘与计数确认完成后选择 C。分页数据在 55 条合成历史上通过实际 Delete 入口验证失败选择、预览状态、卡片缓存、OCR pending 与页尾补入。`unfavoriteWaitsForCheckedCopyRemovalInBothHosts` 覆盖双宿主的历史/Favorites 来源、锁失败、保存暂缓、未物化副本及部分失败批量取消收藏，Widgets 还经现有菜单与 hover 控件验证失败星标和重试。源码实施与静态检查由切片工作树交付，实际构建和这些组的执行结果由主流程记录。

P12d 分页合成文件的修改时间与条目头时间一致，hover 夹具向实际列表视口发送显式 MouseMove，并在锁失败、保存暂缓和成功重试的按钮点击后分别核对请求信号数与稳定名称。

P02c增加文件名/数量、安全域名及磁盘轻MIME未加载断言；真实宿主验证类型布局、标题字面显示、原MIME/稳定ID与文件/链接图标实际像素。36/2 RED→38/0，Canvas异步绘制完成后保存类型截图；见[P02c](../../docs/verification/p02c-type-cards.md)。

ApplicationContracts编入测试主程序，通过--application-contracts在主窗口/IPC/桌面集成前执行，需要隔离profile并拒绝系统剪贴板许可。

`ApplicationContracts` 保持一个 `Q_OBJECT` 测试类和一次 `QTest::qExec` 注册；172 个槽的实现按模型/OCR、Widgets/持久化、会话/发布、卡片、Quick 面板、交互/预览与搜索/编辑分到独立翻译单元。筛选环境变量、原有槽顺序、单一 `application-contracts.txt` 输出和编译宏边界保持不变，共享夹具集中在 `ApplicationContractsSupport.h`；新增测试应在头文件声明，并放入对应责任域实现文件。

P12c 增加五项共享合成历史契约。`checkedHistoryExpiryKeepsLockedItemsAndRetries` 在 Windows 通过真实禁止删除共享的句柄覆盖 standalone、Widgets 连续视图与分页视图，先确认删除确实受阻，再检查部分成功、失败项文件与 OCR 侧车保留、选择、释放后重试及重建读取。`checkedHistoryExpiryHandlesMissingMainAndSidecarFailure` 覆盖主文件已缺失的幂等清理、侧车单独失败、主文件检查失败及收藏板和保留看板保护。`checkedHistoryExpiryDefersPendingAndInflightSaves` 使用数据行覆盖尚未启动与 in-flight 保存，验证本次暂缓、保存正常完成后重试及完成事件后条目保持已删除。

`checkedHistoryExpiryRestoresLockedSelectionAcrossPages` 复用同一合成夹具，覆盖未筛选、关键词筛选和类型筛选三行。53 个匹配条目跨越实际每页 50 条的边界，正常 `addOneItem` 捕获删除第 50 个可删过期项，另三个锁定过期项保留。验证原选中项从筛选位置 50 移到 49 后加载第 1 页并继续选中，且总页数仍为 2。筛选数据行额外包含三个更靠前的非匹配颜色条目，使完整索引位置与筛选坐标不同。

`checkedHistoryExpiryWaitsForIndexAndRawApplication` 覆盖 scanner 和 raw 的排队 GUI 回调、raw 缓冲与同步信号重入阶段。唯一辅助接口 `waitForHistoryReadWorkersForTest` 同时受 `MPASTE_BUILD_TESTS`、隔离 test profile 和 offscreen 门禁限制，5 秒总预算内仅等待 worker 计算完成，GUI 应用仍由契约控制交付。新组与既有 `captureAppliesRetentionAndPreservesPinnedAndFavoritesInBothHosts` 共同验证自动过期清理。执行结果由主流程构建和隔离契约记录提供，普通删除及取消收藏的业务契约见上述 P12d 说明。

Windows入口契约还验证原生剪贴板检查缺少显式系统许可时立即退出2，且不创建设置或启动宿主。真实跨进程MIME检查使用独立的显式入口，说明见 `tests/windows/README.md`。

全平台契约入口也覆盖 Windows 虚拟键映射的纯函数规则，验证 F1/F12/F24、常见导航键和未知键，不注册系统热键或注入输入。

OFF也测共享会话、稳定ID/MIME、Widgets兼容/宿主参数；ON增加安全角色、QAbstractItemModelTester、缓存失效/容量、独立窗口、预编辑保护、失败保留和真实main子进程。

P02a增加底部矩形负坐标/大屏无宽度上限/极小工作区/空区域、苹方别名及已安装回退策略、无边框透明宿主、Quick字体传播且Widgets全局字体不变、显示后360高度校正。固定合成样本输出深浅色1440×360和300×200 PNG，先等Quick实际surface完成尺寸更新；268×168窗口另用真实Quick滚轮事件把正文滚入内容视口，并确认相对时间仍固定显示在头部。这些不证明原生任务栏/DPI/IME/前台恢复。字体数据库缺少苹方的offscreen使用原有msyh.ttc回退，不能称为原生苹方截图。见[P02a](../../docs/verification/p02a-panel-typography.md)。

审查回归覆盖真实55条磁盘历史的第二页捕获、索引完成后单次启动采集、共享过期清理（保留置顶/收藏）、实际Main.qml搜索焦点Shift+Enter参数，以及轻量磁盘图片的单次后台缩略图读取。持久化场景使用唯一板块名，重复CTest保留旧证据且互不污染。QML命令探针只替换发送边界，不改真实UI事件路由；初始采集monitor只替换OS输入边界。

P02b在同入口增加导航完整ID/元数据、真实点击后的模型切换、搜索展开/清除与预编辑保护、两次Enter模式、深浅色悬停/焦点/按下截图，以及1440/800/300/268宽度的裁切与横向滚轮可达测试。新测试先在旧实现观察到27通过/5失败；后续31/1定位为QtTest点击虚拟时钟与wheelEvent墙钟混用，Flickable收到倒退时间而拒绝事件。窄屏滚轮工具统一使用QtTest鼠标时钟，将QWheelEvent送入真实QQuickWindow，未修改产品或放松完整可见/实际点击/完整ID断言。一次审查增加4个行为回归：正反Tab揭示焦点且不切组、Space完整ID、收起搜索Backtab边框、标题/提示字面标记及真实image provider零请求；32/4 RED→最终Quick36/0，Widgets14/0。命中/裁切使用item几何而非空TextInput的文字boundingRect，输入前排空布局队列；字面显示与独立Quick PlainText按同一宽度/省略规则比较。见[P02b](../../docs/verification/p02b-toolbar-navigation.md)。

P02f曾验证全宽槽位分配；P02f2按后续截图反馈将搜索、导航和收起恢复为居中组合，覆盖1440/800/300/268 DIP、搜索展开、长名称有空间时完整呈现，以及无状态时隐藏底部快捷键说明。截图451×44是裁切像素且缺少DPI元数据，不据此推断实际DIP。详见[P02f2验证](../../docs/verification/p02f2-toolbar-centered-labels.md)。

P02f1为Quick激活/延时隐藏加入纯策略契约：应用尚未在本次显示周期激活时不因ApplicationInactive而隐藏；激活后离开才允许隐藏；重新显示后的周期令旧隐藏timer失效。该策略用于Windows日常桌面集成路径，默认离屏profile不注册托盘/桌面状态监听。

--ui=quick --quick-host-smoke --test-profile <独立目录>只用于Quick测试构建：存三条合成样本，走真实启动/异步载入，截图、记录artifacts/quick-startup.json后有界退出。断言零Widgets顶层窗口、原始MIME、三行及系统剪贴板关闭，不注册热键或原生粘贴。

Windows隔离offscreen启动注册系统msyh.ttc再按正常规则选字体；日常原生路径不变，缺字体时字形契约失败。输出application-contracts.txt及PNG不替代真实IME/前台/读回，见[P02](../../docs/verification/p02-qml-adapter.md)。

## P02d状态回归补充

应用契约覆盖历史/收藏/搜索/装载空态、实时主题、透明色前景、真实provider失效回退、无标题同站链接可辨识、即时取消动效，以及深浅色/宽窄短面板合成矩阵。逻辑缩放用QT_SCALE_FACTOR=1.25/1.5/2独立profile运行；抓图按实际surface换算坐标，点击前polish位置器，滚轮统一单调时钟。短卡片回归验证正文可滚入内容视口且头部相对时间保持可见，不以隔离渲染冒充物理DPI/IME/前台验收。

P02f3响应用户实机截图中的中文板块标题省略：契约同时覆盖426×200窗口（390 DIP工具栏、搜索收起）与240×200窗口（204 DIP工具栏、搜索展开），断言剪贴板和收藏标题均不触发Text.truncated、选中按钮完整位于导航视口内且控件组合仍居中。窄窗口会先收缩空搜索栏为当前板块让出自然宽度；超长自定义标题仍受视口约束并可横向滚动。测试保留两种布局合成图，仅证明隔离渲染，不替代日常系统字体与DPI检查。

P02f5单标记原生剪贴板入口的CLI参数、空标记拒绝和复用profile摘要不匹配行为，仅在Windows Quick测试构建下运行。复用profile的测试使用隔离临时路径和offscreen Qt平台，验证失败前不创建设置或样本，不写系统剪贴板；标记参数同时覆盖缺值、空值、重复、非唯一格式及脱离smoke入口。

P07a两项真实Main.qml契约quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste、quickPanelCreatesBoardFromChineseTitleAndPaletteWithoutPaste覆盖268×168 DIP加号Tab/Space、可访问名称、取消及Escape层级、空名称Enter/Shift+Enter隔离、中文IME预编辑保护、八色点选、中文名称/颜色落盘、动态导航选中及自定义空态。用临时路径目录阻塞真实原子保存，断言失败后名称/颜色/选择保持、状态可见及移除阻塞后Enter重试成功；publicationFailed和pasteRequested均为零。原工具栏几何契约改为检查最右加号。隔离截图只证明QML布局，不代表原生IME/Alt+V/失焦桌面验收。

P04y 仅扩展现有正常新建与取消方法 `quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste`，沿用当前单主题及 268×168 DIP 小窗。在名称字段焦点下抓取默认已选首色，再用真实 Tab、移出和 Backtab 返回，检查 24 DIP 外尺寸、4 DIP 内缩与 1 DIP 内圈、首色选中状态和 `selectedColor` 保持。每个实际窗口帧通过 `QQuickWindow::grabWindow()`、`mapToScene` 和窗口 DPR 裁出同一首色色块，比较避开选中点及外边框的左侧内圈区域，要求进入焦点后像素变化、移出恢复，同时核对中心选中点仍为 `#15151b`。`QTRY` 等待实际帧，四张色块 PNG 为 `p04y-selected-color-idle.png`、`p04y-selected-color-tab.png`、`p04y-selected-color-out.png` 和 `p04y-selected-color-backtab.png`。Space 经 `QSignalSpy` 检查首色 `clicked` 恰为一次及原色值保持，恢复名称焦点后继续既有八色导航、取消及 Escape 层级，`pasteRequested` 和 `publicationFailed` 均保持零。精确筛选沿用该方法名，构建及隔离 Hidden/offscreen/software 执行结果由主流程登记。

P07k 在同一方法的 P04y 四阶段后补充颜色单选契约。首色 Space 后要求 `clicked` 恰为一次，`checked`、实际中心选中点和聚焦内圈保持。一次 Tab 到第二色后，连续两次 Space 分别要求 `clicked` 恰为一、二次，每次均检查第二色值、唯一 `checked`、实际中心点与聚焦内圈；鼠标再次点击同色要求计数恰为三次且单选与中心点保持，焦点像素随实际内圈可见状态核对。第二色使用同一局部抓图 helper 和选择前基准帧，恢复名称焦点后继续原八色 Tab、取消与 Escape 流程，重开时检查首色及唯一选中恢复。构建和该方法的单主题隔离执行由主流程登记。

P07a键盘回归还覆盖裁切视口外的长标题自定义板块：点击搜索后焦点必须落在搜索框，单次Tab必须让目标按钮立即获得焦点，随后焦点揭示将按钮滚入视口且不改变选中板块。失败诊断记录activeFocusItem、委托实例、ListView宽度/内容宽度/滚动位置；测试不重发按键或用延长超时掩盖焦点链缺口。

P07b 的 `quickPanelEditsCustomBoardTitleAndColorFromContextMenu` 使用真实 Quick 导航按钮和隔离元数据文件。内建板块右键显示新建文本、Stack 和设置等通用操作，隐藏自定义看板的编辑与归档。自定义板块右键可打开编辑表单。契约检查中文名称及调色板颜色更新、当前选择/会话/规范 UUID 保留、重名和原子保存失败不改磁盘与导航、失败保留输入且恢复路径后重试成功，以及新宿主重新读取已保存值。早期 Quick ON offscreen 定向契约为 3 passed/0 failed，未覆盖 EmEditor、日常窗口或系统剪贴板。原始记录见 [P07b 验证](../../docs/verification/p07b-edit-pinboard.md)。

P02f6的`sourceApplicationCardsUseStableAccessibleBrandTint`使用真实QML卡片与合成图标，验证微信/WeChat/Weixin名称在不同图标下同色、深浅主题文字对比、未知来源类型色回退，以及颜色卡保留真实色值；离屏图片保存于独立测试profile，不打开桌面窗口。

P02g的`entranceMotionNeverDelaysHideAndCanBeDisabled`与`dismissalMotionCanReverseBeforeNativeHide`覆盖普通隐藏动画、系统关闭动画时即时隐藏，以及Alt+V在隐藏动画中反向唤起。两者用隔离offscreen QML窗口，不涉及日常桌面、EmEditor或系统剪贴板。

P07c的`quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems`使用版本1初始元数据和临时元数据路径，通过真实Quick窗口及Main.qml菜单归档、从创建对话框打开归档列表并恢复固定UUID的自定义看板；随后覆盖原子保存失败与宿主API重试。测试检查导航回退、元数据v2状态、会话指针及条目行数。归档菜单由真实工具栏编辑意图信号打开，实际右键到菜单的事件链由P07b定向契约验证。P07c单项最终日志为3 passed/0 failed；构建、日志路径和不覆盖的桌面验收见[P07c验证](../../docs/verification/p07c-archive-pinboards.md)。

P05a契约覆盖Main.qml卡片焦点下Alt+1至Alt+9映射、Shift组合纯文本命令、搜索焦点/IME预编辑不触发和越界无操作；独立宿主契约检查当前搜索结果到稳定条目ID的映射。QML同时对对话框和上下文菜单设置拦截门限，未由本契约单独打开验证。使用Quick离屏窗口、合成条目和命令探针，不调用真实粘贴发布或系统剪贴板。

P07d的`quickPanelReordersCustomBoardsAndPreservesArchivedEntries`在全新临时目录写入交错的三项活动板块和一项归档板块，通过离屏Quick窗口与工具栏编辑意图打开上下移菜单，验证两次移动、两端禁用、JSON次序及归档槽位、选择/会话/Clipboard与Favorites条目稳定、非法ID/方向拒绝和原子写入失败不改状态。Quick ON构建和定向离屏契约通过，真实桌面交互与视觉未在该切片中验收。

P07e的`quickPanelAddsCardToActiveCustomBoard`通过隔离Quick窗口的卡片右键菜单，把Clipboard条目复制到活动自定义看板。契约覆盖目标菜单、原始MIME/别名/置顶元数据、来源与目标数据、指纹去重、非法或归档目标、独立`.mpaste`路径和历史过期边界；验证状态见[P07e](../../docs/verification/p07e-add-items-to-pinboards.md)。

P07f的`quickCardCanBeDraggedToActiveCustomBoard`通过隔离Quick窗口将卡片拖到活动自定义看板导航项，验证复用宿主归类命令、目标持久化和来源条目保留。内建、归档及来源自身不是有效目标；验证结果见[P07f](../../docs/verification/p07f-drag-cards-to-pinboards.md)。

P07g的`quickPanelReordersCardsAndPersistsCustomBoardOrder`通过离屏卡片拖放验证目标左/右半区插入、稳定ID排序、旧v1/v2读取兼容、过期ID跳过、无效目标拒绝、元数据提交失败时模型和文件保持不变，以及异步重载恢复顺序。契约同时比较条目 `.mpaste` 文件字节，确认重排不改原内容与时间戳；未打开桌面窗口或访问系统剪贴板。构建、结果和限制见[P07g验证](../../docs/verification/p07g-reorder-pinboard-items.md)。

P08a在同一Quick离屏契约中验证文本、富文本和仅URL MIME的链接按看板模型顺序以空行组合，Ctrl+点击两张卡片后按Enter将稳定条目ID送入多选纯文本发布命令。只替换最终发布边界，不访问系统剪贴板或真实目标窗口；结果见[P08a验证](../../docs/verification/p08a-multi-select-paste.md)。

P05f 新增 `quickSelectionRangesFollowStableDisplayedIdentities` 与 `quickSelectionKeysRespectTextFocusImeAndPopupScope` 两组聚合契约。前者通过真实 Host 的安全快照和 Main.qml 断言正反范围、键盘扩展收缩、Ctrl 锚点、视口外行、混合类型、插入/删除/重排修剪、同 ID 不同看板身份与筛选/切板清空，再复用合成命令探针核对本地及全局消费参数的展示顺序。后者用真实 Shift 点击检查单次意图，并覆盖列表 Ctrl+A、修饰符精确匹配、边界、搜索框与编辑器文本选择、IME 预编辑与提交同步、弹层和空结果。共享命令探针补充 selectionEntries 快照接口，并显式关闭 localRelatedItemsEnabled 以提供弹层布尔绑定的宿主字段，原 focusedSearchRoutesShiftEnterToPlainTextCommand 使用同一探针。精确过滤值为 `quickSelectionRangesFollowStableDisplayedIdentities,quickSelectionKeysRespectTextFocusImeAndPopupScope`。构建和这两组契约由主流程在正常 Debug 构建后执行并登记结果，物理 IME、原生桌面和目标应用接收留待相应验收。

P04a复用`cardsUseTypeSpecificLayoutsAndLiteralTitles`核对右上图标和固定底部来源元信息，并检查常规卡片比例，类型与时间现按 P04l 的同行基线及正文间距契约检查。`previewLoadingAndUnavailableStatesAreVisible`覆盖图片状态底色，`quickPanelCapturesFixedLightDarkAndNarrowLayouts`覆盖浅深主题与300×200短窗。最终 Quick ON 离屏结果见[P04a验证](../../docs/verification/p04a-quick-card-layout.md)。P03c 在该固定截图契约中补充上缘握柄的表面内定位、默认隐藏、悬停显现、按住变色和离开隐藏断言，等待实际像素后保存悬停截图，原高度命中区与工具栏上边缘保持一致。结果见[P03c验证](../../docs/verification/p03c-resize-grip.md)。

P06a的`persistedSearchScansLargeMimeAndHtmlAcrossTags`只构造隔离 `.mpaste` 样本，确认超过 2 MiB 的文本载荷尾部及 HTML 内联标签间短语可由磁盘搜索找到；不打开桌面面板或访问系统剪贴板。

条目编辑、回到历史、暂停采集与组合粘贴使用隔离 profile 和合成 MIME 运行。条目编辑契约从持久化文件重新读取别名和原文。

P12a 的 `legacyHistoryVersionsReadAndRewriteToVersionSeven` 使用隔离生成的 v4、v5、v6 `.mpaste` 文件，核对历史字段默认值、正文和自定义 MIME，再写为 v7 并重新读回。此共享契约已在 Quick 与 Widgets 测试构建中验证，见 [P12a](../../docs/verification/p12a-legacy-format-roundtrip.md)。

P12b 的 `startupPreservesEveryCopyWhileHistoryIndexBuilds` 在历史索引未就绪时送入三条合成复制，验证索引完成后均按捕获顺序进入历史（最新项显示在最前）且文件落盘。旧实现的 RED 结果及 Widgets offscreen 隔离契约见 [P12b](../../docs/verification/p12b-startup-capture-queue.md)。

P13c 的 `captureExclusionPreferencePersists` 在隔离设置 profile 中切换捕获排除偏好并检查 `privacy/excludeFromCapture` 落盘，不打开桌面窗口或调用系统剪贴板。

P14a 的 `widgetSearchFiltersLargeLightweightHistories` 生成 100、1,000 和 10,000 条各含 1 KiB 正文的轻量条目，验证代理过滤的实际结果及别名/标题/网址大小写不敏感匹配，并记录逐条复制扫描和模型代理筛选耗时。`widgetSearchPaginationUsesFilteredProxyRows` 通过仅三条稀疏匹配的嵌套代理确认第二页以筛选结果行号分页。结果为同进程合成微基准，不代表全量 UI 帧率或真实历史打开时间。

P14e 的 `persistedSearchPerformanceBaseline` 只接受 `MPASTE_APPLICATION_CONTRACTS_FILTER=persistedSearchPerformanceBaseline` 的精确单方法筛选、`--ui=quick --application-contracts --test-profile <独立绝对目录>`、关闭系统剪贴板和桌面集成的隔离 profile。普通全契约会 QSKIP 此大型矩阵，即使环境中残留性能参数。`MPASTE_PERFORMANCE_PHASE` 只能为 `prepare` 或 `measure`，`MPASTE_PERFORMANCE_SIZE` 只能为 `100`、`1000` 或 `10000`。每个规模使用新的 GUID profile，先运行准备进程，再以同一 profile 运行独立测量进程，三个规模串行。Windows 的隐藏 offscreen/software 启动、进程采样、超时和输出目录由 [性能 runner](../../tools/windows/README.md) 管理。

准备阶段使用正常 `LocalSaver` 写入确定性的 `p14e-v1` 混合历史。每 100 项按固定位置包含 98 项 1024 字节 ASCII 文本、1 项 2098176 字节 `text/plain` 长文、1 项 1200×900 RGB32 图片与 96×72 缩略图。ID 为 `p14e-000000` 起的六位索引，固定 UTC 基准减每项 1000ms 同时作为条目时间与文件修改时间。每组第 0 项正文前缀带摘要查询词，第 98 项长文最后包含磁盘尾部查询词，所以长文均排在首批 40 行之后。清单记录生成算法、全部 MIME 类型的字节数和 SHA256、每项持久化文件大小和 SHA256、三类计数与字节汇总，以及按 ID 和文件摘要顺序计算的整体 SHA256。

测量阶段核对清单参数、查询、文件身份、大小、修改时间和清单整体摘要，再调用正常 `loadFromSaveDirDeferred()` 并等待真实 `deferredLoadCompleted`。`loadMilestones` 记录首批 `itemsLoaded` 后的 40 行与 `indexReady` 时的状态，`load.end` 记录完整 deferred load 后已物化的全部行。测量前释放解析后的完整清单。其文件缓存保留，准备阶段写入和清单预检均可能影响系统缓存状态。`loadMs` 从提交正常 deferred load 到完成信号观测计时。

摘要命中、磁盘尾部命中、无命中各执行 1 次预热和 10 次记录，统一经过 `QuickPanelHost::setSearch()` 的正常 120ms 防抖。每次先清空查询并确认恢复全量行，再提交新查询，等待本轮精确递增 token 的 `keywordMatched`，随后逐项核对磁盘返回集合及完整宿主结果的看板 ID、条目 ID 和数量。摘要结果为每组第 0 项，磁盘尾部结果为全部长文，无命中结果为空。空模型本身不能结束无命中计时。真实长文仍完整保留在轻量 header 的 `normalizedText`，因此结果可能早于磁盘完成可见，记录的 `elapsedMs` 以完整磁盘查询完成信号为终点。`rawMs` 保留 10 个记录样本，nearest-rank 的 `p50Ms` 为排序第 5 项，`p95Ms` 为第 10 项。

同一 profile 的 `artifacts/performance-dataset.json` 和 `artifacts/performance-result.json` 均含 `schemaVersion=1`、`datasetVersion=p14e-v1`、`size`、`passed=true`，`phase` 分别为 `prepare` 和 `measure`，只有阶段全部成功才提交最终文件。dataset 另外包含 `parameters`、`queries`、`types`、`items`、总字节及摘要，result 另外包含 `loadMs`、`loadMilestones`、三类查询的 `runs/rawMs/p50Ms/p95Ms`、八个 `stages` 快照以及缓存与测量端点说明。`artifacts/performance-events.jsonl` 严格只有 `phase/event/utcMs` 三个字段，四阶段依次为 `load`、`idle-before`、`search`、`idle-after`，每阶段各一条 `begin` 和 `end`，UTC 为数字毫秒。两个 idle 阶段各通过正常事件循环隐藏等待 1000ms。

每个阶段快照只通过已物化模型行的 `itemPtrAt()->isMimeDataLoaded()` 观察 MIME 驻留，记录索引、行数、待载入数、已加载与未加载 MIME 行数。探针不为统计读取载荷，契约要求这些阶段的 MIME 已加载行数保持为零。宿主直接使用正常 session/model/filter 路径，测量期间不初始化 QML 窗口。CPU、Working Set、Private Bytes 及原始 50ms 采样归 runner 汇总，正式结果与原生交互边界记录在 [P14e 验证](../../docs/verification/p14e-persisted-search-baseline.md)。

P14f 的 `persistedPanelPresentationBaseline` 只接受精确单方法 FILTER、`PHASE=measure` 和 `SIZE=100|1000|10000`，要求 `--ui=quick --application-contracts --test-profile <独立绝对目录>`、实际 offscreen 平台、`QT_QUICK_BACKEND=software`，并关闭系统剪贴板和桌面整合。普通全契约会 QSKIP。每档沿用原 `persistedSearchPerformanceBaseline` 的独立 prepare 进程和原 `p14e-v1` 数据，测量进程核对完整数据参数、profile、不同 PID、全部有序 ID、文件集合/大小/固定修改时间及清单摘要，再释放完整清单。文件内容不重新哈希，首项预期的 1024 字节正文及前 512 字符由确定性算法直接构造，并与清单中的原文摘要比对。

探针依次构造 session/application/host、计时 `host.initialize()`，再从 `application.loadFromSaveDir()` 提交前开始首显计时，按程序 `--show` 路径的零延迟 timer 调用 `showPanel()`。此前没有载入历史。`firstShow.elapsedMs` 只有一个原始样本，另记实际显示入口偏移，首批 `itemsLoaded` 的 40 行、`indexReady` 和完整 `deferredLoadCompleted` 的单调时钟及模型状态。等待正常全量载入与空收藏板完成后，进行十次重显。每次先确认实际窗口和 presentation 都完全隐藏、全量模型/索引已就绪、没有查询与显式多选，再从 `showPanel()` 提交前开始计时。`reshow.runs/rawMs` 保留十个原值，nearest-rank p50 使用排序第 5 项、p95 使用第 10 项。

可读终点要求第零行模型与当前 delegate 都命中 `history/p14e-000000`，模型和正文 Label 均精确等于预期的 512 字符。正文、卡片、Flickable 和窗口的实际可见交集向内缩 1 DIP 后至少为 32×12 DIP。观察以约 16ms `qWait` 推进正常事件循环，不调用 `forceLayout` 或 `ensurePolished`。实际 `grabWindow()` 图像按捕获宽高和窗口逻辑尺寸映射正文区域，至少 24 个像素须满足 alpha≥240、与正文前景色各 RGB 通道差≤32、与卡片背景至少一个通道差≥64，墨迹跨度至少为 8×3 像素。报告逐次保存身份、精确正文匹配、可见区域、捕获尺寸/缩放、前景色及墨迹计数。

计时到实际像素检查通过后取值，包含观察等待、捕获、像素检查和载入里程碑观察开销。每次记录尝试数、捕获次数、累计捕获/像素检查/整体检测成本、前次观测时间及实际观测间隔，汇总检测总成本。PNG 只保留首显与最后一次重显两帧，并在最终隐藏和正常事件循环空闲 1000ms 后编码保存为 `presentation-first-show.png`、`presentation-last-reshow.png`。动效偏好使用正常软件后端门禁，探针只记录实际 `animationsEnabled` 与 `motionEnabled`。原始平台环境、窗口/屏幕几何、DPR、主题、选择/查询/载入状态及全部已物化行的 MIME 驻留均进入结果，阶段快照要求 MIME 已加载行数为零。

输出 `artifacts/presentation-result.json` 共享 `schemaVersion=1`、`datasetVersion=p14e-v1`、`size`、`phase=measure`、`passed=true` 外层字段，并增加 `initializeMs/loadMs/loadMilestones/firstShow/reshow/stages/detectionTotals/screenshots/cleanup`。最终 JSON 和 PNG 均在计时阶段之外写入。`presentation-events.jsonl` 严格按 `initialize`、`first-show`、`load-rest`、`reshow`、`idle-after` 的顺序各写一条 begin/end，共十条，字段只有 `phase/event/utcMs`，UTC 为数字毫秒。runner 负责独立进程退出检查和 CPU、Working Set、Private Bytes 的原始采样，短阶段资源样本不足时保留 null。结果覆盖离屏软件呈现和保留文件缓存的函数内加载/显示区间，函数入口以前的 QApplication、字体和主题初始化不计入，原生桌面合成与进程冷启动须另行测量。实际结果见 [P14f 验证](../../docs/verification/p14f-panel-readable-baseline.md)。

P12 的去重、保留保护、MIME、懒加载、旧格式迁移和重启读回证据已汇总为 [P12 验收映射](../../docs/verification/p12-history-capture-integrity.md)。

P14i 新增 `quickImagePreviewBlocksGesturesWhileOriginalLoads`，直接创建真实 `PanelImagePreview.qml` 和图片 provider，以 Ready 缩略图配合注入的 `imageLoading=true` 保持原图等待。成功与失败回退两轮分别检查适应窗口、100% 按钮、实际滚轮、左键拖动及直接 `showOriginalSize`/`zoomAt` 调用均不改变缩放和平移。`resetView` 在等待期间仍复位。正常换入合成原图或设置读取失败并保留缩略图后，核对实际来源、提示状态及恢复的原尺寸、拖动、滚轮和适应窗口操作。拖动中重新进入等待后停止平移，关闭清空来源并复位。保存四张加载/恢复实际帧，使用独立 profile、hidden/offscreen/software，后台磁盘等待时序与原生桌面仍由相应验收覆盖。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickImagePreviewBlocksGesturesWhileOriginalLoads`，正式结果见 `../../docs/verification/p14i-image-loading-interaction.md`。

P10b 的 `quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests` 检查内存和磁盘图片的原始像素、预览关闭后的缓存释放，以及关闭前已发起的后台读取结果失效。`quickOriginalImagePreviewZoomsAndPans` 通过真实 QML 图片视口验证原尺寸、拖动、滚轮缩放、适应窗口及短窗操作可达。均使用离屏窗口和合成数据。

P11b 的 quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible 使用同 ID、不同看板和内容的合成图片侧车，验证缓存来源、QML 纯文本与查找、复制失败保留结果、短窗和关闭清理。quickOcrSidecarRefreshesActiveSearchAndRejectsStaleFingerprint 验证正在查询时侧车更新、过期指纹拒绝和旧侧车兼容。仅运行离屏缓存路径，系统 OCR 引擎和系统剪贴板均未访问。

P04d 扩展前一项契约，在无匹配查找后检查实际 `ocrResultFeedback` 显示复制失败，Windows 还检查复制中与取消状态覆盖旧提示。随后重新查找及 300×200 短窗反馈几何保持可用，并保存正常与短窗两张合成截图。

P04e 的 `settingsButtonsSupportKeyboardFocus` 使用隔离配置，在浅深主题发送真实 Tab、Shift+Tab、方向键与 Space，检查六个侧栏按钮的可达性、切页和三个主题按钮切换。Qt 互斥组只保留一个 Tab 入口，组内使用方向键移动并激活。契约同时比较聚焦/失焦边缘像素、180×40 DIP 侧栏尺寸与 28 DIP 主题按钮高度，并保存四张合成截图。结束恢复原主题值。

P04m 仅扩展同一 `settingsButtonsSupportKeyboardFocus` 组，在任何开关获得焦点前核对全部实际 `ToggleSwitch` 的 `TabFocus` 与 44×22 DIP 尺寸。通过现有侧栏进入通用、隐私与文字识别页，Windows 的六个开关中自启动继续保持测试 profile 原有的禁用与关闭状态，其余五个分别检查真实正反 Tab 可达性。非 Windows 沿用五个开关、四个启用项的现有页面组成。

浅深主题均在相同 checked 与 hover 条件下，采样轨道顶部中段 8 DIP 的实际局部像素，避开圆钮及圆角抗锯齿边缘，检查进入焦点显示开启白色或关闭 `#26262c` 轮廓、离开焦点恢复对应轨道颜色。提示音先覆盖隔离配置原状态，再发送一次 Space，核对仅一条 `toggled`、控件和 settings 实际值及 `main/playSound` 落盘值。两种状态均等待现有 `handlePos` 动画终点后检查正反 Tab 与像素。P04m 新增浅深各一张 `p04m-light-switch.png`、`p04m-dark-switch.png`，保留 P04e 原四张截图与断言，结束恢复并读回原提示音值及原主题。精确筛选继续使用 `MPASTE_APPLICATION_CONTRACTS_FILTER=settingsButtonsSupportKeyboardFocus`。Quick Debug 构建与隔离 hidden/offscreen/software 动态结果见 [P04m 验证](../../docs/verification/p04m-settings-switch-focus.md)，原生桌面、多屏及物理 DPI 验收继续开放。

P11d 的 `quickOcrGeometryMapsUtf16AndValidatesSidecars` 用固定 JSON 核对中文、emoji、重复词、换行的 UTF-16 区间，90° 旋转与实际宽高比例、像素摘要 golden，以及 v3 往返、损坏几何和 v2 兼容。已有缓存界面契约扩展为核对图片和词框、全部与活动搜索命中、晚回调失效、摘要失配保留正文，以及 300×200 默认文字页可达。结果见 [P11d 验证](../../docs/verification/p11d-ocr-word-highlights.md)。

P14b 扩展同一 `quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible`，从当前同代次缓存 presentation 注入 Pending，切换窗口 `motionEnabled` 为 false/true，核对转圈 running、静态 image 图标可见性、22×22 DIP 槽和等待文本。在两种等待标识各自可见时通过 `QAccessible` 检查名称，并经同一接口检查正文描述，再恢复 Ready 并检查关闭清理。该合成状态断言的执行结果由本切片验证记录提供。

P14c 继续扩展该契约，用 800×600 合成图在真实 QML 图片视口中设置非默认缩放和平移并执行边界约束，检查相同图片的 Pending/Ready 更新保留 URL 与视图状态。断言同时覆盖同尺寸像素变更后的 token 替换及像素读回、缓存 token 丢失后的重新发布、空图与显式清理/关闭释放旧 token，以及旧代次图片更新被忽略。执行结果由本切片验证记录提供。

P14j 新增独立 Qt Quick Test 文件 `tst_cardMotion.qml`，通过相对导入直接加载真实 `ClipboardCard.qml` 和 `PanelTokens.qml`。八行浅深主题单选/取消及多选/取消、四行悬停进入/离开在过渡中关闭动效，立即检查宽度/颜色终态并等待 125 ms 检查稳定。悬停行随后重新启用并验证反向过渡。另含开启动效时的选中过渡、六行构造初始状态，以及关闭动效后的主题同步。共 20 个测试数据行，连同初始化清理为 22 PASS / 0 FAIL / 0 SKIP。

在 Qt 与匹配 MinGW 的 `bin` 已加入 PATH 后，从仓库根运行 `qmltestrunner.exe -input tests/quick/tst_cardMotion.qml -o build/p14j/qt-results.txt,txt`。使用 `QT_QPA_PLATFORM=offscreen`、显式平台插件路径、`QT_QUICK_BACKEND=software` 与 `QML_DISABLE_DISK_CACHE=1`，通过 Hidden 进程运行并等待退出。该入口独立于 C++ `ApplicationContracts` 和应用资源包，完整 PowerShell 命令、红绿证据与边界见 [P14j 报告](../../docs/verification/p14j-card-motion-preference.md)。

P14d 的 `quickScrollFadesFollowMotionPreference` 使用实际 PanelScrollBar/PanelScrollIndicator 合成对象，读取真实 contentItem.opacity，检查默认关闭、active 显示、关闭时即时隐藏、开启时先暂停再淡出、暂停及淡出中关闭偏好、重新开启后保持终态，以及淡出中重新激活后的持续可见。滚动条额外检查交互/非交互宽度、size ≥ 1、AlwaysOn 及后续策略变化，指示器检查 size ≥ 1 时内容不可见。契约再创建合成历史和真实 Main.qml，检查卡片、主列表、预览、正文编辑、颜色编辑和 OCR 结果的滚动条及统一筛选浮层的滚动指示器全部实时接收窗口偏好，并在暂停中关闭时同步到终态。四处 ScrollView 的水平 AlwaysOff 策略也由同一契约检查。执行结果由本切片统一验证记录提供。

P11c 的 `quickContentSaveExportsOriginalsAndPreservesFailedTargets` 使用临时目录验证 UTF-8 文本、原始 HTML 和带小缩略图的磁盘轻量条目导出完整图片，覆盖未知图片后缀失败时既有目标文件字节保留、共享默认名称与后缀策略，以及 Quick 两个看板中同 ID 条目和缺失 ID 的导出定位。该契约通过宿主直接导出接口写入合成文件，文件选择器的覆盖确认留待桌面验收。

P10c 的 `quickTextEditUndoRestoresMimeAndKeepsLaterMetadata` 在隔离历史中编辑并撤销文本，从磁盘核对原始双 text/plain MIME 字节、ID、时间、别名和来源应用，再验证编辑后修改的别名与置顶状态随撤销保留。契约初始化 Main.qml 并调用菜单刷新方法检查撤销项启用状态，同时核对宿主转发信号。Windows 使用可读但禁止删除共享的句柄阻止原子提交，确认失败保留文件与撤销机会，释放句柄后可重试。空白文本和链接原文在指纹相同的编辑后立即可撤销，模型与磁盘恢复原 MIME 格式及精确字节。外部磁盘正文或模型空白发生变化时，撤销失败且对应内容保留。

P10d 的 `quickRichTextEditorPreservesMimeAndRejectsStaleRevision` 通过真实 Main.qml 富文本卡片右键入口验证未修改保存、取消和 IME 提交后的 Ctrl+Enter 保存。初始文件包含合规 CF_HTML 头、UTF-8 字节偏移与 HTML 后尾部数据，未修改保存时完整文件字节不变，编辑撤销后通过保留 MIME 字节的磁盘读取核对原始头尾精确恢复。持久化后使用 QTextDocument 核对粗体、颜色与链接语义，并比较同一文档生成的 HTML 和纯文本。契约还验证原始 MIME 完整撤销、编辑后别名和置顶保留、仅样式外部变化时旧版本拒绝，以及未知正文 MIME 与资源 HTML 的编辑拒绝。样本和窗口均使用隔离 profile，验证状态随该切片检查结果记录。

P10e 的 `quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo` 初始化真实 Main.qml 并调用四个图片菜单项，使用 5×3 非方形、逐像素独立颜色与 alpha 的原图及 2×1 缩略图，按源坐标手算旋转与翻转结果。契约读取磁盘原始 MIME，核对输出三份相同 PNG、原图尺寸与像素、剪贴板导出，以及处理期间修改的别名和置顶状态。每次撤销均逐字节比较原始 PNG、JPEG 和私有 MIME。单个 1×1 对称辅助条目验证无损 no-op 保留既有撤销，处理期间外部修改磁盘原图时验证拒绝覆盖并清理 busy 状态。样本使用隔离 profile，契约调用共享导出构建器生成 MIME。

P10f 的 `quickColorEditorKeepsSourceAlphaAndExactMimeUndo` 使用两个看板中的同名 ID，通过真实 Main.qml 颜色菜单编辑纯文本和原生半透明颜色。契约覆盖初值、色块、取消、无变化、非法 HEX 与 Alpha、IME 提交门禁，以及切换当前看板后仍按打开来源保存。磁盘读取核对新 MIME、Alpha、最新别名和置顶状态，共享导出核对原生 QColor 与大写半透明文本。再次无变化保存保留已有撤销，撤销逐字节恢复全部原始 MIME，颜色轻量重载仍保持 MIME 未物化。外部仅修改 Alpha 时拒绝旧版本并保留草稿。样本使用隔离 profile，执行结果由本切片验证报告记录。

P10g 的 `quickLinkMenuPublishesDerivedTextAndKeepsSource` 使用真实 Main.qml 的四个链接菜单与 Windows 内存发布边界。两个看板包含同名 ID，全局结果通过真实右键绑定收藏来源。66000 字业务参数超过卡片和展开正文的显示上限，发布读回核对完整干净链接、标题、转义 Markdown 与关闭时机。失败保留面板，取消后立即重试时旧回调不能清除新 pending，最终核对两份来源的 ID、标题、内容指纹与每种 MIME 字节。Markdown 粘贴沿既有路径更新时间并重排来源。测试使用关闭自动粘贴的隔离设置，外部目标接收留待桌面验收。

## P13d1 历史保留设置

新增且仅新增两个业务方法 `historyRetentionConfigurationAndCheckedSaveContracts` 与 `historyRetentionSharedHostsAndCaptureContracts`。前者驱动 profile_tests 的 retention JSON probe，覆盖四键读取表、旧编辑识别、整数边界、日历与缩短方向、checked 失败后的内存/通知/草稿保留、解除阻塞重试和跨进程恢复。后者复用同一内容核对双宿主草稿、父页保存、合成 spontaneous hide/show 后的草稿与既有确认保留、确认取消与策略变化后的重新确认、Quick 单实例/唤起门禁/关闭/owner 销毁以及下一次正常 capture 生效。精确筛选为 `MPASTE_APPLICATION_CONTRACTS_FILTER=historyRetentionConfigurationAndCheckedSaveContracts,historyRetentionSharedHostsAndCaptureContracts`，要求 Debug、WithTests、WithQuick 的正常构建和隔离 profile。保留现有删除/过期夹具，P12c/d 集成保护由其验证证据承接。

P04n 的 `widgetsPreviewActionsSupportKeyboardFocus` 使用浅深主题的文本、图片和链接六个数据行，核对五个动作初始 TabFocus/autoDefault、按类型显隐、正反 Tab 顺序、28 DIP 动作和 32 DIP 关闭按钮的焦点像素进出及几何稳定。复制焦点帧各保存一张合成 PNG。粘贴、复制、OCR、另存为分别以 Space 检查一次 clicked 和一次对应信号及条目身份，初始和复制焦点下 Return 均检查粘贴，初始 Space、聚焦动作 Esc、聚焦关闭按钮 Space 均关闭且零发布意图。链接浏览器动作覆盖可达性和轮廓，外部浏览器调用未动态执行。使用精确 FILTER、独立 profile 和 hidden/offscreen/software 运行，实际系统剪贴板与原生桌面边界见 [P04n 报告](../../docs/verification/p04n-preview-actions-keyboard-focus.md)。

P04o 新增 `widgetsPreviewLongHeadersStayWithinScreen`，浅深主题各覆盖长别名、长来源标题回退及短别名搭配长来源三个数据行。真实 `showItem()` 后检查屏幕限宽、完整窗口与头部操作区几何、两个标签的完整 PlainText 与 tooltip 解码原文，并以相同样式的原生 QLabel 核对实际右省略帧。随后在同一对话框打开短名称，检查恢复限宽、原文和 tooltip。使用精确 FILTER、独立 profile 和 hidden/offscreen/software，正式结果见 [P04o 报告](../../docs/verification/p04o-preview-header-width.md)。

`tst_mainMotion.qml` 通过相对导入直接加载真实 Main.qml，以空模型与合成宿主覆盖淡出到 0、Fade/Slide/Scale 三种显隐轨迹、各轨迹中断后即时关闭、关闭过程中反向唤起及 Off 的同步终态。Windows 保持圆角表面与原生裁切区域对齐，不做整层位移；其他平台的 Soft slide 使用 8 DIP。测试显式覆写软件渲染下的动效偏好，并使用生产 180 ms 时长。真实 QuickPanelHost 的延迟隐藏计时与唤起由 `entranceMotionNeverDelaysHideAndCanBeDisabled`、`dismissalMotionCanReverseBeforeNativeHide` 集成契约覆盖；工具栏反馈和减少动态效果由 `tst_toolbarFocus.qml` 覆盖。

同一测试的定位组向真实 Main.qml 注入 28 项合成双键身份，覆盖双向远距离选择定位与搜索回车、动画中目标前插入和移动、目标删除及 reset、左右键/两轴滚轮/滚动条接管，以及关闭交互动效时同步落到身份目标。动画中间帧和完整目标可见范围均断言；测试不加载日常 profile 或访问真实剪贴板。

运行 `qmltestrunner.exe -input tests/quick/tst_mainMotion.qml -o build/p14k/qt-results.txt,txt`，沿 P14j 相同的 Hidden/offscreen/software、显式插件路径及禁用 QML 磁盘缓存配置。红绿结果与完整应用集成边界见 [P14k 报告](../../docs/verification/p14k-main-entry-motion.md)。


P14l 新增 quickPresentationChangesAvoidSelectionSnapshots，50 个数据行分为本板和全局搜索两组。夹具创建真实 ClipboardBoardSession、QuickPanelHost、展示代理与 Main.qml，用仅计数并转发的 selectionEntries 包装统计真实快照调用和返回行数，角色分类仍转发实际 C++ 宿主。展示行检查图像 URL、图标强调色、favicon、公开预览状态和正常源模型 setPreviewState 的通知继续交付，快照调用与扫描行数均为零，选中集、anchor、lead 和 current 保持一致，见 P03v 对新增角色的定向复验。其余保守场景覆盖空、未知、混合、身份、类型、别名、正文角色，带 ItemRole 的缩略图更新，以及源空/未知/混合通知和五类结构通知。真实身份变更、类型退出、移除和 reset 会修剪选择，移动后的 current 按最新双键快照定位。独立 profile 的 Hidden/offscreen/software 精确过滤为 MPASTE_APPLICATION_CONTRACTS_FILTER=quickPresentationChangesAvoidSelectionSnapshots，历史基线与原边界见 [P14l 报告](../../docs/verification/p14l-presentation-selection-prune.md)。

P03i 新增独立 Qt Quick Test 文件 `tst_toolbarSearchWidth.qml`，相对导入真实 PanelToolbar、PanelTokens 和 PanelIcon。36 个数据行覆盖四套普通/合成高对比色板，600/300/216 DIP、短看板名与合法40字符长名、搜索正文可见像素与几何、清除及Return单次派发、窄窗Tab揭示与Space切板，以及缩放宽度和重命名后的查询保持。另检查216 DIP空搜索时History与Board A完整显示，含初始化清理共38项。

在 Qt 与匹配 MinGW 的 bin 已加入 PATH 后，运行 `qmltestrunner.exe -input tests/quick/tst_toolbarSearchWidth.qml -o build/p03i/qt-results.txt,txt`。沿既有 Hidden/offscreen/software、显式平台插件路径及禁用QML磁盘缓存配置，夹具通过FontLoader读取 `C:/Windows/Fonts/segoeui.ttf`。150%/200%为QT_SCALE_FACTOR逻辑缩放，正式结果、夹具采样修正和宿主边界见 [P03i 报告](../../docs/verification/p03i-long-board-search-width.md)。
P14m 的 `widgetsPreviewCloseInvalidatesPending` 覆盖首显前 reject/close/QWidget hide/setVisible(false)，分别放行或丢弃后台 MetaCall 后等待 400 ms fallback，并复验关闭后重开与显示后直接 hide。`widgetsPreviewOldResultCannotReplaceNewItem` 覆盖 A 关闭后立即打开 B，`widgetsPreviewClosedImageCallbacksKeepZoom` 单独投递图片后台结果后关闭，核对排队的两处 0 ms resetZoom 不再改写缩放。全部使用隔离 profile、合成内容和 offscreen。

P04w 新增独立 Qt Quick Test 文件 `tst_itemEditorFocus.qml`，相对导入真实 `PanelItemEditor`。两个方法分别以新建、纯文本、富文本数据核对正反 Tab 完整链和草稿保持，以及普通 Return 换行与 Ctrl+Return 单次派发。真实 open 入口使正文先获得焦点，按键均交给当前焦点控件。宿主记录器核对身份、正文或 HTML 和版本，磁盘持久化由既有编辑契约覆盖。

Qt 与匹配 MinGW 的 bin 加入 PATH 后，可运行 `qmltestrunner.exe -input tests/quick/tst_itemEditorFocus.qml`。本片通过 Hidden/CreateNoWindow、offscreen/software、显式平台插件路径及独立临时目录执行，完整首轮源码、计数与边界见 [P04w 报告](../../docs/verification/p04w-item-editor-tab.md)。

P03o新增 `tst_cardLightPolish.qml`，直接导入真实tokens/card，覆盖浅色padding门禁、原文/PlainText/计数、固定行高与半高空行、固定渐隐及滚轮穿透、滚到底消失和回顶恢复、动态内容/高度，以及短卡、Compact、深色、高对比和媒体类型排除。另以九组数据核对无标题/无媒体正文顶部11 DIP及其他路径原留白。该Windows夹具局部FontLoader读取本机字体，使用原生Qt Quick Test合成事件，不操作物理输入。运行入口为 `qmltestrunner.exe -input tests/quick/tst_cardLightPolish.qml`，保持Hidden/offscreen/software及独立TEMP。

P03p 新增 `tst_cardOuterBorder.qml`，导入真实 `ClipboardCard` 与 `PanelTokens`，覆盖普通浅色 current/multi-selected 描边、未选卡、Compact/深色/高对比门控，以及首尾滚动位置的视口矩形，Windows offscreen/software 为 6/0/0。正常 Quick Debug 构建通过，真实 `QuickPanelHost` 契约 `quickSelectedCardOuterBorderKeepsViewportOwnership` 为 3/0/0，覆盖视口所有权、attached scrollbar、首尾真实键盘与焦点，保存两张 900×380 PNG 及恰好两端点几何记录。夹具先按 root→list polish 并稳定实际窗口内的 viewport，再用视图方法及 `originX`/端点状态定位；旧参考方法同样修正前置条件，完整可见阈值未放宽。行为相邻 8/0/0（133 QWARN）、视觉相邻 9/0/0（1 QWARN），stderr 字体目录 WARN 独立记账；失败轮次、精确命令和原生边界见 [P03p报告](../../docs/verification/p03p-light-selection-outline.md)。

`cardsMatchLightReferenceGeometryAndContent` 升为P03o v3观察器：同方法局部加载并最终释放Segoe UI Regular/Semibold，修前/修后字体可用条件一致，保存真实字体文件SHA与逐卡几何/实际行数。普通正文渐隐以同状态opacity0/1真实帧检查墨迹变浅和差异边界，再验证渐隐下部合成滚轮、到底消失与回顶恢复；原MIME、稳定ID、原文及完整Fit断言保留。完整修前源归档、失败轮次、定向filter和最终结果见 [P03o报告](../../docs/verification/p03o-light-card-polish.md)。
P04au 更新 `quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`：统一搜索胶囊内的类型/来源/时间筛选标签与浮层，在 1440×360 和 268×168 DIP、浅深主题下检查输入宽度、标签与按钮不相交、弹出列表位于面板内、Escape 焦点恢复，以及搜索/IME/筛选结果行为。窄窗通过真实 Tab 从搜索框遍历每个活动标签；聚焦标签时搜索胶囊临时扩宽以完整显示该标签，再继续检查清除搜索保留筛选、清除全部恢复结果。独立 profile 保存每种主题和尺寸下的搜索栏及浮层截图；精确筛选仍为 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`。上方 P03e 记录为旧 ComboBox 布局的历史结果，当前方法以本段为准。构建和离屏结果不代表原生桌面或物理 DPI 验收。
