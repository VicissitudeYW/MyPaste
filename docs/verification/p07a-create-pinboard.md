# P07a custom Pinboard creation verification

**Date:** 2026-12-01
**Scope:** Quick toolbar creation form, versioned custom-board metadata, dynamic board sessions and empty state. This slice does not add item assignment, rename/delete/reorder controls or Widgets UI.

## Focus regression and fix

The intermittent narrow-toolbar failure was a real ListView virtualization gap. The captured failure occurred while moving from `Stared` to the long-title custom board: only the first two delegates existed, the custom delegate was absent, and one Tab moved focus to `createBoardButton`. The test had previously reported only the failing assertion, so this run added a failure snapshot with the active focus item, delegate instances, viewport width, measured/content width and scroll offset.

`PanelToolbar.qml` now sizes `cacheBuffer` from the last deferred content measurement. That keeps clipped board delegates in the Tab focus chain while avoiding a synchronous `contentWidth` feedback loop. The regression contract now asserts that search really has focus after its click and that one Tab immediately focuses the expected board; it then separately waits for the focused button to scroll fully into view and verifies selection did not change.

The first experiment bound `cacheBuffer` directly to `contentWidth`. Qt reported both a negative cache buffer and a binding loop, so that variant was discarded. The deferred measured-width form produces no such warning.

## Verification

| Check | Result |
|---|---|
| Quick Debug build (`WithQuick`, `WithTests`) | Passed |
| Focused creation/navigation sequence after the fix | 20/20 runs; each run 9 passed, 0 failed, 0 skipped (including init/cleanup) |
| Quick CTest | 4/4 passed; `application_contracts` includes 62 passed, 0 failed |
| Widgets Debug build (`WithTests`, Quick disabled) | Passed |
| Widgets CTest | 4/4 passed |
| Quick `verify.ps1` | Passed; `systemClipboardRequested=false`, 20 original runtime files unchanged |
| Widgets `verify.ps1` | Passed; `systemClipboardRequested=false`, 20 original runtime files unchanged |
| `git diff --check` | Passed |

The Widgets verification initially exposed that three Quick-only host metadata contracts lacked an `MPASTE_ENABLE_QUICK_UI` guard. The tests are now compiled only in Quick builds; no product behavior changed for Widgets.

## Limits and retained evidence

Both Windows verification reports have `manualDesktopAcceptance=not_run`; they do not establish native IME composition, physical DPI, desktop focus, Alt+V, or screenshot-level fidelity. No real system clipboard was requested, no daily application was started, and no production history or settings were read or changed.

The 20 focused run profiles, diagnostic snapshots, the rejected cache experiment log, build/CTest/verify logs, and earlier RED/GREEN artifacts remain under `build/p07a-task4/` and the two build directories for the user's later unified cleanup. The successful isolated verify reports are `build/p02-qml-build/p01-verification/p01-run-b13201759a864f5f865ec2dc2d329381/summary.json` and `build/p02-widgets-build/p01-verification/p01-run-253385141c094d91bdcbd2ea9c6ce9c3/summary.json`.
