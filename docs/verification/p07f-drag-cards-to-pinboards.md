# P07f Quick 卡片拖放到自定义看板

**状态：已完成。** Quick ON Windows 构建通过，聚焦离屏契约 `quickCardCanBeDraggedToActiveCustomBoard` 通过。

卡片拖到活动自定义看板按钮时复用 `QuickPanelHost::addItemToBoard`，以复制语义加入目标板块。来源看板和来源条目保持不变，原始 MIME 沿用独立 `.mpaste` 目录中的保存流程。内建板块、归档板块和来源自身不接受投放。

`ClipboardCard` 在 `DragHandler` 激活时调用 `Drag.start()`，在释放且拖动仍活动时调用 `Drag.drop()`。Qt Quick 的 `Drag.active` 绑定随 handler 变为 false 时会取消拖动序列，不会产生 `DropArea.dropped`，所以拖动反馈出现仍不足以完成投放。

契约最初在拖动开始前缓存目标按钮坐标。列表布局在拖动事件处理中重排导航项后，该坐标已不再落在 `DropArea` 内。契约现在在拖动激活后读取按钮位置，再验证目标命中、来源保留、目标副本及原始 MIME 持久化回读。

验证命令为 `tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory build/p02-qml-build -Parallel 4`，随后在 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickCardCanBeDraggedToActiveCustomBoard` 下运行单项 `application_contracts` CTest。构建输出包含既有 Qt AutoMoc 与可选 Vulkan 头文件警告，目标和测试均成功。

离屏契约使用合成条目和 software Quick backend，没有打开可见桌面窗口、EmEditor或系统剪贴板。真实桌面视觉与手动拖放体验不在本切片验证范围内。
