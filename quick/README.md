# quick/

Qt Quick 面板宿主与 C++/QML 桥接层。

## 核心职责
- `QuickPanelHost`：管理 Quick 面板窗口、系统托盘、手动 popup 菜单、全局快捷键响应与面板显隐。
- `ClipboardQuickModel` / `QuickBoardSearchFilter`：向 QML 暴露剪贴板条目模型、搜索与周期筛选。
- `QuickCardIcons` / `ClipboardImageProvider`：来源应用图标提取（Windows EXE 原生最大帧与系统回退）及图片异步提供。
- `QuickNativeDrag` / `QuickPanelAcrylicBackdrop`：原生拖放、临时 PNG 导出与可选背景材质支持。
