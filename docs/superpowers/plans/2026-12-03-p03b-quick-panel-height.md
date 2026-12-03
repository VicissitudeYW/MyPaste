# P03b Quick 面板高度调整

1. 依据设计基线 S02 接通面板上缘拖动。
2. 在 `qml/Main.qml` 顶部放置可见握柄和竖向调整光标。
3. 按下时记录当前高度及全局纵坐标。
4. 移动时使用全局坐标计算高度，避免面板自身移动造成抖动。
5. 在 `quick/QuickPanelHost` 保存运行期首选高度。
6. 交给 `QuickPanelPresentation::bottomPanelGeometry` 锚定当前工作区底边。
7. 高度至少为 168 DIP，较矮的工作区可以再裁剪。
8. 沿用低于 240 DIP 时的紧凑布局。
9. 打开面板或显示器工作区变化时恢复首选高度。
10. 用现有离屏几何契约覆盖底边锚定与重新打开后的高度。
11. 用 Quick Windows 构建和差异检查收尾。
12. 更新 `.agent/MEMORY.md` 并提交本切片。
