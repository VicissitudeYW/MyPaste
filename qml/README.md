# Quick底部面板

卡片右上角按就绪状态显示图标：真实来源图标优先；文本和富文本缺图或解码失败时使用宿主提供的记事本图标。等待图片加载、记事本不可用或其他类型缺图时，在同一位置绘制对应的类型图形。卡片仍显示原来源名称。

P03u：Windows 采集阶段在窗口消息、窗口类与 EXE 图标候选中保留像素面积最大的有效图；Quick 依据卡片所在屏幕的 DPR 请求来源图标像素，历史读取将图标保留到 128×128。真实来源图仍不可用时继续使用原有记事本/类型图形回退，不修改来源名称或 MIME。

Windows 普通浅色面板的硬件投影使用中间镂空的九宫格，保留卡片之间的暖色透光；暗色和 Compact 仍使用原投影，软件和高对比仍不绘制投影。外侧图的 8 DIP 留边和 32 DIP 圆角对应 `PanelTokens.qml`。

P04ad：Quick Windows Acrylic 保留宿主材质，但不再扩展整窗 DWM frame；QML 表面和外侧投影统一构成单一面板轮廓。横向滚动条仍绑定卡片 ListView，但置于列表下方的独立底栏，卡片视口固定预留 12 DIP；仅内容溢出时显示滚动条，避免覆盖卡片。离屏契约只验证几何，不代表原生 DWM 材质验收。

P03s：普通浅色非短图片卡把就绪的缩略图按比例居中裁切，从彩色卡头铺至底边，沿卡片的下圆角收口。已知的原图尺寸显示在照片底部中央，别名在其上方。封面尚未绘出时保留原有预览；短卡、深色、Compact 和高对比仍用原来的适配方式。

P03r：普通浅色、非短卡的来源图标就绪时，卡头右端用与卡身相同的暖白底衬托原图，右上沿用卡片外圆角。色值卡保留完整色样；图标未就绪、深色、Compact 和高对比沿用原有显示方式。

P03q 保留已校准的卡片尺寸与内容布局，将普通浅色主面板改为暖色 QML 透色层，并提高圆角边线的暖白高光；P04af 将该层不透明度从约 72% 降至约 62%，保留暖色 RGB、边框和既有布局门控。Windows Acrylic 背景模糊仍沿用既有宿主调用。暖色由主面板专用 `mainPanel*` token 提供，共享 `surface`、`card` 与 `previewWell` 值保持原样，因此编辑器和展开预览不继承主面板暖色。主面板卡片正文使用统一暖白底与浅暖边线，图片卡片的安全留白也与卡面融为同色，硬件 Quick 渲染下增加轻微投影以加强整体轮廓。深色、Compact、高对比及选择/焦点行为保持原路；offscreen/software 截图只能核对 QML 表面，不能证明实际 Windows Acrylic 模糊或硬件投影效果。

P03m 将普通展示几何与普通浅色参考门控分开。普通浅深共享 25/17/26 DIP 横向/顶部/底部留白、24 DIP 纵距、25 DIP 卡距、56 DIP 卡头、20 DIP 圆角和 30 DIP 工具栏；Main 单独提供 `compactLayout: root.height < 320`，使筛选展开时的压缩普通布局继续使用原回退。Compact 保持 18 DIP 留白、16 DIP 间距、36 DIP 工具栏、196 方卡和 22 DIP 同行头。

普通深色正文及链接采用 15 px，正文固定 19 px 行高并沿普通模式使用可用的 Segoe UI；Compact 正文及链接采用 16 px、正文固定 20 px 行高，保留宿主字体。链接使用 600 字重，正文溢出时的底部渐隐扩展到这两个文字分支。短卡和高对比保留原字体、行距及渐隐回退；P03p 外描边仍只适用于普通浅色，媒体完整 Fit 与选择/焦点入口保持既有行为。这些深色与 Compact 数值是工程一致性选择，官方素材不足以证明全深色逐像素一致，见 [P03m报告](../docs/verification/p03m-compact-dark-style.md)。

P03l 按固定官方 ROI 与单一等比尺度校准普通浅色布局：上/下留白 17/26 DIP、工具栏/胶囊高 30 DIP、工具栏到卡片 24 DIP、卡间距 25 DIP、卡头上限 56 DIP、圆角 20 DIP。正文 15 px、比例行高 1.0，链接标题 15 px DemiBold，媒体链接上下各 10 DIP 留白。同来源 Maps/Safari/Photos/Books 使用测得参考色，Notes 保持原色。仅根高度至少 320 DIP、未进入压缩内容布局且无高对比时启用；Compact、深色及高对比保留原路径。368 DIP 合成窗口内实际卡宽高为 255 DIP，生产首选高度仍为 360 DIP。测量、字体/素材与原生边界见 [P03l报告](../docs/verification/p03l-light-reference-alignment.md)。

P03o继续覆盖普通浅色横向留白为25 DIP；非短卡正文与链接文字优先使用本机可用Segoe UI，缺失回退原宿主字体，不分发字体。正文仍15 px，以固定19 px行高和半高空行排版，原文、PlainText与UTF-16计数保持。无标题且无就绪媒体的普通浅色正文顶部留白为11 DIP，其余仍14（短卡6）。32 DIP底部渐隐固定于正文视口，仅无就绪媒体且有溢出、未到底的纯/富文本摘要可见，滚动条在其上方且不拦输入；Compact、深色、高对比及短卡不启用。Books保留两行回退；外扩选中描边另列P03p。证据与边界见 [P03o报告](../docs/verification/p03o-light-card-polish.md)。

