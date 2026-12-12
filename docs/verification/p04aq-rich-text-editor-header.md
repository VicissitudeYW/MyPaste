# P04aq 富文本编辑气泡头栏高度

2026-12-12 对照 Paste 预览图及 P04ac 的长期浅色证据，修复富文本正文被工具栏空白向下挤压的问题。`PanelItemEditor` 的工具栏行显式关闭纵向填充，普通模式固定为 32 DIP、Compact 固定为 28 DIP；正文滚动区继续取得剩余高度，保存、取消、格式操作、焦点导航与工作区夹限入口不变。

源 QML 焦点测试增加几何保护：工具栏高度必须符合当前紧凑模式，正文滚动区映射到气泡背景后的起点必须等于 Dialog 内边距、工具栏高度与列间距之和，且滚动区保有正高度。映射到背景进行比较，避免把 `contentItem` 的局部 `y` 与 Dialog padding 混为同一坐标系。宿主浮层契约也直接定位头栏，在常规编辑和 220 DIP 短工作区分别断言 32 DIP 与 28 DIP。

| 验证 | 结果 |
| --- | --- |
| Windows Quick Debug、Tests 构建 | `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04aa-editor-header`，exit 0 |
| 源组件焦点/几何测试 | `tst_itemEditorFocus.qml`，11 PASS / 0 FAIL / 0 SKIP；覆盖新建、纯文本、富文本、重命名可见性、格式按钮、方向键和提交入口 |
| Quick 宿主浮层契约 | `quickFloatingSurfacesFitWorkAreaAndCloseWithPanel`，3 PASS / 0 FAIL / 0 SKIP；生成浅色、深色及短工作区画面，编辑/预览关闭与原始内容保持通过 |
| 差异格式检查 | `git diff --check`，通过 |

普通模式的正文滚动区顶部为 50 DIP（10 DIP 内边距 + 32 DIP 工具栏 + 8 DIP 间距），Compact 为 40 DIP（8 + 28 + 4）。与此前 P04ac 长期截图正文起点约 138px 相比，新浅色组合帧中的正文区从气泡顶部约 50 DIP 开始，正文文本自身再内缩 14 DIP；格式按钮仍居中。宿主契约显式核对了常规和 Compact 头栏数值，深色及短工作区也已核对。

- 浅色主面板：[editor-panel-light.png](p04aq-rich-text-editor-header-evidence/editor-panel-light.png)
- 深色主面板：[editor-panel-dark.png](p04aq-rich-text-editor-header-evidence/editor-panel-dark.png)
- 浅色短工作区：[editor-short-light.png](p04aq-rich-text-editor-header-evidence/editor-short-light.png)
- 深色短工作区：[editor-short-dark.png](p04aq-rich-text-editor-header-evidence/editor-short-dark.png)

截图由独立合成历史、Quick Debug、offscreen/software 隔离宿主生成，不接触系统剪贴板或日常 profile。offscreen 平台会提示不支持窗口 mask；此类提示不属于头栏几何断言，也不能证明 DWM、实体 DPI 或真实桌面外观。本切片未生成或安装 Release，也未切换桌面快捷方式。

下一项有明确参考差异的是卡片右键菜单：Paste 展示左侧操作图标、居中文字和右侧快捷键列，当前 `StyledMenuItem` 仅展示标签；实现时应保留现有菜单顺序、action 身份与行为。其他开放的宏观验收包括 P14n 动效、真实多显示器/DPI，背景材质改为后续单独评估的非 DWM Acrylic 方案。
