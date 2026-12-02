# P07g Quick 看板条目拖排实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development. Steps use checkbox syntax and are tracked in `P07g 看板条目拖排 TO DO list.csv`.

**Goal:** 在 Quick 活动自定义看板内拖动卡片并持久化其条目顺序。

**Architecture:** 通过 Quick 看板元数据 v3 保存稳定条目 ID 列表。宿主先原子提交候选顺序，再更新 `ClipboardBoardSession`；QML 将同板拖放转成宿主命令，工具栏跨板投放继续复用复制命令。

**Tech Stack:** C++17、Qt 6 Widgets/Quick、QML、Qt Test application contracts。

**Spec:** `docs/superpowers/specs/2026-12-03-p07g-reorder-pinboard-items-design.md`

## Global Constraints

- `.mpaste` 内容、时间戳和原始 MIME 不变。
- 读取 Quick 看板元数据 v1/v2/v3；v1/v2 缺少条目顺序时沿用默认会话顺序。
- 仅活动自定义看板接受同板卡片拖排，跨板投放保留 P07f 复制语义。
- 保存失败时不改变当前条目顺序。
- 验证限 Quick ON Windows 构建、单项离屏 application contract 与 `git diff --check`。

## Review Focus

- 顺序列表含失效条目 ID 时忽略该 ID，并保留当前会话中的新增条目。
- 过滤结果只展示部分卡片时，仍以稳定 ID 对完整看板顺序定位拖放目标。
- 元数据提交失败或目标条目无效时，内存顺序和文件时间戳不变。
- 重载后 QML 卡片顺序与持久化顺序一致，跨板复制行为不回归。

---

### Task 1: Persist ordered item IDs in Quick board metadata

**Files:**
- Modify: `quick/QuickBoardMetadataStore.h`
- Modify: `quick/QuickBoardMetadataStore.cpp`
- Modify: `app/ClipboardBoardSession.h`
- Modify: `app/ClipboardBoardSession.cpp`
- Modify: `quick/QuickPanelHost.h`
- Modify: `quick/QuickPanelHost.cpp`

**Interface:** `bool QuickPanelHost::moveItemWithinBoard(const QString &boardId, const QString &itemId, const QString &targetItemId, bool before)` reorders two existing, distinct item IDs in an active custom board.

- [x] Add version-3 `itemOrder` metadata while accepting v1/v2 documents.
- [x] Validate board and item IDs, build a full candidate order, atomically save before mutating the session model.
- [x] Apply stored order after deferred loads, skipping missing IDs and appending unlisted session rows.

### Task 2: Add same-board card drop targets

**Files:**
- Modify: `qml/ClipboardCard.qml`
- Modify: `qml/Main.qml`
- Modify: `qml/README.md`
- Modify: `quick/README.md`
- Modify: `tests/quick/README.md`

**Consumes:** The `moveItemWithinBoard(boardId,itemId,targetItemId,before)` Quick host API.

- [x] Emit a reorder intent when a card is dropped on another card in the same active custom board.
- [x] Use the target card midpoint to choose insertion before or after, and preserve toolbar cross-board copy behavior.
- [x] Document the new behavior and its verification boundary.

### Task 3: Verify reorder, persistence, and failure behavior

**Files:**
- Modify: `tests/quick/ApplicationContracts.cpp`
- Create: `docs/verification/p07g-reorder-pinboard-items.md`
- Modify: `.agent/MEMORY.md`

- [x] Add one focused contract covering reorder, metadata reload, stale IDs, invalid targets, and atomic-save failure.
- [x] Run the Quick ON build, the focused offscreen contract, and `git diff --check`.
- [x] Record verification limits, update the slice memory, review and commit only P07g changes.