P03p 为普通浅色 current 与 multi-selected 卡片增加向外扩展 2 DIP 的强调描边。卡片内容继续由 `cardSurface` 裁切，卡片根不裁切；Main 的 `clipListViewport` 向外扩 2 DIP 并承担最终裁切，ListView 向内缩回原尺寸且保留直接 ClipboardCard delegate、滚动坐标及键盘处理。深色、Compact 和高对比不显示外描边。组件夹具 6/0/0；正常 Quick Debug 构建通过，真实宿主精确契约 3/0/0、行为相邻 8/0/0、视觉相邻 9/0/0。首尾均在布局稳定的 900×380 离屏窗口检查完整外描边；告警、失败轮次及原生边界见 [P03p报告](../docs/verification/p03p-light-selection-outline.md)。

P03k 建立随列表可用高度的方卡布局，300 DIP Compact 内约为 196×196 DIP；当时普通面板采用 18 DIP 内边距、16 DIP 组间距及 36 DIP 工具栏，现普通浅色由 P03l 覆盖。普通来源图标槽占满卡头，图片上侧及右侧各内缩 6 DIP，保留圆角安全区。链接先显示标题再显示域名，文件图形按剩余高度缩放，短卡的文件名和数量同行。图片保持完整 Fit，普通图片顶部不另加边距，底部保留卡片圆角安全区。富文本优先显示已有缩略图，纯文本与富文本底部显示缓存全文的 UTF-16 代码单元数。

P04z 将正文编辑置于卡片上方的独立气泡，使用父项坐标系的工作区和卡片锚点夹限位置。正文保留固定双向 Tab 链，富文本在实际 cursorSelection 可用时提供粗体、斜体、下划线和删除线。新建及正文使用 Popup.Window，重命名及默认组件实例使用 Popup.Item。大预览按工作区扩展，图片紧凑模式取自身高度。菜单共用现有 inline 组件及浮层 tokens，面板隐藏时关闭独立编辑和预览。

P04ac 仅为非 Compact 的普通浅色富文本编辑气泡提供独立暖色半透明外壳、暖白正文区和柔和边线；格式图标默认不带底块，悬停、按下和键盘焦点时显示圆形反馈。深色、Compact、高对比、普通文本编辑、预览和编辑行为保持原路径，验证见[整体气泡记录](../docs/verification/p04ac-rich-text-editor-bubble.md)。

P03j 按 Paste 官网普通模式与 Compact Mode 的参考图调整整体排版。普通卡片显示按来源应用配色的双行卡头、右侧大图标和内容区，紧凑模式使用单行类型与时间。常规来源信息由头部图标、提示及可访问名称提供，跨看板结果另显示来源看板。链接采用上方媒体、底部标题和域名的组合。图片保持缓存完整比例并可纵向滚动查看。

面板表面使用浅色 alpha 200、深色 208，横向内边距 18 DIP、圆角 32 DIP。P03j 的默认组间距 16 DIP、工具栏与胶囊高 36 DIP、字号 16 DIP，普通浅色现在按上述 P03l 值覆盖。宽度不超过 240 DIP 时缩小控件与留白。卡宽按可用卡高计算并限制在 184–320 DIP，根高度低于 320 DIP 使用 Compact 卡头，低于 240 DIP 进一步压缩面板留白。尺寸来自官方宣传图的相对比例拟合，Windows 原生材质与物理 DPI 的呈现须按实际环境核对。历史截图及差异记录见 [P03j 对照报告](../docs/verification/p03j-paste-panel-and-cards.md)。

P07k 的看板颜色按钮设置 `autoExclusive: true`，由同一 `Row` 下的颜色按钮维持单选。重复按 Space 或点击当前颜色时维持 `checked`，选中点与聚焦时的 P04y 内圈据此显示。颜色切换通过 `onClicked` 更新 `selectedColor`，创建与编辑保存读取该色值。

P04y 的新建与编辑看板共用表单在已选颜色按钮持有键盘焦点时显示透明内圈。内圈位于 24×24 DIP 按钮背景内，向内 4 DIP、描边 1 DIP，复用选中点的 `#15151b`。`boardColorKeyboardFocusRing:<index>` 定位各色块内圈，显隐条件为 `checked && visualFocus`。4 DIP 内缩和 1 DIP 描边为沿用 P03h 的工程选择。

P03h 为高对比模式下已选中且持有键盘焦点的看板按钮增加内部焦点轮廓。轮廓位于原背景内 4 DIP，使用 1 DIP 的系统 windowText 色，与既有选中外圈同时显示。仅在 visualFocus 成立时出现，正反 Tab 进入时显示，激活返回搜索框或离开焦点后隐藏。该子项不参与按钮隐式尺寸与导航布局，正常浅深主题继续使用原有焦点边框。

