// input: Per-run synthetic requests and receiver replies.
// output: Strict correlation and exact readback verdicts shared by smoke/tests.
// pos: Test-only protocol; controller enqueue results never imply consumption.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_PASTE_READBACK_PROTOCOL_H
#define MPASTE_PASTE_READBACK_PROTOCOL_H
#include <QJsonObject>
namespace PasteReadbackProtocol {
inline QJsonObject request(const QString &run, int round, int id, const QString &action) {
    return {{"runId",run},{"round",round},{"id",id},{"requestId",id},{"action",action},
            {"pasteRequestId",run+":"+QString::number(round)}};
}
inline QJsonObject identity(const QJsonObject &value) {
    QJsonObject result;
    for(const auto key : {"runId","round","id","requestId","action","pasteRequestId"})
        result.insert(key,value.value(key));
    return result;
}
inline bool valid(const QJsonObject &value) {
    return value.value("runId").isString() && !value.value("runId").toString().isEmpty()
        && value.value("round").isDouble() && value.value("round").toInt(-1)>=0
        && value.value("requestId").isDouble() && value.value("requestId").toInt()>0
        && value.value("id")==value.value("requestId")
        && value.value("action").isString() && !value.value("action").toString().isEmpty()
        && value.value("pasteRequestId").toString()==value.value("runId").toString()+":"+QString::number(value.value("round").toInt());
}
inline bool matches(const QJsonObject &request, const QJsonObject &response) {
    return valid(request) && valid(response) && identity(request)==identity(response);
}
inline bool decoyEmptyObserved(const QJsonObject &response) {
    return response.value("decoyText").isString() && response.value("decoyText").toString().isEmpty();
}
inline bool readbackVerified(const QJsonObject &request, const QJsonObject &response,
                             const QString &expected, bool connected) {
    const auto active=response.value("activeRound").toObject();
    return connected && request.value("action")==QJsonValue("read") && matches(request,response)
        && response.value("commandAccepted").toBool()
        && active.value("runId")==request.value("runId") && active.value("round")==request.value("round")
        && active.value("pasteRequestId")==request.value("pasteRequestId")
        && response.value("targetText").isString() && response.value("targetText").toString()==expected
        && response.value("decoyText").isString() && response.value("decoyText").toString().isEmpty();
}
}
#endif
