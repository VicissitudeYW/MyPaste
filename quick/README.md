# Qt Quick适配与宿主

仅MPASTE_ENABLE_QUICK_UI=ON编译；Widgets默认。Quick直接建立sessions/application/QQmlApplicationEngine，不构造隐藏MPasteWidget。

- ClipboardQuickModel：只读QAbstractListModel，转发插入/删除/移动/重置与显示通知；没有可通向原始model的sourceModel属性。提供稳定ID、512字符预览/标题/别名、类型、来源、时间、状态、颜色和图片URL，不返回ClipboardItem、MIME或QPixmap。
- ClipboardImageProvider：独立共享QImage cache，GUI线程准备快照，请求线程只读加锁缓存。默认同时约束16MiB像素和512项，LRU淘汰，同key更新后旧token失效，sourceSize超过4096拒绝。缩略图经既有后台service。
- QuickPanelHost：窗口/选择/托盘与稳定ID命令，显示前固定目标；发布确认才隐藏/调用共同粘贴控制器/重排，失败保留面板，隐藏/切板块/搜索/销毁取消等待。

engine拥有provider；模型/provider共享缓存状态，不持有易悬空的provider指针。请求线程不读盘/懒MIME/QPixmap。淘汰图片可在显示时重新准备，URL不含正文/路径。Windows非部署Quick构建生成build-local qt.conf，部署开启时windeployqt扫描qml，包实测留P15。当前搜索限载入预览，视觉对齐仍属P03/P04。见[工具](../tools/windows/README.md)及[验证](../docs/verification/p02-qml-adapter.md)。
