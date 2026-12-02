# P07c Quick 自定义看板归档设计

## 意图

让自定义看板可暂时从日常导航中收起，并可从归档列表恢复；归档保留稳定 UUID、会话及条目文件。

## 目标与边界

- 自定义看板右键菜单增加“归档看板”，内建剪贴板/收藏不能归档。
- 归档看板从普通导航隐藏，名称和颜色保留在归档列表中，可逐个恢复。
- 当前看板被归档时切换到剪贴板板块，若不存在则选取第一个可用内建板块。
- 归档/恢复在元数据写入成功后才更新内存状态；失败不改变导航、选择和文件内容。
- 旧版 `version: 1` 自定义看板元数据继续读取，字段缺省表示未归档；新写入使用带 `archived` 布尔值的 `version: 2`。
- 不移动、重命名或重写 `.mpaste` 文件，不删除看板，不改变 Widgets 行为。

## 方案与实现判断

考虑过升级元数据 JSON、旁路归档清单和移动条目目录三种方案。采用 JSON `version: 2` 字段并保留严格 `version: 1` 读取兼容。旁路文件会令归档状态与标题/颜色分开提交，移动目录会破坏现有会话和懒加载路径；单文件元数据状态能继续复用 `QuickBoardMetadataStore` 的完整校验与 `QSaveFile` 原子提交。

归档入口放在活动自定义看板的右键菜单。归档清单从“新建看板”对话框进入，不更改现有加号的左键创建行为。归档列表提供名称、颜色与逐项恢复操作；恢复不自动切换当前板块。

## 接口与行为

- `QuickBoardMetadata` 增加 `bool archived = false`。
- `QuickBoardMetadataStore::load` 读取 v1/v2；v1 缺失归档值映射为 `false`，v2 必须含布尔 `archived`。`save` 写 v2。
- `QuickPanelHost::archivedBoards()` 返回仅含 `boardId/title/color` 的可恢复条目，并由现有 `navigationBoardsChanged` 通知刷新。
- `QuickPanelHost::archiveBoard(const QString &boardId)` 和 `restoreBoard(const QString &boardId)` 只接受规范 UUID 和当前相反状态的已登记自定义看板。
- QML 将上述宿主 API 接入活动看板右键菜单和独立归档列表对话框。任何持久化失败都保留可重试状态或给出宿主状态消息。
- QML 对象名固定为 `archiveBoardMenuItem`、`openArchivedBoardsButton`、`archivedBoardsDialog` 和 `restoreBoard:<boardId>`，供行为契约定位真实入口。

## 验收

- 读取 v1 JSON 后标题、颜色、UUID 与现有行为不变；下一次保存以 v2 序列化。
- 归档隐藏目标导航项但不删除会话，当前选中板块使用可用内建板块回退。
- 归档记录可在归档列表显示并恢复，恢复后原 UUID、会话对象、颜色和条目数据仍在。
- 不规范、未知、内建或状态方向错误的 ID 操作被拒绝。
- 原子写入失败保留旧文件字节、归档列表、普通导航和表单输入。
- 使用 Quick ON 构建、单条 offscreen 应用契约及 `git diff --check` 验收，不启动桌面窗口或系统剪贴板。
