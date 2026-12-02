# P07f Quick 卡片拖放到自定义看板实现计划

> **For agentic workers:** Steps use checkbox syntax and are tracked in `P07f 卡片拖放 TO DO list.csv`.

**Goal:** 允许把 Quick 卡片拖放到活动自定义看板，并沿用 P07e 复制归类行为。

**Architecture:** `ClipboardCard` 用 Qt Quick `DragHandler` 暴露稳定来源 ID。`PanelToolbar` 仅在活动自定义看板按钮上建立同窗口 `DropArea`，`Main.qml` 将投放意图交给现有 `QuickPanelHost::addItemToBoard`。

**Tech Stack:** C++17、Qt 6 Quick Controls、QML、Qt Test application contracts。

**Spec:** `.agent/MEMORY.md` 中 P07 的拖放目标与 P07e 的复制归类接口。

## Global Constraints

- 投放执行复制归类，来源看板和来源条目保持不变。
- 仅活动自定义看板接受卡片拖放，内建、归档和来源自身均不可作为目标。
- 复用 `QuickPanelHost::addItemToBoard`，不修改 `.mpaste` 格式和存储路径。
- 验证限 Quick ON 构建、单项 offscreen application contract 与 `git diff --check`。

---

### Task 1: Add the focused drag-and-drop contract

**Files:**
- Modify: `tests/quick/ApplicationContracts.cpp`

**Interfaces:**
- Drag key: `mpaste-card`.
- Drop area object name: `boardDropArea:<boardId>`.
- Drop source: `Drag.source` exposing `sourceBoardId` and `stableId`.

- [x] Add a contract that drags a source card to an active custom board and verifies the target copy is persisted while the source row remains.
- [x] Run the single contract offscreen and record the expected failure before QML implementation.

### Task 2: Implement the card source and target drop areas

**Files:**
- Modify: `qml/ClipboardCard.qml`
- Modify: `qml/Main.qml`
- Modify: `qml/PanelToolbar.qml`

- [x] Add a left-button `DragHandler` with the `mpaste-card` key and stable source identifiers.
- [x] Keep the source card stationary and preserve click, double-click, and right-click behavior during dragging.
- [x] Add a target area only to active custom board buttons and reject source-board self-drops.
- [x] Show temporary target feedback and call the existing `addItemToBoard` host command on drop.

### Task 3: Update project documentation and verify

**Files:**
- Modify: `.agent/MEMORY.md`
- Modify: `qml/README.md`
- Modify: `quick/README.md`
- Modify: `tests/quick/README.md`
- Create: `docs/verification/p07f-drag-cards-to-pinboards.md`

- [x] Document drag-copy behavior and its verification boundary.
- [x] Run the Quick ON build, one focused offscreen contract, and `git diff --check`.

**Diagnosis:** The first contract cached the target coordinates before the navigation list finished repositioning. Later runs showed that the target receives the drag, but the attached `Drag.active` binding cancels on release without sending a drop event. The test now reads the current target coordinates after drag activation, while the handler explicitly calls `Drag.start()` and `Drag.drop()`. No new UI strings were introduced.

### Task 4: Review and close the slice

- [x] Review only P07f changes, commit only P07f files, mark the slice complete, and remove the completed CSV.
