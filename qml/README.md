# Quick底部面板

Main.qml是独立ApplicationWindow，资源qrc:/p02/qml/Main.qml；无边框透明Tool顶层、圆角半透明底层和GPU软阴影，Basic Controls、横向卡片、板块选择、搜索及失败/空状态。没有用桌面截图伪造模糊，真实原生材质仍留P02d验收；software渲染不加载阴影。

PanelTokens.qml是普通QtObject（颜色类型从QtQuick导入），集中面板/卡片半径、留白、字阶、行距及深浅色；同目录资源一起打包。根ApplicationWindow.font使用宿主从Qt字体库选择的uiFontFamily，显式属性传播给所有Controls；字号12/14/16/18逻辑像素，400/500/600字重。未安装苹方时明确回退，不打包本机字体文件，也不改Widgets全局字体。8 DIP透明阴影留边在宿主矩形内，16 DIP宿主边距不是Paste官方测量值。

面板取消旧320×300最小尺寸，小工作区由宿主约束。P02f曾采用全宽端点布局；按P02f2截图反馈，工具栏当前恢复整组居中，并在名称宽度超过窄屏余量时保留导航滚动。268×168搜索展开后的末项仍由真实窗口滚轮及点击保证可达，详见[P02f2验证](../docs/verification/p02f2-toolbar-centered-labels.md)。卡片保留横向列表，卡片内为纵向Flickable，短高度时缩减内边距和底部预留，正文/时间可滚入视口；正常高度仍填满卡片。QWindow尺寸与Quick内容布局异步更新，合成截图等待实际surface边界后保存。

按住面板上缘握柄 `quickPanelResizeHandle` 的左键可调整高度。QML 按全局逻辑坐标计算拖动距离，由宿主锚定工作区底边并保留运行期首选高度。面板低于 240 DIP 时进入紧凑布局，拖动区域止于工具栏上方。

PanelToolbar消费navigationBoards中的boardId/title/kind/color，只发已有切板、搜索、粘贴、卡片焦点及创建看板意图。搜索、导航与新建看板加号控件作为一组居中显示；导航按钮按实际Text渲染宽度排布；窄视口中当前选中分组获得完整按钮空间，展开搜索会先收缩空搜索栏；其他分组仍保留横向滚动与焦点揭示。超长自定义名称在空间不足时省略，并保留完整可访问名称和悬停提示。PanelIcon用Canvas绘制搜索/历史/清除/收起线形图标。空搜索默认接收键入，点击、文字或预编辑展开；清除/导航后返回searchField，提示仍为“搜索已载入条目”。按钮保留悬停/按下/键盘焦点与完整可访问名称；Tab/反向Tab自动揭示焦点而不切组，布局回调优先保留焦点可见，Space才激活。名称及提示contentItem均为PlainText，收起搜索支持正反Tab可见边框；无状态时不显示快捷键说明，仅在有状态/错误消息时显示状态栏；不提供尚未实现的筛选操作。

Quick 面板用看板内的稳定条目 ID 发出命令，图片经 `image://clipboard/<version>` 加载，文本预览使用 `Text.PlainText`。输入法预编辑期间暂停筛选和 Enter 动作。查询有结果时，从搜索框按 Return 或小键盘 Enter 进入结果，再按一次粘贴。空查询可直接按 Enter 粘贴，Shift+Enter 请求纯文本，下键切到卡片，双击卡片按原格式粘贴。

卡片获得焦点后按 Space，或从卡片右键菜单选择“预览”，可查看可选中的只读文本、图片缩略图、颜色及来源信息。Esc 或“关闭”回到打开预览前的焦点。

从卡片标题开始拖动，越过面板边界后交给系统复制拖放。面板内的拖动继续用于排序和归类。

“搜索所有看板”显示跨看板的匹配结果和来源看板名称。右键选择“前往来源看板”可清除查询、切换看板并定位到原条目。

展开搜索区后，可通过“筛选”组合内容类型、来源应用和复制日期。来源应用取自当前搜索范围已加载的条目。近七天按本地日历计算，包含今天及此前六天。

卡片ListView持有键盘焦点时，Alt+1至Alt+9按当前过滤结果顺序读取条目稳定ID并复用QuickPanelHost粘贴命令；Alt+Shift+1至Alt+Shift+9请求纯文本。搜索框输入、IME预编辑、模态对话框或上下文菜单期间不触发数字粘贴，快捷序号超出过滤结果时无操作。

ClipboardCard.qml承接P02c类型卡片：紧凑类型/相对时间/来源图标，文字与富文本纯文本分层、图片缓存预览、链接域名、文件图形/名称/数量、真实颜色及可读前景。微信、WeChat和Weixin来源名统一映射到PanelTokens中的微信绿主题色，不依赖图标像素；颜色卡继续显示内容真实颜色，未知来源继续使用类型色。品牌卡文字按深浅主题分别配色并保持AA对比度。所有别名/来源/文件名/标题显式PlainText，图像只用既有image provider URL，悬停/选中/键盘焦点一致。悬停遮罩和选中边框宽度也随系统动效偏好过渡。来源和完整时间保留在可纵滚内容中；小宽度卡片不超过列表视口。无新外网抓取或MIME解码路径。

QInputMethodEvent只证明本层保护，真实选词须桌面观察。P02a完成外壳/排版基座，P02b完成工具栏；P02c/d实施与验证见[统一前端方案](../docs/superpowers/plans/2026-11-30-paste-cards-states.md)，原生材质与整屏桌面验收仍须单列，不称像素一致。见[P02a验证](../docs/verification/p02a-panel-typography.md)。

