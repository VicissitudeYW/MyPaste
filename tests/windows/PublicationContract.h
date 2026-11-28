// input: Real controller with an in-memory publication boundary and monitor double.
// output: Deterministic publication/refusal/MIME/lifecycle regressions; no OS clipboard.
// pos: Runs inside the default fixture using only synthetic data.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_PUBLICATION_CONTRACT_H
#define MPASTE_PUBLICATION_CONTRACT_H
#include <QSignalSpy>
#include <QtTest/QTest>
#include "utils/ClipboardMonitor.h"
#include "widget/ClipboardPasteController.h"

inline bool runPublicationContract(QJsonArray &checks) {
    class Monitor : public ClipboardMonitor {
    public:
        bool connected=true;
        int reconnects=0;
        QByteArray guard;
        void disconnectMonitor() override { connected=false; }
        void connectMonitor() override { connected=true; ++reconnects; }
        void setSelfPasteGuardFromMimeData(const QMimeData *data) override { guard=computeEchoSignature(data); }
    } monitor;
    class Publisher : public ClipboardPasteController::PublicationBackend {
    public:
        bool allowed=true, succeeds=true;
        int calls=0;
        std::unique_ptr<QMimeData> payload;
        bool enabled() const override { return allowed; }
        bool publish(QMimeData *data) override {
            ++calls;
            payload.reset(data);
            if (!succeeds) payload.reset(); // Qt may delete MIME on failed publication.
            return succeeds;
        }
    };
    auto backend=std::make_unique<Publisher>(); auto *publisher=backend.get();
    ClipboardPasteController controller(&monitor,std::move(backend));
    QSignalSpy started(&controller,&ClipboardPasteController::pastingStarted);
    bool passed=true;
    const auto check=[&](const QString &name,bool ok) {
        checks.append(QJsonObject{{"name","p01d-"+name},{"passed",ok}});
        qInfo()<<"[publication-contract]"<<name<<(ok ? "PASS" : "FAIL");
        passed=passed && ok;
    };
    QMimeData first; first.setText("P01d first success");
    first.setHtml("<b>P01d first success</b>"); first.setData("application/x-mypaste-p01d","raw-payload");
    const ClipboardItem firstItem(QPixmap(),&first);
    check("success-returned",controller.setClipboard(firstItem));
    check("original-mime-preserved",publisher->payload && publisher->payload->html()==first.html()
        && publisher->payload->data("application/x-mypaste-p01d")==QByteArray("raw-payload"));
    check("success-state",controller.lastPastedFingerprint()==firstItem.fingerprint()
        && monitor.guard==ClipboardMonitor::computeEchoSignature(publisher->payload.get()));
    QMimeData second; second.setText("P01d refused second");
    const ClipboardItem secondItem(QPixmap(),&second);
    publisher->succeeds=false;
    const bool accepted=controller.setClipboard(secondItem);
    check("refused-returned-false",!accepted);
    check("refused-state-cleared",controller.lastPastedFingerprint().isEmpty() && monitor.guard.isEmpty());
    check("refused-monitor-restored",monitor.connected);
    check("refused-no-session",!controller.isPasting() && started.isEmpty());
    publisher->succeeds=true;
    check("success-after-refusal",controller.setClipboard(firstItem,true));
    check("plain-text-preserved",publisher->payload && publisher->payload->text()==firstItem.getNormalizedText()
        && !publisher->payload->hasHtml() && !publisher->payload->hasFormat("application/x-mypaste-p01d"));
    check("success-monitor-reconnected",QTest::qWaitFor([&](){return monitor.connected;},1000));
    publisher->allowed=false; const int before=publisher->calls;
    check("disabled-no-publish",!controller.setClipboard(secondItem) && publisher->calls==before);
    return passed;
}
#endif
