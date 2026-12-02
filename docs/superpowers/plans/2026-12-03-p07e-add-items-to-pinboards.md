# P07e Quick 卡片加入自定义看板实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 通过 Quick 卡片右键菜单把条目复制到活动自定义看板并持久化。

**Architecture:** QuickPanelHost 以稳定来源板块 ID 和条目 ID 解析条目，并将恢复后的载荷交给目标 `ClipboardBoardSession::addAndSaveItem`。Quick 自定义会话跳过 Clipboard 历史过期清理，Main.qml 仅从活动自定义导航项构造目标菜单。

**Tech Stack:** C++17、Qt 6 Quick Controls、QML、Qt Test application contracts。

**Spec:** `docs/superpowers/specs/2026-12-03-p07e-add-items-to-pinboards-design.md`

## Global Constraints

- “目标看板的条目不参与 Clipboard 历史的过期清理，避免历史保留策略删除已归类内容。”
- “不改变 `.mpaste` 格式，不实现从来源删除、看板移除、拖放、多选归类、Widgets 入口或同步外部文件变更。”
- “一个聚焦离屏契约覆盖真实 QML 菜单、目标会话内容与文件、重复归类、来源条目稳定及过期项保留；只运行 Quick ON 构建、该契约和差异检查。”

## Review Focus

- 来源 ID、条目 ID 无效或条目不在来源会话中时，宿主拒绝且不创建目标文件。
- 内建、未知、归档及来源自身作为目标时，宿主拒绝归类。
- 目标已有相同指纹时不产生重复文件或第二条目。
- 当前 MIME 尚未物化时，复制保持原始 MIME 以及既有别名/置顶元数据。
- 历史时间过期的归类内容不会因新增另一条目而被清除。

---

### Task 1: Write the focused Quick assignment contract

**Files:**
- Modify: `tests/quick/ApplicationContracts.cpp`

**Interface:**
- Expected host command: `Q_INVOKABLE bool addItemToBoard(const QString &sourceBoardId, const QString &itemId, const QString &targetBoardId)`.
- Expected card target menu object name: `addItemToBoardMenuItem:<boardId>`.

- [x] Add `quickPanelAddsCardToActiveCustomBoard` using a temporary metadata file and synthetic sessions.
- [x] Assert one visible menu action copies an item into a valid target, persists the `.mpaste` file, preserves source row and MIME, and does not expire old Pinboard content.
- [x] Assert same-target content is de-duplicated and invalid/inactive targets are rejected.
- [x] Run only the focused contract and confirm its initial missing-context-menu failure.

### Task 2: Implement validated host assignment and custom retention

**Status: COMPLETE**

**Files:**
- Modify: `app/ClipboardBoardSession.h`
- Modify: `app/ClipboardBoardSession.cpp`
- Modify: `quick/QuickPanelHost.h`
- Modify: `quick/QuickPanelHost.cpp`

- [x] Add an opt-in session policy that skips history expiry for Quick custom boards while preserving the existing default.
- [x] Add `addItemToBoard` with source/target validation, payload rehydration, fingerprint de-duplication and existing asynchronous target persistence.
- [x] Apply the opt-in retention policy to custom sessions restored and created by QuickPanelHost.

### Task 3: Add card context actions

**Files:**
- Modify: `qml/ClipboardCard.qml`
- Modify: `qml/Main.qml`
- Modify: `translations/MPaste_zh_CN.ts`

- [x] Emit a right-click item intent with stable item ID and pointer position.
- [x] Add an item context menu whose `addItemToBoardMenuItem:<boardId>` actions target active custom boards other than the source.
- [x] Show host status for added and already-present entries.

### Task 4: Document and close the slice

**Status: COMPLETE**

**Files:**
- Modify: `quick/README.md`
- Modify: `qml/README.md`
- Modify: `tests/quick/README.md`
- Modify: `.agent/MEMORY.md`
- Create: `docs/verification/p07e-add-items-to-pinboards.md`

- [x] Record the copy semantics, expiration boundary, Quick-only validation and desktop-test boundary.
- [x] Run Quick ON build, the focused offscreen contract and `git diff --check`.
- [x] Review P07e-only changes and commit only P07e files.
