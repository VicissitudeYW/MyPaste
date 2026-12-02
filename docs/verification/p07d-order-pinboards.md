# P07d Quick 自定义看板排序

**状态：离屏契约验证通过。** Quick ON 构建成功，定向契约为 3 passed、0 failed，`git diff --check` 通过。验证使用 Quick ON 构建 `build/p02-qml-build`，契约日志位于 `build/p02-qml-build/p07d-contract-87fe05a6693b4a5c80b3de8e5b639bd6/artifacts/application-contracts.txt`。

`quickPanelReordersCustomBoardsAndPreservesArchivedEntries`使用新建的临时目录和 v2 元数据，初始顺序为活动看板、归档看板、活动看板、活动看板。测试初始化真实 `QuickPanelHost` 与 Quick 窗口，通过 `toolbar.editBoardRequested` 信号打开现有上下文菜单，再点击首个活动看板的下移项和末个活动看板的上移项。

契约检查活动导航及序列化 JSON 顺序、归档项槽位和归档状态、首尾菜单禁用、非法方向与非规范/内建/未知/归档 ID 拒绝。Clipboard、Favorites、三个活动会话与归档会话均带一条合成记录，并检查排序前后选择 ID、session 指针及行数稳定。最后把元数据目标路径临时替换为同名目录，验证原子保存失败后导航、选择、会话、行数及保留文件字节不变，再恢复测试目录。

验证命令为 `cmake --build build/p02-qml-build --parallel`，以及设置 `QT_QPA_PLATFORM=offscreen`、`QT_QUICK_BACKEND=software` 和 `MPASTE_APPLICATION_CONTRACTS_FILTER=quickPanelReordersCustomBoardsAndPreservesArchivedEntries` 后运行 `MPaste.exe --test-profile <新临时 profile> --application-contracts`。测试使用自身的临时文件和合成条目，不访问日常历史或系统剪贴板，也没有打开可见桌面窗口。离屏验证不覆盖日常桌面右键操作或窗口视觉验收。

首次运行发现夹具中的 v2 活动板块缺少必需的 `archived: false` 字段，修正夹具后契约通过。差异审查还要求无效 ID、非法方向与边界请求不改写状态文本，宿主现在对此仅返回 `false`，契约同时检查状态文本保持不变。构建仍输出既有的 AutoMoc 提示，测试环境也提示 Qt `lib/fonts` 目录不存在，这两项均未影响本次构建或契约结果。
