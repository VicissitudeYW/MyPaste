# Quick底部面板

Main.qml是独立ApplicationWindow，资源qrc:/p02/qml/Main.qml；无边框透明Tool顶层、圆角半透明底层和GPU软阴影，Basic Controls、横向卡片、板块选择、搜索及失败/空状态。没有用桌面截图伪造模糊，真实原生材质仍留P02d验收；software渲染不加载阴影。

PanelTokens.qml是普通QtObject（颜色类型从QtQuick导入），集中面板/卡片半径、留白、字阶、行距及深浅色；同目录资源一起打包。根ApplicationWindow.font使用宿主从Qt字体库选择的uiFontFamily，显式属性传播给所有Controls；字号12/14/16/18逻辑像素，400/500/600字重。未安装苹方时明确回退，不打包本机字体文件，也不改Widgets全局字体。8 DIP透明阴影留边在宿主矩形内，16 DIP宿主边距不是Paste官方测量值。

面板取消旧320×300最小尺寸，小工作区由宿主约束；工具栏极窄时可横向滚动，卡片保留横向列表。卡片内为纵向Flickable，短高度时缩减内边距和底部预留，正文/时间可滚入视口；正常高度仍填满卡片。QWindow尺寸与Quick内容布局异步更新，合成截图等待实际surface边界后保存。

只消费QuickPanelHost和安全roles，以board内稳定item ID发命令，不拼装MIME/原生发送。图片经image://clipboard/<version>，不读本地正文文件；预览Text.PlainText。预编辑时不提交筛选/Enter动作，下键进入卡片，Enter/双击原格式，搜索框及卡片焦点下Shift+Enter纯文本，Esc/收起取消等待。

QInputMethodEvent只证明本层保护，真实选词须桌面观察。P02a只完成外壳/排版基座；P02b工具栏、P02c类型卡片、P02d状态材质与整屏验收尚未完成，不将本片视为几乎1∶1的最终UI。见[P02a验证](../docs/verification/p02a-panel-typography.md)。
