# qml/

Qt Quick 面板前端（`--ui=quick`），通过 `qml.qrc`（前缀 `/p02`）打包。

## 核心组件
- `Main.qml`：主面板容器、工具栏联动、键盘导航与弹层协调。
- `PanelTokens.qml` / `PanelMotion.qml`：主题色板、字体、圆角与动效配置（支持减少动态效果）。
- `ClipboardCard.qml`：多样式剪贴板卡片（Still / Aurora / Glow / Borealis / Poster）。
- `PanelToolbar.qml` / `PanelSearchFilters.qml` / `PanelEmptyState.qml`：看板导航、搜索与类型筛选。
- `PanelItemEditor.qml` / `PanelColorEditor.qml` / `PanelImagePreview.qml` / `PanelOcrResultDialog.qml`：正文/颜色编辑、图片预览与 OCR 结果弹窗。
- `FloatingPasteStack.qml` / `PanelClipboardSettings.qml` / `PanelMotionSettings.qml`：光标旁快速粘贴栈与设置界面。