P03g 的 `PanelSearchFilters.highContrast` 跟随 Main 的现有高对比 token。三个筛选框在高对比下使用成对的系统普通色和按下色，并为框体及箭头提供局部可恢复绑定。下拉选项在高亮、按下或键盘焦点时使用 highlight/highlightedText，普通及禁用项使用普通前景与背景。正常浅深主题的高亮背景使用当前 button 配色，保留文字、PlainText、省略、默认尺寸和现有筛选派发。

P10h 的 `PanelItemEditor` 为普通文本及富文本保存打开时的 `editRevision`。普通文本通过四参数 `editItemText` 提交版本，来源冲突时保持编辑器、正文和打开版本，显示宿主错误。关闭继续清理本地草稿状态。

P04w 的 `PanelItemEditor` 正文 `TextArea` 使用 `KeyNavigation.BeforeItem`，在文本框默认处理前执行 Tab 导航。Tab 与反向 Tab 分别指向取消和保存按钮，普通 Return 在正文换行，Ctrl+Enter 发起现有提交。

P06f 的来源看板和历史定位在排队前捕获完整看板 ID 与条目 ID，延后回调从最新展示快照重新找行，插入或重排后继续命中原条目，并保存稳定 selection lead。目标消失时跳过。后续选择、切板、查询或筛选范围变化、隐藏面板及新定位会使旧回调失效，搜索框文字或组词状态变化也立即失效。

P07i 将卡片右键的“加入到看板”接到完整来源身份的多选快照，多项时显示数量并批量派发，单项保留原入口。目标列表允许接收含自身条目和其他来源的批次，全部来自该目标时隐藏该目标。宿主按实际异步结果汇总新增、跳过与失败，支持现有多选的文本、链接、富文本和文件类型。

P05h 在统一选择修剪时恢复有效当前卡片。有效 selection lead 优先，空结果保持 currentIndex 为 -1，非空结果且当前行越界时选择首条，有效当前行继续保留。空板首条插入与搜索无结果后恢复都沿用正常模型通知。

P07h 沿用卡片右键菜单与工具栏投放的 `addItemToBoard` 入口。主面板先显示加入中的中性提示，宿主收到实际保存结果后更新成功或失败状态，后续用户操作产生的新提示拥有自己的代次。

P07j 使这两个单条入口在原来源正文失效时返回现有错误反馈，目标模型和文件在校验通过后才进入 checked 异步复制。

P04i 的颜色卡键盘焦点内圈复用色块的黑白 `foreground`，使焦点反馈随实际底色保持可见。普通卡片继续使用主题文字色，内圈在当前卡片持有列表键盘焦点时显示。

P04h 由 Main 的单个 `cardTimeClock` 每 60 秒更新可观察的 `displayTimeMs`，并传入所有 `ClipboardCard`。窗口可见且 `presentationVisible` 为真时运行，每次开始运行立即刷新，隐藏时停止。卡片的相对时间按共享毫秒值计算刚刚、分钟、小时、天和日期分档，独立卡片实例默认使用创建时的当前时间。

P04g 的 `panelStatus` 通过宿主 `statusIsError` 选择提示色。错误使用 `tokens.error`，成功和中性状态使用 `tokens.muted`，两者随现有浅深主题更新。状态文本非空时显示，空文本时隐藏，创建、归档和编辑弹层继续使用各自的局部错误反馈。

P04c 按来源 Image 的实际 `Ready` 状态显示应用图标。空地址、加载中或加载失败时显示既有通用剪贴板图标，成功后恢复应用图标。沿用右上角布局与 22/18 DIP 尺寸，验证见 [P04c](../docs/verification/p04c-source-icon-fallback.md)。

图片预览的自然比例与完整 Fit 路径始于 P04s，P03j 将普通卡头改为独立彩色双行区域，并将图片移到卡头下方。Compact 使用单行头部。缩略图继续沿内容视口滚动，`cardDragHandle` 承担原拖动入口，来源应用说明通过提示和可访问名称提供。此前叠层背板与页脚的历史画面见 [P04s报告](../docs/verification/p04s-photo-card-composition.md)。

P04b 让 `ClipboardCard` 完整 fit 已塑形的图片缩略图，常规图与带透明留边长图均按原比例显示。较矮的内容视口继续通过既有纵向滚动查看，合成边缘像素检查见 [P04b](../docs/verification/p04b-picture-thumbnail-fit.md)。

2026-12-06 移除 Main 的 P18 单条快照共享菜单。

Main.qml是独立ApplicationWindow，资源qrc:/p02/qml/Main.qml；无边框透明Tool顶层、圆角半透明底层和GPU软阴影，Basic Controls、横向卡片、板块选择、搜索及失败/空状态。没有用桌面截图伪造模糊，真实原生材质仍留P02d验收；software渲染不加载阴影。

PanelTokens.qml是普通QtObject（颜色类型从QtQuick导入），集中面板/卡片半径、留白、字阶、行距及深浅色；同目录资源一起打包。根ApplicationWindow.font使用宿主从Qt字体库选择的uiFontFamily，显式属性传播给所有Controls；基础字号12/14/16/18逻辑像素，卡片与工具栏使用各自的字阶，400/500/600字重。未安装苹方时明确回退，不打包本机字体文件，也不改Widgets全局字体。8 DIP透明阴影留边在宿主矩形内，16 DIP宿主边距不是Paste官方测量值。

