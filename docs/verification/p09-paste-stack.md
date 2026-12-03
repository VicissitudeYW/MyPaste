# P09a Paste Stack

Paste Stack now uses an application-owned, runtime-only queue shared by Widgets and Quick. Each entry has a distinct ID, retains its source board/item IDs, and owns a materialized MIME snapshot so later source deletion does not invalidate the queued item. Queue reorder, consumption, and undo do not update history or Pinboard state.

Both hosts can collect one or multiple selected entries, reorder the stack, reverse it, undo consumption, paste the next item, and start a batch. They share one operation in `ClipboardApplication`. The Windows batch pins the target HWND, PID and thread ID. After the first item, each send requires that target to remain in the foreground. The native session also checks clipboard ownership and sequence immediately before sending. Publication or dispatch failure stops the batch and preserves unprocessed entries. Explicit clear or close cancels pending work and empties the stack.

The queue waits 150 ms between sends to give the receiver time to read the clipboard. Windows reports whether the key sequence entered the input queue. Recipients process it asynchronously and can take longer than this interval.

## Verification

- Windows Widgets configuration built with `tools/windows/build.ps1 -BuildDirectory build/p02-widgets-build -WithTests -Parallel 4`.
- Windows Quick configuration built with `tools/windows/build.ps1 -BuildDirectory build/p02-qml-build -WithTests -WithQuick -Parallel 4`.
- The focused offscreen run passed the queue-state contract, the hex color contract and Quick host initialization. The queue-state contract covers entry identity, reordering, undo position and MIME snapshot survival after source removal.
- `git diff --check` passed.

The run used an isolated profile and the Qt offscreen platform. P09 still tracks live-copy collection, drag-out consumption and native readback of two or more ordered entries.
