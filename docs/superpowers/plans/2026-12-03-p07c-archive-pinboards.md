# P07c Quick 自定义看板归档实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 允许用户归档和恢复 Quick 自定义看板，同时保留稳定 ID、会话及条目文件。

**Architecture:** `QuickBoardMetadataStore` 读取现有 v1 并以 v2 写入归档布尔字段。`QuickPanelHost` 原子更新候选元数据，在活动导航和归档列表之间切换状态。QML 通过当前自定义看板右键菜单归档，并从创建对话框进入可恢复的归档列表。

**Tech Stack:** C++17、Qt 6 Widgets/Quick Controls、QML、Qt Test application contracts。

**Spec:** `docs/superpowers/specs/2026-12-03-p07c-archive-pinboards-design.md`

## Global Constraints

- 旧版 `version: 1` 自定义看板元数据继续读取，字段缺省表示未归档；新写入使用带 `archived` 布尔值的 `version: 2`。
- 不移动、重命名或重写 `.mpaste` 文件，不删除看板，不改变 Widgets 行为。
- 归档/恢复在元数据写入成功后才更新内存状态；失败不改变导航、选择和文件内容。
- 归档看板从普通导航隐藏，名称和颜色保留在归档列表中，可逐个恢复。
- 归档清单从“新建看板”对话框进入，不更改现有加号的左键创建行为。

## Review Focus

- v1 无 `archived` 字段仍应读取为活动看板，v2 必须拒绝非布尔值。
- 当前选中看板归档后应回退到可用内建板块，归档其他看板不得切换当前选择。
- 归档和恢复 API 应拒绝非规范/未知/内建 ID 以及重复的相同状态操作。
- 原子保存失败应保留旧元数据字节、普通导航、归档列表、选择和输入状态。
- 恢复后看板继续使用原 UUID 和会话对象，条目文件位置不得变化。

---

### Task 1: Persist archive metadata and expose host operations

**Files:**
- Modify: `quick/QuickBoardMetadataStore.h`
- Modify: `quick/QuickBoardMetadataStore.cpp`
- Modify: `quick/QuickPanelHost.h`
- Modify: `quick/QuickPanelHost.cpp`

**Interfaces:**
- `QuickBoardMetadata` carries `bool archived = false`.
- `QuickPanelHost` exposes `QVariantList archivedBoards() const`, `Q_INVOKABLE bool archiveBoard(const QString &boardId)`, and `Q_INVOKABLE bool restoreBoard(const QString &boardId)`.
- `archivedBoards` and `navigationBoards` refresh using the existing `navigationBoardsChanged` notification.

- [x] Read metadata v1/v2, map missing v1 archive state to false, and write validated v2.
- [x] Archive and restore only canonical UUIDs in the matching current state, saving the copied metadata list before publishing it.
- [x] Hide archived entries from ordinary navigation and return their title/color/UUID in `archivedBoards`.
- [x] If the selected board is archived, select Clipboard when present or the first base board.

### Task 2: Add archive and restore flows in Quick QML

**Files:**
- Modify: `qml/Main.qml`

**Interfaces:**
- Use `panel.archiveBoard(boardId)`, `panel.restoreBoard(boardId)`, and `panel.archivedBoards` from Task 1.
- Add an archive action to the existing custom-board context menu.
- Add a visible archive-list entry to the existing create-board dialog and a separate restore dialog.
- Use QML object names `archiveBoardMenuItem`, `openArchivedBoardsButton`, `archivedBoardsDialog`, and `restoreBoard:<boardId>` for the behavior contract.

- [x] Archive the selected custom board from its existing right-click menu.
- [x] Open the archived-board list from the create-board dialog without changing the plus button's current left-click behavior.
- [x] Show archived title/color and a restore control; restore refreshes the list and retains selection semantics.
- [x] Keep Escape layered so it closes the archive dialog before hiding the panel.

### Task 3: Verify persistence, behavior, docs and commit

**Files:**
- Modify: `tests/quick/ApplicationContracts.cpp`
- Modify: `quick/README.md`
- Modify: `qml/README.md`
- Modify: `tests/quick/README.md`
- Modify: `translations/MPaste_zh_CN.ts`
- Modify: `.agent/MEMORY.md`
- Create: `docs/verification/p07c-archive-pinboards.md`

- [x] Add a single Quick application contract covering v1 migration, custom-only archive, fallback selection, reversible restore, session/UUID retention and atomic-write failure recovery.
- [x] Run the Quick ON build, the named contract in a fresh offscreen profile, and `git diff --check`.
- [x] Review only P07c changes, document verification limits, update memory and commit only P07c files.
