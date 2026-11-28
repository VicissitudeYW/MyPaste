// input: Real panel, controller and a synthetic ClipboardItem in system-enabled fixture mode.
// output: Ten cross-process paste readbacks and controlled rejection evidence.
// pos: Optional Windows integration helper.
// update: Keep tests/windows/README.md and fixture wrapper in sync.
#ifndef MPASTE_PASTEFOCUSSMOKE_H
#define MPASTE_PASTEFOCUSSMOKE_H
class MPasteWidget;
class ClipboardPasteController;
class ClipboardItem;
class QJsonArray;
class QJsonObject;
bool runWindowsPasteSmoke(MPasteWidget &panel, ClipboardPasteController &paste, const ClipboardItem &item,
                          QJsonArray &checks, QJsonObject &system);
#endif
