// input: Controlled request's completion context, observed attempts and completion flag.
// output: Pending-after-refusal evidence after delivering already-queued completion notifications.
// pos: Test-only evidence gate shared by system smoke and real-controller default regression.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_PUBLICATION_RECOVERY_EVIDENCE_H
#define MPASTE_PUBLICATION_RECOVERY_EVIDENCE_H
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QCoreApplication>
#include <QEvent>
namespace PublicationRecoveryEvidence {
inline bool waitingAfterRefusal(QObject *context, const QJsonArray &attempts,
                                const bool &completed, quint64 requestId) {
    if (!context) return false;
    // Cancelled is terminal before its zero-delay callback. Deliver only queued
    // calls for this completion context; do not pump native window/input events.
    QCoreApplication::sendPostedEvents(context,QEvent::MetaCall);
    const auto first=attempts.isEmpty() ? QJsonObject{} : attempts.first().toObject();
    return !completed && first.value("requestId")==QJsonValue(QString::number(requestId))
        && first.value("confirmed").isBool() && !first.value("confirmed").toBool();
}
}
#endif