P03f 由 Main 将宿主的 `panel.contrastPalette` 传入 PanelTokens，旧宿主缺少该属性时使用空 map。空 map 沿用当前浅深主题。`active` 为真时，普通表面、卡片和控件使用不透明的系统 `window`，文字、弱字、品牌文字、错误和普通边框使用 `windowText`，强调色使用 `highlight`。颜色卡样本继续按实际内容色和既有黑白前景计算呈现。

高对比期间，卡片悬停遮罩透明，主面板关闭阴影和动效。工具栏以 1 DIP 悬停边框和 2 DIP 选中、按下、投放及焦点边框显示状态，背景使用窗口色，Paste Stack 当前行与拖动手柄也通过边框显示状态。导航背景使用 `boardButtonBackground:<boardId>` 定位。

主窗口的窗口色、提示色与选中文字色仅在高对比期间覆盖，退出后恢复原有 Qt palette 值。搜索等继承该 palette 的控件、OCR 和润色结果的选中文字以及计数徽标使用 `highlightedText` 与强调背景配对。

P03d 使用 `PanelTokens.disabledOpacity` 将搜索组词期间已禁用的清除、看板导航和新建文本内容变淡。0.4 是本地视觉选择，导航选中胶囊仍表示当前看板。三个入口的自定义内容共同覆盖图标、标题和色点，合成离屏验证见 [P03d](../docs/verification/p03d-toolbar-disabled-feedback.md)。

P14j 的 `ClipboardCard` 为选中边框宽度、选中边框颜色和悬停遮罩颜色使用独立可控动画。`motionEnabled` 关闭时，各动画先 `stop()` 再立即写入当前终态。开启时先同步目标值再启动，三处均沿用 100 ms。选中、多选、悬停及主题仍由原状态计算目标，初始化直接呈现终态。独立契约覆盖与运行方式见 [P14j 验证](../docs/verification/p14j-card-motion-preference.md)。

PanelScrollBar.qml 与 PanelScrollIndicator.qml 继承 Basic 的内容项、palette、高对比背景和输入处理，替换内容项的透明度状态管理。motionEnabled 默认关闭，关闭时立即达到当前显隐终态，开启动效时沿用 450 ms 暂停及 200 ms 淡出。偏好在暂停或淡出期间关闭会停止独立动画组，后续 active、AlwaysOn 和 size 变化继续重新计算透明度。卡片纵向滚动、主列表横向滚动与正文五处 PanelScrollView 共享 PanelTokens.motionEnabled。PanelScrollView 保留 Basic 附加滚动条的定位、联动和水平禁用策略。筛选组件接收 Main 的偏好，横向筛选视口与三个 ComboBox 弹出列表分别复用水平和纵向 PanelScrollIndicator。

P03e 的 PanelSearchFilters 在既有 controlHeight 内使用单行横向 Flickable，三个筛选框以原有 120 DIP 首选宽度作为最低宽度，宽窗口继续限制每框最多 170 DIP，清除筛选保留按钮隐式宽度。Tab 与反向 Tab 进入控件时只滚动到完整可见的位置，视口或内容宽度变化后继续揭示当前焦点。弹出列表按滚动后的视口位置约束左右边界，宽度沿用视口宽度与至少 170 DIP 期望宽度的较小值。框内文字由 Control 分配已有内边距，Text 保留 PlainText 与右侧省略。

面板取消旧320×300最小尺寸，小工作区由宿主约束。P02f曾采用全宽端点布局；按P02f2截图反馈，工具栏当前恢复整组居中，并在名称宽度超过窄屏余量时保留导航滚动。268×168搜索展开后的末项仍由真实窗口滚轮及点击保证可达，详见[P02f2验证](../docs/verification/p02f2-toolbar-centered-labels.md)。卡片保留横向列表，卡片内容使用纵向Flickable；短高度时缩减内边距和底部预留，正文/预览可滚入视口，类型和相对时间固定在头部；正常高度仍填满卡片。QWindow尺寸与Quick内容布局异步更新，合成截图等待实际surface边界后保存。

按住面板上缘 `quickPanelResizeHandle` 的左键可调整高度。QML 按全局逻辑坐标计算拖动距离，由宿主锚定工作区底边并保留运行期首选高度。面板低于 240 DIP 时进入紧凑布局，拖动区域止于工具栏上方。P03c 将 `quickPanelResizeGrip` 的绘制位置约束在表面顶部内容留白内，悬停或按住时显示，按住时使用强调色。正常与紧凑布局共享该定位，完整上缘命中区继续承担拖动输入。

PanelToolbar消费navigationBoards中的boardId/title/kind/color，只发已有切板、搜索、粘贴、卡片焦点及创建看板意图。搜索、导航和尾部操作作为一组居中显示；导航按钮按实际Text渲染宽度排布；窄视口中当前选中分组获得完整按钮空间，展开搜索会先收缩空搜索栏；工具栏不超过240 DIP时进一步收紧组内间距与导航按钮内边距，为看板加号保留稳定空间。其他分组仍保留横向滚动与焦点揭示。超长自定义名称在空间不足时省略，并保留完整可访问名称和悬停提示。PanelIcon用Canvas绘制搜索/历史/清除/收起线形图标。空搜索默认接收键入，点击、文字或预编辑展开；清除/导航后返回searchField，提示仍为“搜索已载入条目”。新建文本位于看板右键菜单，Paste Stack 管理由同一菜单打开，卡片右键菜单仍负责入队。按钮保留悬停/按下/键盘焦点与完整可访问名称；Tab/反向Tab自动揭示焦点而不切组，布局回调优先保留焦点可见，Space才激活。名称及提示contentItem均为PlainText，收起搜索支持正反Tab可见边框；无状态时不显示快捷键说明，仅在有状态/错误消息时显示状态栏；不提供尚未实现的筛选操作。

