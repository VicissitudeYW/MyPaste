# P07b Edit Custom Pinboards Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let users rename and recolor an existing Quick custom Pinboard from its navigation button.

**Architecture:** `QuickPanelHost` validates a stable custom-board UUID and atomically saves a candidate metadata list before publishing it. A right-click menu on custom toolbar buttons opens the existing create-board dialog in edit mode. The board session, UUID and item files remain associated with the same board.

**Tech Stack:** C++17, Qt 6 Quick Controls, QML, Qt Test application contracts.

**Spec:** `docs/superpowers/specs/2026-12-02-p07b-edit-pinboard-design.md`

## Global Constraints

- Preserve the `.mpaste` payload format and existing stable board IDs.
- Reuse `QuickBoardMetadataStore` validation and `QSaveFile` atomic persistence.
- Keep built-in Clipboard and Favorites boards non-editable.
- Use an isolated profile and offscreen renderer without requesting system clipboard access.

## Review Focus

- A duplicate title must leave on-disk metadata, navigation, selection and session identity unchanged.
- An unknown or built-in board ID must not alter any custom-board metadata.
- A QSaveFile failure must keep the edit dialog open with the entered title/color available for retry.
- Reopening the host from the saved metadata must preserve the UUID and edited fields.
- Right-click must not trigger the toolbar button's normal board-selection action.

---

### Task 1: Prove custom-board editing from the real QML toolbar

**Files:**
- Modify: `tests/quick/ApplicationContracts.cpp`
- Test: `quickPanelEditsCustomBoardTitleAndColorFromContextMenu`

- [x] Create a custom board using the existing host API and right-click its real navigation button.
- [x] Verify only the custom button exposes an edit menu and open the existing dialog in edit mode.
- [x] Save a new title/color and assert the UUID, session pointer and selected board stay stable.
- [x] Reload metadata through a second host and assert the new title/color persisted.
- [x] Run the named contract against the current implementation and observe the missing-menu failure.

### Task 2: Persist custom-board metadata updates

**Files:**
- Modify: `quick/QuickPanelHost.h`
- Modify: `quick/QuickPanelHost.cpp`

- [x] Add invokable `updateBoardMetadata(boardId, title, color)` that accepts only canonical custom IDs.
- [x] Save a copied metadata list through `QuickBoardMetadataStore::save` before replacing host state.
- [x] Reject built-in names, duplicates, invalid palette values, unreadable metadata and unknown IDs without state change.
- [x] Emit `navigationBoardsChanged` after a successful write while retaining session/selection identities.

### Task 3: Connect right-click menu and edit form

**Files:**
- Modify: `qml/PanelToolbar.qml`
- Modify: `qml/Main.qml`
- Modify: `translations/MPaste_zh_CN.ts`

- [x] Add a right-button `TapHandler` and edit menu only to custom board delegates.
- [x] Reuse the create-board dialog with edit ID, prefilled values, edit heading and save action.
- [x] Keep the dialog open with status and entered values on update failure.
- [x] Close on successful update and restore toolbar search focus through the existing close handler.

### Task 4: Document, verify and commit P07b

**Files:**
- Modify: `.agent/MEMORY.md`, `quick/README.md`, `qml/README.md`, `tests/quick/README.md`
- Create: `docs/verification/p07b-edit-pinboard.md`

- [x] Record the UI flow, atomic persistence boundary and verification scope.
- [x] Run the Quick ON build and the focused application contract using a fresh isolated profile.
- [x] Run `git diff --check` and review only P07b changes.
- [x] Commit P07b files and remove the temporary TODO CSV after every row is done.
