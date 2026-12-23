# Code Review Guidelines

> 审查门禁的撤销成本三档（Price of Undo）以 `code-review-loop` SOP 为唯一权威；本文件只列 MyPaste 特有的故障定义、关注点、高危路径与输出要求，不复制分档表。

## Failure Definition
- Failure in this repo means: **静默丢失或损坏用户剪贴板历史/原始 MIME（破坏 `.mpaste` v4–v7 兼容）、泄露敏感剪贴板内容、未经隔离或审批触碰真实用户历史/配置/日常运行实例，或通过删弱测试/把离屏证据冒充真实桌面验收换绿。** Any finding in this category is always a Blocker.

## Focus Areas
- Verify functional correctness against the stated slice or PR intent and existing codebase conventions (UI on main thread, disk I/O via service layer, `QuickPanelHost` tray/menu ownership).
- Flag regressions, broken contracts, missing error/edge-case handling (DPI/work-area scaling, Qt Quick `Keys` `event.accepted`, Win32 foreground activation, layout cache invalidation), and security or data-loss risks.
- Check that documentation (`*/README.md`, `.agent/MEMORY.md`) and configuration stay consistent with behavior changes.

## High-Risk Paths (Require Human Approval)
- Data format & destructive storage: `data/LocalSaver.*` (`.mpaste` format/raw MIME migration), `utils/ClipboardBoardService*` (destructive history operations), `utils/MPasteSettings.*` (key/semantic migration)
- System/isolation boundaries & external side effects: `utils/RuntimeProfile.*`, `MPaste.cpp`, `utils/ClipboardExportService.*`, `quick/QuickNativeDrag.*`
- Packaging, installers, release & CI: `tools/windows/{install,package,verify-install,source-snapshot,collect-licenses}.ps1/cmake`, `CMakeLists.txt` deploy section, `.github/workflows/release.yml`
- Note: this repo has no auth/billing service; do not fabricate auth paths.

## Gate Note
- Shared/core UI & host paths (`qml/Main.qml`, `qml/ClipboardCard.qml`, `quick/QuickPanelHost.*`, `widget/MPasteWidget.*`, `widget/MPasteSettingsWidget.*`, `app/ClipboardApplication.*`, `app/ClipboardBoardSession.*`, `utils/HotKeyManager.*`, `utils/PlatformRelated.*`) require Tier B independent-context review; any change touching the High-Risk Paths above stays in the human-approval list regardless of diff size.

## Noise & Loop Controls
- Skip lockfiles, generated code, and formatting/style checks already enforced by linters or CI.
- Treat style and naming suggestions as `Nit`: report at most 5 Nits per review, and never trigger an automated fix-and-recheck loop for Nits alone.
- Distinguish issues introduced by the current diff from pre-existing issues.
- Stall exit: if two consecutive verification rounds show the same core `EXPECTED vs SAW` failure (ignoring timestamps, line offsets, random IDs), stop immediately and escalate; otherwise cap automated fix-and-recheck cycles at 3 rounds.
- Reward hacking is a blocker: do not delete or weaken existing tests/assertions to obtain green; any adjustment to an old test must be explicitly listed in the handoff with rationale, and reviewers must inspect the test-file diff.
- When two or more hard rules apply, the diff exceeds 3 files or 150 lines, **and** it contains semantic, state, or interface changes, verify each rule group with its own verifier and de-duplicate false positives with a skeptic pass; purely mechanical equivalent edits are exempt, and high-risk paths still follow the human-approval list above.
- Record one line of rationale for every refuted hit, so the next rule-evolution pass can remove recurring noise.

## Output Requirements
- Cite exact file paths and line numbers for every finding; do not guess filenames.
- State severity clearly and explain why the issue matters.
- Include a concise top-level summary with issue count, or explicitly state "No issues found." when clean.
- Handoffs use the four `PROTOCOL §4.1` fields (`Goal & done_when`, `Verification Evidence`, `Touched Files & Undo Tier`, `Dead Ends`); unrun checks must be explicitly marked `not run`.