Quick 面板用看板内的稳定条目 ID 发出命令，图片经 `image://clipboard/<version>` 加载，文本预览使用 `Text.PlainText`。输入法预编辑期间暂停筛选和 Enter 动作。查询有结果时，从搜索框按 Return 或小键盘 Enter 进入结果，再按一次粘贴。空查询可直接按 Enter 粘贴，Shift+Enter 请求纯文本，下键切到卡片，双击卡片按原格式粘贴。

连续输入修改查询、清空正文或改变搜索范围时，宿主取消过期磁盘扫描，当前文件读完后推进最新查询。全看板共用一个进行中请求，扫描看板刷新会取消该请求，其他看板刷新保留其有效结果。取消请求的晚到命中不会回填界面，宿主销毁时由 filter 设置取消标记。

卡片获得焦点后按 Space，或从卡片右键菜单选择“预览”，可查看可选中的只读文本、原图、颜色及来源信息。Esc 或“关闭”回到打开预览前的焦点。

PanelImagePreview.qml 消费展开预览的原图 URL、缩略图及加载状态。原图就绪后替换缩略图，滚轮围绕指针缩放，按住左键拖动可平移图片，工具条提供适应窗口和 100% 原始尺寸。图片与正文共同分配可用高度，短窗口收起图片预览的来源元信息行以保留图像、操作及正文空间。关闭或切换条目重置缩放和平移，关闭时清空 Image.source，Image.cache 为 false，原始解码预算由宿主约束。

P14i 在图片就绪且原图读取结束后启用缩放与拖动。原图读取期间，即使缩略图已经显示，适应窗口、100% 按钮、滚轮、左键拖动及缩放函数入口也遵循同一门禁。成功换入原图或读取失败保留可用缩略图后恢复交互，关闭及切换时的 resetView 继续执行。

同一图片组件可选接收 OCR 的 `words`、`searchMatches` 与整数索引 `activeMatch`，默认空列表及 -1。`imageWordBoxOverlay` 的 Canvas 尺寸与图像视口一致，四点词框通过图片左上角、现有 imageScale 和平移绘制。词框与 UTF-16 命中区间相交时整框高亮，全部命中使用浅色，活动命中使用强调色，缩放和平移后同步重绘。

从卡片标题开始拖动，越过面板边界后交给系统复制拖放。面板内的拖动继续用于排序和归类。

“搜索所有看板”显示跨看板的匹配结果和来源看板名称。右键选择“前往来源看板”可清除查询、切换看板并定位到原条目。

收藏或 Pinboard 的匹配结果还提供“前往历史记录”。宿主先核对同 ID 历史条目的内容指纹，再按指纹寻找实际历史 ID。成功后清除查询、筛选和多选，切到历史并定位卡片。历史仍在后台载入时可稍后重试，缺失或只有同名不同内容时显示状态并保留当前搜索与选择。

展开搜索区后，可通过“筛选”组合内容类型、来源应用和复制日期。来源应用取自当前搜索范围已加载的条目。近七天按本地日历计算，包含今天及此前六天。

卡片ListView持有键盘焦点时，Alt+1至Alt+9按当前过滤结果顺序读取条目稳定ID并复用QuickPanelHost粘贴命令；Alt+Shift+1至Alt+Shift+9请求纯文本。搜索框输入、IME预编辑、模态对话框或上下文菜单期间不触发数字粘贴，快捷序号超出过滤结果时无操作。

P05f 的 Shift 点击与精确 Shift+Left/Right 按当前展示模型的闭区间替换显式多选，列表焦点下 Ctrl+A 选择当前结果中全部 Text、Link、RichText 和 File 条目，包含视口外已加载行。普通点击和无修饰左右键建立新锚点，Ctrl 点击切换条目并更新锚点，Shift 保留锚点以支持扩展和收缩。图片、颜色与 Office 行可以成为范围端点。锚点、lead 和选中项均使用来源看板与稳定条目 ID，模型插入、删除、移动、重排及重置后合并修剪并恢复有效 lead 的当前行。展示快照为空时，修剪入口同时将 currentIndex 设为 -1。搜索、筛选、看板或显示周期变化清空完整选择状态。PanelToolbar 的只读 selectionInputPending 与 searchText 供 Main 检查 IME、preeditText 和查询同步，新增命令还要求面板可操作且无弹层。ClipboardCard 在正文视口与外层分别发出范围意图，并用命中区域避免一次点击重复派发。

