// input: Validated parent/run authorization, click-handshake state and controlled editors.
// output: Strict next-round preparation and authorized same-round editor reset without advancing identity.
// pos: Test-only editor/round lifecycle; grants no native foreground or clipboard permission.
// update: Keep tests/windows/README.md and paste_receiver.cpp in sync.
#ifndef MPASTE_RECEIVER_ROUND_CONTROL_H
#define MPASTE_RECEIVER_ROUND_CONTROL_H
#include "ControlledPasteEditor.h"
#include "PasteReadbackProtocol.h"
namespace ReceiverRoundControl {
inline bool prepareEditors(const QJsonObject &command, bool authorized, bool handshakeComplete,
                           bool clipboardLockHeld, QJsonObject &activeRound,
                           ControlledPasteEditor &editor, QTextEdit &decoy) {
    if (!authorized || !handshakeComplete || !PasteReadbackProtocol::valid(command)) return false;
    const bool nextRound=command.value("action")==QJsonValue("prepare")
        && command.value("round").toInt()==activeRound.value("round").toInt()+1;
    const bool resetCurrent=command.value("action")==QJsonValue("reset-round") && !clipboardLockHeld
        && activeRound.value("round").toInt()>0
        && command.value("runId")==activeRound.value("runId")
        && command.value("round")==activeRound.value("round")
        && command.value("pasteRequestId")==activeRound.value("pasteRequestId");
    if (!nextRound && !resetCurrent) return false;
    if (nextRound) activeRound=PasteReadbackProtocol::identity(command);
    editor.prepare(activeRound);
    decoy.clear();
    return true;
}
}
#endif
