# Qt Quick适配与宿主

仅MPASTE_ENABLE_QUICK_UI=ON编译；Widgets默认。Quick直接建立sessions/application/QQmlApplicationEngine，不构造隐藏MPasteWidget。

- ClipboardQuickModel：只读QAbstractListModel，转发插入/删除/移动/重置与显示通知；没有可通向原始model的sourceModel属性。提供稳定ID、512字符预览/标题/别名、类型、来源、时间、状态、颜色和图片URL，不返回ClipboardItem、MIME或QPixmap。
- ClipboardImageProvider：独立共享QImage cache，GUI线程准备快照，请求线程只读加锁缓存。默认同时约束16MiB像素和512项，LRU淘汰，同key更新后旧token失效，sourceSize超过4096拒绝。缩略图经既有后台service。
- QuickPanelHost：窗口/选择/托盘与稳定ID命令，显示前固定目标；发布确认才隐藏/调用共同粘贴控制器/重排，失败保留面板，隐藏/切板块/搜索/销毁取消等待。
- QuickPanelPresentation：仅几何/字体纯策略。以Qt DIP计算16边距、360首选高度并约束小工作区，支持负坐标且不再限制1280宽；字体优先实际可用的PingFang SC/苹方-简等，缺失时采用已安装回退。QuickPanelHost只向自身QML暴露uiFontFamily，不全局改Widgets字体。

P02a使用无边框透明Tool窗口，唤起仍按原有光标屏幕选择并在显示前固定外部目标；显示后的单次几何校正、当前窗口屏幕/工作区变化不重新捕获目标。QML基础参数见PanelTokens，小工作区的卡片内容可纵向滚动；工具栏/类型卡片完整复刻后续由P02b/c处理。原生字体探针与离屏布局证据分开，见[P02a](../docs/verification/p02a-panel-typography.md)。

engine拥有provider；模型/provider共享缓存状态，不持有易悬空的provider指针。请求线程不读盘/懒MIME/QPixmap。淘汰图片可在显示时重新准备，URL不含正文/路径。Windows非部署Quick构建生成build-local qt.conf，部署开启时windeployqt扫描qml，包实测留P15。当前搜索限载入预览，P02a–d承接P03/P04视觉范围而不自动勾选整片。见[工具](../tools/windows/README.md)及[验证](../docs/verification/p02-qml-adapter.md)。
