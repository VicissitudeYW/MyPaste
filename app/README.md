# app/

共享应用层，负责剪贴板业务逻辑、看板与历史会话管理、Paste Stack 会话以及不依赖具体 UI 框架（Widgets / Qt Quick）的抽象契约。

## 核心职责
- `ClipboardApplication`：应用生命周期、全局快捷键、面板显隐与跨界面协调。
- `ClipboardBoardSession`：看板/历史条目增删改查、异步复制与持久化协调、过期清理与保留策略。
- `ClipboardBoardActionService`：条目导出、编辑、颜色/图片处理、链接预览与 OCR 调度。
- `PasteStackSession`：顺序粘贴队列、消费与最近一次消费撤销。
- `ClipboardPresentation`：面向 UI 宿主的只读模型与交互契约。

## 依赖边界
`app/` 不得直接依赖 `widget/`、`quick/` 或 `QtWidgets` / `QtQuick`，由 `cmake/CheckApplicationBoundary.cmake` 在构建时自动守卫。
