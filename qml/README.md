# P02最小Quick面板

Main.qml是独立ApplicationWindow，资源qrc:/p02/qml/Main.qml；Basic Controls、应用字体、深浅配色、横向卡片、板块选择、搜索及失败/空状态。

只消费QuickPanelHost和安全roles，以board内稳定item ID发命令，不拼装MIME/原生发送。图片经image://clipboard/<version>，不读本地正文文件；预览Text.PlainText。预编辑时不提交筛选/Enter动作，下键进入卡片，Enter/双击原格式，搜索框及卡片焦点下Shift+Enter纯文本，Esc/收起取消等待。

QInputMethodEvent只证明本层保护，真实选词须桌面观察。Paste布局/材质P03、类型卡片P04、动效/性能P14未在本片完成；使用合成截图检查字形、对比度和焦点。
