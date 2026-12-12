# P04ar 卡片菜单图标与操作名列复刻

2026-12-12，按 Paste 官方[操作菜单参考](https://pasteapp.io/help/paste-on-mac)及本地 `build/p03j/references/official-paste-actions.png`，复刻卡片右键菜单左侧线图标与中间操作名。参考原图摘要 `0595646C03218A737E44A9FEAB210E7962160403475E0F05D6F3D38F71B210AD`；保留当前菜单功能集合、顺序和行为，未照图添加额外功能。

`Main.qml` 的 `StyledMenuItem` 增加仅供展示的 `menuIcon`、`shortcutHint` 属性。新布局由 `StyledMenu.actionColumns` 控制，只在卡片菜单和加入到看板子菜单启用；看板右键菜单维持原样。图标槽 18 DIP，文字距内容左沿 28 DIP，子菜单箭头单独占位；`shortcutHint` 保留为后续行为切片的布局接口，但当前不填充提示，因为列表快捷键在 Popup.Window 打开时不执行。图形由随包 `PanelIcon` 绘制，随当前前景色变化，不依赖图标字体或额外图片。

现有 F2、Ctrl+E、Ctrl+Z、Space 处理仍由卡片列表在获得焦点时消费；菜单弹出时列表处理被门控，因此菜单暂不展示快捷键提示，避免暗示键位可在弹层内执行。让这些键在菜单内可用需要单独的行为切片，再恢复对应提示；本片不注册新快捷键，也不改变按键目标。

通过 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04aa-editor-header` 复用前片目录增量构建，exit 0；最终日志为 `build/p04ar/build-final4.log`。`git diff --check` 通过。构建仍输出既有 QDateTime 弃用、QSignalSpy narrowing 和 MPasteWidget AutoMoc 警告。

隔离宿主精确运行 `quickItemMenuKeepsIconAndLabelColumns,quickEditKeysUseStableItemTargets`，最终结果为 4 PASS / 0 FAIL / 0 SKIP。菜单契约核对浅深布局几何、提示列留空、子菜单箭头留位、当前来源身份、选中和禁用状态，并逐一检查六行图标槽内真实绘制的像素；不触发操作且原 MIME 不变。既有契约继续保护编辑、重命名与撤销的稳定条目目标。

最终运行目录为 `build/p04ar/run-77080a10a40a407381aa96fd23d80c1a/`。长期证据：[浅色菜单](p04ar-card-menu-evidence/menu-light.png)、[深色菜单](p04ar-card-menu-evidence/menu-dark.png)与[定向结果](p04ar-card-menu-evidence/application-contracts.txt)。offscreen 的 6 条 window mask 警告和 stderr 的 Qt 字体目录警告单独保留；没有 Binding loop、ReferenceError 或 TypeError。

两次前置失败分别是 offscreen 配置参数将绝对盘符中的冒号拆开，以及子菜单标题沿错误的 QObject ownership 范围查找。前者改回纯 `offscreen`，后者查主窗口的对象树。早期截图只有选中图标的原因是 Canvas 尚未完成绘制，补充真实图标像素等待后，普通和禁用图标均正确显示，无需增加产品重绘补丁。仅检查组件 visible/name 的旧断言不足以证明图标已绘出。

所有动态验证使用独立合成 profile、临时目录和 offscreen/software；独立 Popup.Window 截图不代表 Windows 原生材质、物理 DPI 或真实桌面验收。本片不生成或安装日常 Release，不切换桌面快捷方式。

Qt API 已经 Context7 查询，并对照[官方 MenuItem 文档](https://doc.qt.io/qt-6/qml-qtquick-controls-menuitem.html) HTTP 200 核对。Context7 未覆盖精确 6.11.2，返回当前 Qt 6 文档；所用菜单、contentItem 与 Canvas 接口均在本机 Qt 构建验证。