P05g 在卡片列表持有焦点时，将无修饰 F2、精确 Ctrl+E 和 Ctrl+Z 分别交给重命名、现有正文编辑与条目单步撤销，忽略自动重复。入口和延后回调均核对面板展示、列表焦点、弹层、IME 预编辑与查询同步，显式多选超过一项时停用。零显式选择使用当前行，一项显式选择使用来源看板与稳定条目 ID。派发前捕获身份和原焦点，延后按当前展示快照重新定位，重排保留目标，删除或离开展示结果后结束。F2 从轻量快照的 alias 取初值，正文与撤销沿用菜单的类型能力和图片处理忙状态。三个菜单复用该派发入口，保留实际右键命中身份、关闭后执行与编辑器关闭后的原焦点恢复，菜单仅核对展示状态与其他冲突弹层。定向契约及执行边界由 tests/quick/README.md 和主流程切片报告登记。

ClipboardCard.qml承接P02c类型卡片：紧凑类型/相对时间/来源图标，文字与富文本纯文本分层、图片缓存预览、链接域名、文件图形/名称/数量、真实颜色及可读前景。微信、WeChat和Weixin来源名统一映射到PanelTokens中的微信绿主题色，不依赖图标像素；颜色卡继续显示内容真实颜色，未知来源继续使用类型色。品牌卡文字按深浅主题分别配色并保持AA对比度。所有别名/来源/文件名/标题显式PlainText，图像只用既有image provider URL，悬停/选中/键盘焦点一致。悬停遮罩和选中边框宽度也随系统动效偏好过渡。类型和相对时间固定在标题，来源文字固定在卡片底部，正文保留纵向滚动；小宽度卡片不超过列表视口。无新外网抓取或MIME解码路径。

QInputMethodEvent只证明本层保护，真实选词须桌面观察。P02a完成外壳/排版基座，P02b完成工具栏；P02c/d实施与验证见[统一前端方案](../docs/superpowers/plans/2026-11-30-paste-cards-states.md)，原生材质与整屏桌面验收仍须单列，不称像素一致。见[P02a验证](../docs/verification/p02a-panel-typography.md)。

P02d增加PanelEmptyState（历史/收藏/无结果/装载中）、清空搜索入口、缩略图载入/不可用文案、实时主题与错误恢复提示。正常高度压缩尾部时间并按可用空间分配图片；短高度保留滚动。透明色合成到已知卡底，线性亮度选择黑白前景；原始色值文字仍保留。整体140ms入场与100ms选中颜色过渡，software默认关闭，隐藏不延时。

P07a以工具栏最右侧可访问加号替代收起按钮，createBoardRequested打开同窗锚定模态表单。名称最多40个QString单元，八色来自宿主boardPalette；创建按钮仅在createBoard返回true时关闭表单，失败保留名称/颜色并显示panel.status。Enter由表单消费且预编辑期间不提交；Escape先取消表单，关闭后恢复面板原快捷键。取消不创建板块，落盘成功后由宿主通知导航并选中新板。P04f 将自定义空板说明更新为“在其他看板中右键条目，选择‘加入到看板’”，指向 P07e 已有的右键入口。268×168 DIP采用紧凑表单，保留色板与动作按钮。

P07b为自定义看板按钮添加右键菜单，复用创建表单进入编辑模式并预填当前名称和颜色；保存成功后关闭表单，失败时保留输入并显示状态。内建“剪贴板”和“收藏”看板不启用右键编辑。菜单位置使用 TapHandler 事件点映射到工具栏坐标。行为与持久化边界见[P07b验证](../docs/verification/p07b-edit-pinboard.md)。

P07c在自定义看板右键菜单加入归档操作，内建板块不显示该入口。创建看板对话框提供归档列表入口，独立对话框展示已归档看板并逐项恢复；归档不改变加号的创建操作，也不改变恢复后的当前选择。`archiveBoardMenuItem`、`openArchivedBoardsButton`、`archivedBoardsDialog` 和 `restoreBoard:<boardId>` 为真实 QML 行为契约的稳定定位名。验证状态见[P07c](../docs/verification/p07c-archive-pinboards.md)。

P07d在自定义看板的右键菜单加入`moveBoardUpMenuItem`与`moveBoardDownMenuItem`，仅活动自定义看板可排序，首尾动作按宿主边界状态禁用。菜单动作通过QuickPanelHost保存并刷新导航，归档项保持原槽位，选择和会话不变。Quick ON构建与定向离屏契约通过，详见[P07d](../docs/verification/p07d-order-pinboards.md)。

P07e在ClipboardCard右键菜单中列出当前来源以外的活动自定义看板，使用稳定`boardId`和`itemId`调用QuickPanelHost复制条目。操作沿用独立看板目录、原始MIME和异步`.mpaste`保存；详见[P07e](../docs/verification/p07e-add-items-to-pinboards.md)。

P07f支持将卡片拖到活动自定义看板按钮，以复制语义加入目标板块并保留来源条目。投放复用`QuickPanelHost::addItemToBoard`；内建、归档和来源自身不可作为目标，验证状态见[P07f](../docs/verification/p07f-drag-cards-to-pinboards.md)。

P07g在活动自定义看板内支持卡片拖排，投放到目标卡片左半区插入其前、右半区插入其后，并按稳定条目ID调用`moveItemWithinBoard`。Quick元数据v3保存条目顺序，读取v1/v2时保留默认顺序；工具栏跨板投放继续沿用P07f复制行为。离屏验证见[P07g](../docs/verification/p07g-reorder-pinboard-items.md)。

