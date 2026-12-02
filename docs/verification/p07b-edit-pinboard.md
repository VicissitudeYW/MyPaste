# P07b 自定义 Pinboard 改名与配色验证

## 行为

Quick 工具栏中的自定义看板按钮接受右键操作并显示“重命名和配色”菜单项。编辑入口复用创建看板对话框，打开时载入当前标题和颜色。保存成功后导航立即显示新标题与颜色，表单关闭，当前看板选择、会话对象和 UUID 保持不变。内建“剪贴板”和“收藏”按钮没有编辑入口。

看板 ID 必须是小写、无花括号、带连字符的规范 UUID，并且对应已登记的自定义看板。更新接口先复制元数据列表并验证标题冲突，再交由 `QuickBoardMetadataStore` 写入。存储层使用 `QSaveFile`，禁用直接写入回退，完整写入后调用 `commit()`。只有保存成功，宿主才替换内存元数据、清除状态并发出 `navigationBoardsChanged`。格式错误、未知/内建 ID、重名或保存失败不会发布候选元数据。编辑失败时表单保留输入，允许用户修正后重试。

## 验证证据

- Quick ON 定向构建通过。该结果来自本任务收到的当前验证状态。
- `quickPanelEditsCustomBoardTitleAndColorFromContextMenu` 的最终 QtTest 日志位于 `build/p02-qml-build/p07b-contract-c52c6ed04d484f5eb6266dbf25fbfc0c/artifacts/application-contracts.txt`，结果为 3 passed、0 failed、0 skipped。该次结果包含 QtTest 初始化、目标用例和清理。
- 目标用例覆盖内建看板右键无菜单、自定义看板编辑、规范 UUID 拒绝、中文标题与颜色更新、选择/会话/UUID 保持，以及第二个宿主从同一元数据路径恢复编辑结果。
- 重名和原子保存失败时，契约均核对内存导航、选择和磁盘字节未变，并断言表单保留输入；恢复原子保存路径后重试成功。

此次验证使用隔离测试对象、临时 `pinboards.json` 和 offscreen Quick 渲染。没有进行 EmEditor、日常窗口或系统剪贴板测试，也没有运行桌面 GUI 验收。
