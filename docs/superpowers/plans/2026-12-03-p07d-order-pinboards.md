# P07d Quick 自定义看板排序实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 支持从 Quick 自定义看板右键菜单持久化上移/下移顺序。

**Architecture:** `QuickPanelHost` 在活动自定义看板序列中定位相邻可见条目，交换候选元数据后原子保存；成功后通知普通导航和归档列表。Main.qml 提供边界禁用状态并调用宿主操作。

**Tech Stack:** C++17、Qt 6 Quick Controls、QML、Qt Test application contracts。

**Spec:** `docs/superpowers/specs/2026-12-03-p07d-order-pinboards-design.md`

## Global Constraints

- 只重排当前未归档的自定义看板；内建板块与其他未登记板块不变。
- 排序不改变选中板块、稳定 UUID、session 指针或条目内容/路径。
- 排序沿用元数据数组顺序，并经 `QuickBoardMetadataStore` 原子保存。
- 归档看板保持归档状态；活动看板越过其数组槽位时，归档板块在归档列表中的相对顺序不变。

## Review Focus

- 活动首项上移和末项下移必须被禁用，API 也拒绝越界方向。
- 归档项不参与相邻活动看板计算，其自身状态与归档列表相对顺序不变。
- 未知、内建、非规范 UUID 和无效方向不改变任何状态。
- 存储失败保留磁盘字节、导航顺序、选择和会话。
- 排序后导航次序与 JSON 数组次序一致，且会话和条目内容不变。

---

### Task 1: Add persisted active-board ordering operations

**Files:**
- Modify: `quick/QuickPanelHost.h`
- Modify: `quick/QuickPanelHost.cpp`

**Interfaces:**
- `Q_INVOKABLE bool canMoveBoard(const QString &boardId, int direction) const`
- `Q_INVOKABLE bool moveBoard(const QString &boardId, int direction)`
- Direction is exactly `-1` for up and `1` for down.

- [x] Compute active custom-board neighbors while skipping archived descriptors.
- [x] Persist a copied candidate list before replacing host metadata.
- [x] Reject invalid IDs/directions and boundaries without changing selection or sessions.

### Task 2: Add bounded move actions to the existing context menu

**Files:**
- Modify: `qml/Main.qml`

- [x] Add `moveBoardUpMenuItem` and `moveBoardDownMenuItem`.
- [x] Bind enabled state to `panel.canMoveBoard(boardContextMenu.boardId, direction)`.
- [x] Call `panel.moveBoard` and allow `navigationBoardsChanged` to refresh menu source data.

### Task 3: Verify and document the ordering slice

**Files:**
- Modify: `tests/quick/ApplicationContracts.cpp`
- Modify: `quick/README.md`
- Modify: `qml/README.md`
- Modify: `tests/quick/README.md`
- Modify: `translations/MPaste_zh_CN.ts`
- Modify: `.agent/MEMORY.md`
- Create: `docs/verification/p07d-order-pinboards.md`

- [x] Add one focused contract for QML movement, boundaries, persistence, selection/session stability and archive preservation.
- [x] Run Quick ON build, the contract in a fresh offscreen profile and `git diff --check`.
- [x] Review only P07d changes, document the desktop-test boundary and update memory. Commit only P07d files.