P02d增加PanelEmptyState（历史/收藏/无结果/装载中）、清空搜索入口、缩略图载入/不可用文案、实时主题与错误恢复提示。正常高度压缩尾部时间并按可用空间分配图片；短高度保留滚动。透明色合成到已知卡底，线性亮度选择黑白前景；原始色值文字仍保留。整体140ms入场与100ms选中颜色过渡，software默认关闭，隐藏不延时。

P07a以工具栏最右侧可访问加号替代收起按钮，createBoardRequested打开同窗锚定模态表单。名称最多40个QString单元，八色来自宿主boardPalette；创建按钮仅在createBoard返回true时关闭表单，失败保留名称/颜色并显示panel.status。Enter由表单消费且预编辑期间不提交；Escape先取消表单，关闭后恢复面板原快捷键。取消不创建板块，落盘成功后由宿主通知导航并选中新板。自定义空板显示“看板已创建 / 内容归类功能将在后续支持”，不实现条目归类。268×168 DIP采用紧凑表单，保留色板与动作按钮。

P07b为自定义看板按钮添加右键菜单，复用创建表单进入编辑模式并预填当前名称和颜色；保存成功后关闭表单，失败时保留输入并显示状态。内建“剪贴板”和“收藏”看板不启用右键编辑。菜单位置使用 TapHandler 事件点映射到工具栏坐标。行为与持久化边界见[P07b验证](../docs/verification/p07b-edit-pinboard.md)。

P07c在自定义看板右键菜单加入归档操作，内建板块不显示该入口。创建看板对话框提供归档列表入口，独立对话框展示已归档看板并逐项恢复；归档不改变加号的创建操作，也不改变恢复后的当前选择。`archiveBoardMenuItem`、`openArchivedBoardsButton`、`archivedBoardsDialog` 和 `restoreBoard:<boardId>` 为真实 QML 行为契约的稳定定位名。验证状态见[P07c](../docs/verification/p07c-archive-pinboards.md)。

P07d在自定义看板的右键菜单加入`moveBoardUpMenuItem`与`moveBoardDownMenuItem`，仅活动自定义看板可排序，首尾动作按宿主边界状态禁用。菜单动作通过QuickPanelHost保存并刷新导航，归档项保持原槽位，选择和会话不变。Quick ON构建与定向离屏契约通过，详见[P07d](../docs/verification/p07d-order-pinboards.md)。

P07e在ClipboardCard右键菜单中列出当前来源以外的活动自定义看板，使用稳定`boardId`和`itemId`调用QuickPanelHost复制条目。操作沿用独立看板目录、原始MIME和异步`.mpaste`保存；详见[P07e](../docs/verification/p07e-add-items-to-pinboards.md)。

P07f支持将卡片拖到活动自定义看板按钮，以复制语义加入目标板块并保留来源条目。投放复用`QuickPanelHost::addItemToBoard`；内建、归档和来源自身不可作为目标，验证状态见[P07f](../docs/verification/p07f-drag-cards-to-pinboards.md)。

P07g在活动自定义看板内支持卡片拖排，投放到目标卡片左半区插入其前、右半区插入其后，并按稳定条目ID调用`moveItemWithinBoard`。Quick元数据v3保存条目顺序，读取v1/v2时保留默认顺序；工具栏跨板投放继续沿用P07f复制行为。离屏验证见[P07g](../docs/verification/p07g-reorder-pinboard-items.md)。

Quick卡片支持Ctrl+点击多选文本、链接和富文本条目。按Enter或使用工具栏粘贴时，选择两条或更多条目会按当前看板顺序以空行合并为纯文本；单条选择仍保留原格式粘贴，Shift仍请求纯文本。切换看板、搜索条件或关闭面板会清除多选状态；图片、文件和颜色卡片不参与组合粘贴。验证见[P08a](../docs/verification/p08a-multi-select-paste.md)。

P04a将卡片类型和相对时间上下分层，应用图标与置顶状态留在右上角；正文/预览位于独立滚动区，来源应用名固定在底部元信息区。常规窗口的卡片宽度随内容高度收敛到近方形，短窗保留较宽卡片并收缩正文行数；加载中和失败的图片使用主题化预览底色。支持的内容类型、选中描边和深浅主题规则保持不变，详见[P04a验证](../docs/verification/p04a-quick-card-layout.md)。

P09 的工具栏 Paste Stack 按钮显示当前临时队列数量；卡片右键菜单可将单条或当前多选按看板顺序加入队列。独立队列对话框提供重排、逆序、撤销、逐项、全部粘贴与清空。显式关闭队列视图会清空；开始粘贴时关闭只收起视图并保留队列，等待宿主在发布确认和粘贴完成后消费条目。自动粘贴关闭时单项动作改为“复制下一项”，Paste All 禁用。

队列中的“开始收集”会收起面板。回到其他应用复制，再打开队列即可查看条目并停止收集。

队列条目左侧手柄可拖到其他应用。目标接受复制后，条目从队列移除，可用“撤销”恢复。

导航视口使用最后一次延迟测得的完整内容宽度作为ListView缓存范围，确保被裁切的看板委托仍进入Tab焦点链；直接将contentWidth绑定到cacheBuffer会形成尺寸反馈，不采用该路径。
