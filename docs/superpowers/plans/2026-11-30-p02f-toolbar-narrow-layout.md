# P02f 工具栏窄宽度精修

**状态：** 用户已批准方案 A；实现范围仅限 Quick 工具栏宽度分配和对应契约。用户截图为 451×44 像素裁切图，不能据此推断实际 DIP 或显示缩放；将布局职责作为稳定契约覆盖普通和紧凑窗口。

1. 在 `tests/quick/ApplicationContracts.cpp` 为 1440、800、300、268 DIP 窗口断言搜索贴左、收起贴右、导航视口占用两者间剩余宽度。
2. 先运行新契约，确认当前内容居中/视口随内容缩小的实现失败。
3. 在 `qml/PanelToolbar.qml` 让工具栏 Row 填满父项，让横向 ListView 固定占用计算出的剩余宽度。
4. 保持每个导航项的自然内容宽度上限、文本省略、视口裁切、稳定 boardId 与当前选中/焦点滚动逻辑。
5. 不改搜索行为、IME、剪贴板/粘贴控制器、卡片布局或 P02g 动效。
6. 重跑新增 RED→GREEN 契约、完整 Quick 应用契约、CTest 与 Widgets 配置回归。
7. 检查普通/紧凑宽度的合成工具栏截图，并核对布局实测几何与标题可见区域。
8. 更新 `qml/README.md`、`tests/quick/README.md`、P02f 验证记录和 `.agent/MEMORY.md`。
9. 构建当前 Quick 源码，沿用此前授权更新并启动日常 Quick 实例供用户核对。
10. 保留本片过程材料，等前端切片全部完成后再通过 C01 统一清理入口处理。
11. 收尾只暂存本片源码、测试、文档与 CSV；不推送或发布。

**根因证据：** 当前 `PanelToolbar.qml` 将子项放在 `anchors.centerIn` 的 Row 中，且 ListView 宽度为 `min(availableNavigationWidth, contentWidth)`；因此有剩余空间时整组仍收窄居中，导航区无法占满工具栏的可用槽位。Qt Quick 文档区分 ListView 视口宽度与内容宽度，二者无需相等；本片将这两个尺寸按各自职责布局。

**验证限制：** 451×44 截图不含窗口/DPI 元数据；隔离合成图只验证 QML 几何，不作为原生桌面缩放或苹方实际渲染验收。