Quick卡片支持Ctrl+点击多选文本、链接、富文本和本地文件条目。按Enter或使用工具栏粘贴时，文本片段按展示顺序以空行合并为纯文本，全部为文件时生成一次去重的原生文件列表；混合类型由宿主整体拒绝并显示提示。单条选择保留原格式粘贴，Shift请求纯文本。切换看板、搜索条件或关闭面板会清除多选状态。图片与颜色卡片暂不参与组合粘贴。P08a验证见[报告](../docs/verification/p08a-multi-select-paste.md)。

P04l 将卡片类型和相对时间改为同行基线对齐，沿用 14/12 DIP 字号和对应前景色。`cardTypeTime` 横向布局允许收缩，类型宽度最多采用其隐式宽度，时间分配剩余空间，两者分别右侧省略。标题区首选高度取 22 DIP 与内容隐式高度的较大值，应用图标、通用图标及置顶标识分别保留 22/18/14 DIP 最低宽度。正文/预览位于独立滚动区，来源应用名固定在底部元信息区。常规窗口的卡片宽度随内容高度收敛到近方形，短窗保留较宽卡片并收缩正文行数，加载中和失败的图片使用主题化预览底色。早期卡片布局验证见 [P04a](../docs/verification/p04a-quick-card-layout.md)。

P09 的看板右键菜单显示当前临时队列数量并打开独立队列对话框；卡片右键菜单可将单条或当前多选按看板顺序加入队列。对话框提供重排、逆序、撤销、逐项、全部粘贴与清空。显式关闭队列视图会清空；开始粘贴时关闭只收起视图并保留队列，等待宿主在发布确认和粘贴完成后消费条目。自动粘贴关闭时单项动作改为“复制下一项”，Paste All 禁用。

队列中的“开始收集”会收起面板。回到其他应用复制，再打开队列即可查看条目并停止收集。

队列条目左侧手柄可拖到其他应用。目标接受复制后，条目从队列移除，可用“撤销”恢复。

导航视口使用最后一次延迟测得的完整内容宽度作为ListView缓存范围，确保被裁切的看板委托仍进入Tab焦点链；直接将contentWidth绑定到cacheBuffer会形成尺寸反馈，不采用该路径。

Ctrl+N 在当前看板新建文本。也可在看板右键菜单新建；宽窗口的工具栏提供独立按钮。卡片右键可以改别名或编辑纯文本正文，Ctrl+Enter 保存，Esc 取消。

文本与富文本卡片菜单的“撤销正文编辑”恢复该看板最近一次成功编辑的原始 MIME。图片卡片使用同一撤销入口，显示“撤销图片编辑”，颜色卡片显示“撤销颜色编辑”。菜单打开及撤销状态变化时核对可用性，操作后恢复仍可见面板的原卡片焦点。

图片卡片右键菜单提供顺时针旋转 90°、逆时针旋转 90°、水平翻转和垂直翻转。菜单捕获来源 board/item ID 和操作后调用宿主，按来源看板的图片处理状态更新启用状态。图片处理与保存完成后沿现有条目更新刷新卡片和原图预览，状态栏显示结果。

PanelOcrResultDialog 从图片卡片右键的“识别图片文字”打开，显示来源绑定的加载、错误、OCR 输入图片与可选纯文本。普通尺寸同时显示图片和正文，panelHeight 低于 240 DIP 时使用图片与文字页，默认正文页，页切换与查找共享一行以保留短窗正文、复制和关闭入口。图片只消费 host.ocrResult 提供的快照 URL、尺寸、加载及独立图片错误，正文复制继续等待 copyPending/copied/copyError 反馈，“重新识别”调用 host.refreshItemOcr()。

OCR 等待标识复用共享 `tokens.motionEnabled`。`ocrPendingIndicator` 使用 22×22 DIP 槽，动效开启时显示并运行 `ocrPendingBusyIndicator`，关闭时显示 `ocrPendingStaticIcon` 的静态 image 图标。两种标识均保留“正在识别”的可访问名称，等待正文占位与可访问描述沿用 `statusText`，Ready 或关闭后结束等待显示。

OCR 查找采用忽略大小写的字面量匹配，首次“下一处”生成全部 UTF-16 `{start,length}` 命中并选中首项，再次调用循环到下一项。`searchMatches` 为可观察数组，`activeMatch` 为从 0 开始的活动索引，无活动项时为 -1；正文选择、滚动和图上高亮使用同一命中。查询、正文、来源变化与关闭会清空旧命中，输入法组合期间暂停查找并清除活动选择。弹层纳入 popupOpen，面板隐藏时关闭，关闭后恢复原焦点。

OCR 的新复制反馈会清空此前的无匹配提示，让复制中、失败、取消及成功状态显示在既有页脚。之后再次查找仍可显示新的无匹配提示。
Quick 卡片菜单的“保存到文件”仅向支持文本、HTML 或图片保存的条目显示，按来源 board/item ID 发起宿主命令。文件选择器关闭后，将焦点还给仍可见面板中的原卡片。

