# Quick 程序化定位动效

日期：2026-12-17
范围：`QUICK-LOCATE-MOTION-1` 的已批准默认方案。

## 实现

- `qml/Main.qml` 以稳定 `boardId + itemId` 追踪程序化目标；通过 `ListView.positionViewAtIndex(..., ListView.Contain)` 和实际布局测量取得目标位置，不依赖固定卡片步距。
- 动画仅驱动横向列表 `contentX`。关闭面板/交互动效时同步到终点；普通单项左右键选择仍即时定位。
- Ctrl+G 回显、搜索回车及 Shift 范围延伸进入动画路径。模型插入、删除、移动和重置期间按身份重新解析，目标消失时取消。
- 列表按下/拖动、水平和垂直滚轮、水平滚动条与键盘选择可中断当前定位，后续操作接管视口。
- `tests/quick/tst_mainMotion.qml` 使用合成模型与真实 QML `ListView`，覆盖双向完整远跳、Ctrl+G 回显、搜索回车、Shift 键盘范围扩展和真实鼠标 Shift 点击部分露出的卡片、前插/移动后的重复 `(boardId,itemId)` 身份、删除与 reset 取消、水平/垂直滚轮、键盘、滚动条及列表空隙拖动接管。拖动断言以动画进行中的实际 `contentX` 为基线，并从相邻可见卡片的空隙起拖，证明视口后续变化来自用户操作而非动画进度。合成全局结果提供真实的两种板 ID 和重复条目 ID。
- 搜索夹具实现 `setSearch()` 并派发 `searchChanged`，避免测试宿主缺口造成 QML TypeError。夹具先装入模型、将 ListView 定位回起始位置再显示并读取 delegate，消除全套测试复用视口位置后的偶发初始化失败。

## 验证

- `qmltestrunner.exe -input tests/quick/tst_mainMotion.qml`，Qt 6.11.2 Hidden/offscreen/software：40 通过、0 失败、0 跳过。原始输出：`build/quick-locate-motion-20261217/final-verified/results.txt`。
- 专项日志无 QML `TypeError` 或 `ReferenceError`。结束时仍报告 1 个 QML 项目正在异步创建；它是已保留的测试引擎生命周期警告，不作无警告宣称。
- Windows 开发 Quick/test 构建：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev`，退出码 0。CMake 报 Vulkan headers 不可用，构建仍成功；AutoMoc 对 `widget/MPasteWidget.cpp` 中的 moc include 有警告。
- `MPASTE_APPLICATION_CONTRACTS_FILTER=quickLocatedResultKeepsIdentityAcrossDeferredChanges`，开发版 `MPaste.exe` 加唯一 `--test-profile`、offscreen/software：24 通过、0 失败、0 跳过。资料保存在 `build/quick-locate-motion-20261217/host-contract/isolated-profile/artifacts/application-contracts.txt`。测试只用合成历史/收藏与隔离 profile，不使用系统剪贴板或日常数据；offscreen 插件对窗口 mask 的警告保留在日志中。
- 边界、运行时 profile、Windows receiver 和 paste focus 四个基础 CTest 均通过：4/4；第一次在缺少 Qt/MinGW `PATH` 的调用中返回 `0xc0000135`，随后补齐隔离工具链环境并通过。最终命令结果未把那次加载失败计为测试通过。
- `cmake -P cmake/CheckApplicationBoundary.cmake` 与 `git diff --check` 通过。

## 未验收

- 未运行 Release 打包、未更换桌面 `MyPaste.lnk`，也未启动或关闭日常实例。
- Hidden/offscreen/software 结果不等于真实桌面键鼠体验、物理 DPI、Windows 合成/裁剪或目视验收；这些留待后续动效与视觉收口后统一验收。
- 本轮未改持久化结构、剪贴板采集、选择顺序和粘贴消费。
