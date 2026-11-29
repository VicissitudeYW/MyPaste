// input: Validated receiver PID and test-only native grant/reset/foreground boundaries.
// output: Scoped foreground handoff and same-round reset, or the first failed stage.
// pos: Shared by opt-in desktop smoke and offscreen orchestration regression.
// update: Keep tests/windows/README.md and PasteFocusSmoke.cpp in sync.
#ifndef MPASTE_RECEIVER_FOREGROUND_RESTORE_H
#define MPASTE_RECEIVER_FOREGROUND_RESTORE_H
#include <QString>
#include <QtGlobal>
#include "PasteReadbackProtocol.h"
namespace ReceiverForegroundRestore {
inline bool resetVerified(const QJsonObject &request,const QJsonObject &response,bool connected) {
    const auto active=response.value("activeRound").toObject();
    return connected && request.value("action")==QJsonValue("reset-round")
        && request.value("round").toInt()>0 && PasteReadbackProtocol::matches(request,response)
        && response.value("commandAccepted")==QJsonValue(true)
        && response.value("handshakeComplete")==QJsonValue(true)
        && response.value("clipboardLockHeld")==QJsonValue(false)
        && active.value("runId")==request.value("runId") && active.value("round")==request.value("round")
        && active.value("pasteRequestId")==request.value("pasteRequestId")
        && response.value("targetText").isString() && response.value("targetText").toString().isEmpty()
        && PasteReadbackProtocol::decoyEmptyObserved(response);
}
enum class Source { Panel, Receiver, Other };
template<class Grant, class Command, class WaitReceiver, class ActivatePanel, class WaitPanel>
QString restorePanel(quint32 receiverProcess, Source source, Grant grant, Command command,
                     WaitReceiver waitReceiver, ActivatePanel activatePanel, WaitPanel waitPanel) {
    if (!receiverProcess || receiverProcess==0xffffffffu) return QStringLiteral("receiver-process");
    if (source==Source::Other) return QStringLiteral("unexpected-foreground");
    // The receiver already owns foreground after short recovery or decoy
    // cancellation; only the foreground parent needs to grant it permission.
    if (source==Source::Panel && !grant(receiverProcess)) return QStringLiteral("grant-receiver");
    if (!command(QStringLiteral("reset-round"))) return QStringLiteral("reset-round");
    if (!waitReceiver()) return QStringLiteral("receiver-foreground");
    if (!command(QStringLiteral("grant"))) return QStringLiteral("grant-parent");
    activatePanel();
    if (!waitPanel()) return QStringLiteral("panel-foreground");
    return {};
}
}
#endif