富文本正文复用 PanelItemEditor 的 RichText 模式。openText 依据 itemEditorData 的 canEditRichText 选择 HTML 草稿，保存时将 getFormattedText(0, length) 和打开时的 editRevision 交给宿主。打开后未修改即保存会直接关闭，取消与关闭仅清理本地草稿。初始格式文本在赋值后规范化保存，提交时比较当前格式文本，因此无需依赖用户输入信号标记修改。Ctrl+Enter 与 Esc 沿用 IME 预编辑保护。后端拒绝含资源或不支持 MIME 的条目时，编辑器显示原因并禁用保存。

颜色卡片右键的“编辑颜色”打开 `PanelColorEditor`，固定来源看板、条目 ID 和打开时的完整 MIME 版本。弹层提供六位 HEX 与实时色块，原生颜色增加 Alpha 整数输入，文本颜色使用 Alpha 255。Ctrl+Enter 提交，IME 组合期间禁止提交并保留 Escape 组合处理。取消清理草稿，保存失败保留输入和原因，无变化保存仍交宿主核对版本。输入区可在短窗滚动，HEX 或 Alpha 获得焦点时按实际视口揭示字段，输入视口或内容高度变化后继续揭示当前聚焦字段。面板隐藏时关闭弹层，关闭后恢复有效的原焦点。

链接卡片右键提供“复制干净链接”“复制为 Markdown”“复制标题”和“粘贴为 Markdown”。菜单打开时通过 `refreshLinkActions` 读取来源能力，标题为空时禁用复制标题，发布 pending 期间禁用四项。动作捕获真实来源看板与条目 ID，全局搜索结果继续使用卡片的来源身份。宿主确认发布成功后关闭面板，失败显示状态并允许重试。Markdown 粘贴使用唤起面板前捕获的目标，自动粘贴关闭时完成纯文本复制。

单条纯文本卡片右键的“本地润色”打开 `PanelWritingResultDialog`。弹层固定来源 board/item ID，仅显示匹配的 `host.writingResult`，以 `TextEdit.PlainText` 提供可选择的只读正文。界面提示“仅在本机处理所选文本”，展示等待、错误和输出长度上限，并提供设置、重试、取消及确认复制。复制反馈保留在弹层中，等待标识遵循共享动效偏好，关闭动效时显示静态图标。弹层纳入 `popupOpen`，面板隐藏或切板时关闭，关闭清理请求并恢复有效的原焦点。

P17b 的 `findRelatedItemsMenuItem` 为单条纯文本提供“查找相关条目”。`PanelRelatedItemsDialog` 的 `openForItem` 只固定来源，`startRelatedItemsButton` 才发出本机查找请求。滚动正文显示来源看板最近 8 条合格文本、最多 3 条结果的范围，独立默认关闭开关的设置指导，以及未知/排除来源和旧记录敏感标记的覆盖限制。相关结果复用 `host.writingResult`，仅接受 related 模式及来源身份匹配的状态，所有标题、摘要、看板名和错误均用 PlainText。等待标识与 PanelScrollView 遵循共享动效偏好，等待、取消、错误重试、候选/跳过数量和空结果都有对应状态。`showRelatedItem:<id>` 先交宿主核对，再按实际返回行定位并关闭清理，未载入或失效时保留弹层反馈。Main 在前一个推理弹层关闭并清理后再打开另一个，切板、隐藏和显式关闭取消请求，跳转过程允许宿主先核对再切到来源看板。

## P13d1 历史保留设置

保留策略使用 Quick 托盘打开的共享 QWidget 内容与专用 QDialog。`showPanel()` 与 `togglePanel()` 在设置会话期间只激活当前设置或确认窗口，旧隐藏周期在打开设置前完成，策略保存成功后面板继续关闭。QML 的 showCycle、隐藏动画与既有发布入口继续由 host 管理。

## P04j 归档看板名称

归档看板列表的 `archivedBoardTitle:<boardId>` 使用 `Text.PlainText` 显示原始名称，包含标签和实体的名称按原文呈现，长名称继续使用右侧省略。

P14k 的 Main 面板透明度与入场位移使用独立 NumberAnimation。展示状态变化先停止旧动画、同步目标，再按共享偏好启动或立即写入终态。关闭偏好会同步停止两处动画并完成隐藏期宿主回调，沿用 140 ms OutCubic 和原收起/反向唤起语义。独立真实源组件契约见 tests/quick/tst_mainMotion.qml，验证边界见 [P14k 报告](../docs/verification/p14k-main-entry-motion.md)。


P14l 的 Main 数据通知先调用 C++ 宿主 selectionChangeNeedsPrune(roles)，仅明确的纯展示通知跳过 scheduleSelectionPrune 和 selectionEntries。QML 未编码角色枚举数字。旧合成宿主未提供判定接口时继续修剪，插入、删除、移动、reset 与 layout 通知沿用原调度。完整来源身份、选中集、anchor、lead 与 current 的保守恢复保持由原修剪函数负责。验证见 [P14l 报告](../docs/verification/p14l-presentation-selection-prune.md)。

P03i 的展开搜索按当前看板实测按钮宽度与工具栏一半宽度的较小值预留导航。正文、预编辑或输入法组合存在时，搜索框在左右 padding 以外至少保留一个 toolbarIconSize 的文字宽度。空搜索仍使用原胶囊最小宽度，窄窗看板由既有键盘揭示路径访问。布局与真实源组件回归见 [P03i 报告](../docs/verification/p03i-long-board-search-width.md)。
