// input: Real controller with an in-memory publication boundary and monitor double.
// output: Publication/recovery/cancellation and deferred-terminal evidence regressions; no OS clipboard.
// pos: Runs inside the default fixture using only synthetic data.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_PUBLICATION_CONTRACT_H
#define MPASTE_PUBLICATION_CONTRACT_H
#include <QSignalSpy>
#include <QtTest/QTest>
#include "utils/ClipboardMonitor.h"
#include "widget/ClipboardPasteController.h"
#include "PublicationRecoveryEvidence.h"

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
        int calls=0, failuresRemaining=0;
        WId foregroundWindow=111;
        quint32 sequence=1, targetProcess=70;
        bool escape=false;
        std::function<void()> duringPublish;
        QList<QPointer<QMimeData>> consumed;
        std::unique_ptr<QMimeData> payload;
        bool enabled() const override { return allowed; }
        WindowsPasteSession::Target identify(WId window) const override {
            return {quintptr(window), window==222 ? targetProcess : 71U, 8};
        }
        WId foreground() const override { return foregroundWindow; }
        quint32 clipboardSequence() const override { return sequence; }
        bool escapePressed() const override { return escape; }
        bool publish(QMimeData *data) override {
            ++calls;
            consumed.append(data);
            payload.reset(data);
            const bool published=succeeds && failuresRemaining <= 0;
            if (failuresRemaining>0) --failuresRemaining;
            if (duringPublish) duringPublish();
            if (!published) payload.reset(); // Qt may delete MIME on failed publication.
            if (published) ++sequence;
            return published;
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
    // Omitting recovery after two refusals, or reusing Qt's deleted MIME, breaks this check.
    publisher->allowed=true;
    publisher->failuresRemaining=2;
    const int beforeRecovery=publisher->calls;
    using Result=ClipboardPasteController::PublicationResult;
    QList<Result> results;
    QList<quint64> ids;
    QObject context;
    const auto completed=[&](quint64 id,Result result) { ids.append(id); results.append(result); };
    bool responsive=false;
    QTimer::singleShot(25,&context,[&](){responsive=true;});
    const quint64 firstId=controller.requestClipboard(firstItem,false,222,&context,completed);
    check("request-not-published-when-queued",results.isEmpty() && publisher->calls==beforeRecovery);
    check("transient-publication-recovers",QTest::qWaitFor([&](){return !results.isEmpty();},800)
        && results==QList<Result>{Result::Published} && ids==QList<quint64>{firstId}
        && publisher->calls-beforeRecovery==3 && responsive);
    check("recovery-mime-preserved",publisher->payload && publisher->payload->html()==first.html()
        && publisher->payload->data("application/x-mypaste-p01d")==QByteArray("raw-payload")
        && publisher->consumed.at(publisher->consumed.size()-3).isNull()
        && publisher->consumed.at(publisher->consumed.size()-2).isNull());

    results.clear(); ids.clear(); publisher->succeeds=false;
    const int beforeExhaustion=publisher->calls;
    controller.requestClipboard(secondItem,false,222,&context,completed);
    check("persistent-refusal-bounded",QTest::qWaitFor([&](){return !results.isEmpty();},800)
        && results==QList<Result>{Result::Failed} && publisher->calls-beforeExhaustion==4
        && monitor.connected && monitor.guard.isEmpty() && controller.lastPastedFingerprint().isEmpty()
        && started.isEmpty());

    {
        QObject proofContext, probeContext;
        QJsonArray attempts;
        bool done=false, inspected=false, unnotified=false, completionDrained=false, waiting=true;
        Result terminal=Result::Failed;
        quint64 proofRequest=0;
        bool queueProbe=false;
        QObject::connect(&controller,&ClipboardPasteController::publicationAttemptFinished,&proofContext,
            [&](quint64 id,int attempt,bool confirmed,qint64) {
                attempts.append(QJsonObject{{"requestId",QString::number(id)},{"attempt",attempt},{"confirmed",confirmed}});
                if(queueProbe) QTimer::singleShot(0,&probeContext,[&]() {
                    // This probe was queued before finishPublication posted its Cancelled callback.
                    unnotified=!done;
                    waiting=PublicationRecoveryEvidence::waitingAfterRefusal(&proofContext,attempts,done,proofRequest);
                    completionDrained=done;
                    inspected=true;
                });
            });
        const auto proofCompleted=[&](quint64,Result result) {terminal=result;done=true;};
        proofRequest=controller.requestClipboard(firstItem,false,222,&proofContext,proofCompleted);
        check("recovery-evidence-keeps-real-wait",QTest::qWaitFor([&](){return !attempts.isEmpty();},200)
            && PublicationRecoveryEvidence::waitingAfterRefusal(&proofContext,attempts,done,proofRequest));
        check("recovery-evidence-rejects-missing-or-foreign-attempt",!
            PublicationRecoveryEvidence::waitingAfterRefusal(&proofContext,{},done,proofRequest)
            && !PublicationRecoveryEvidence::waitingAfterRefusal(&proofContext,attempts,done,proofRequest+1)
            && !PublicationRecoveryEvidence::waitingAfterRefusal(nullptr,attempts,done,proofRequest));
        controller.cancelPublication();
        const bool cancelled=QTest::qWaitFor([&](){return done;},200);
        check("recovery-evidence-cancel-cleanup",cancelled && terminal==Result::Cancelled);
        if(!cancelled) return false;

        attempts={}; done=false; queueProbe=true;
        publisher->duringPublish=[&](){publisher->foregroundWindow=333;};
        const int beforeTerminal=publisher->calls;
        proofRequest=controller.requestClipboard(firstItem,false,222,&proofContext,proofCompleted);
        check("recovery-evidence-rejects-already-terminal-cancel",QTest::qWaitFor([&](){return inspected;},300)
            && unnotified && !waiting && completionDrained && terminal==Result::Cancelled
            && publisher->calls==beforeTerminal+1 && started.isEmpty());
        publisher->duringPublish={}; publisher->foregroundWindow=111;
        QTest::qWaitFor([&](){return done;},200);
    }

    const auto cancelledScenario=[&](const QString &name, const std::function<void()> &change) {
        results.clear(); ids.clear();
        const int before=publisher->calls;
        controller.requestClipboard(firstItem,false,222,&context,completed);
        const bool attempted=QTest::qWaitFor([&](){return publisher->calls>before;},100);
        change();
        check(name,attempted && QTest::qWaitFor([&](){return !results.isEmpty();},200)
            && results==QList<Result>{Result::Cancelled} && publisher->calls==before+1
            && monitor.connected && monitor.guard.isEmpty() && started.isEmpty());
    };
    cancelledScenario("focus-change-cancels",[&](){publisher->foregroundWindow=333;});
    publisher->foregroundWindow=111;
    cancelledScenario("target-identity-change-cancels",[&](){++publisher->targetProcess;});
    cancelledScenario("new-copy-cancels-without-overwrite",[&](){++publisher->sequence;});
    cancelledScenario("escape-cancels",[&](){publisher->escape=true;});
    publisher->escape=false;
    cancelledScenario("explicit-cancel",[&](){controller.cancelPublication();});

    results.clear(); ids.clear();
    const quint64 replaced=controller.requestClipboard(firstItem,false,222,&context,completed);
    publisher->succeeds=true;
    const quint64 replacement=controller.requestClipboard(secondItem,true,0,&context,completed);
    check("replacement-completes-once",QTest::qWaitFor([&](){return results.size()==2;},300)
        && ids.contains(replaced) && results.at(ids.indexOf(replaced))==Result::Cancelled
        && ids.contains(replacement) && results.at(ids.indexOf(replacement))==Result::Published
        && publisher->payload && publisher->payload->text()=="P01d refused second"
        && !publisher->payload->hasHtml() && started.isEmpty());

    results.clear(); ids.clear();
    auto *doomedContext=new QObject;
    publisher->succeeds=false;
    const int beforeDestroy=publisher->calls;
    controller.requestClipboard(firstItem,false,222,doomedContext,completed);
    delete doomedContext;
    QTest::qWait(80);
    check("destroyed-context-no-work",results.isEmpty() && publisher->calls==beforeDestroy && monitor.connected);

    // An older successful attempt's 200ms reconnect must not shorten the newer one.
    publisher->succeeds=true;
    controller.setClipboard(firstItem);
    QTest::qWait(120);
    controller.setClipboard(secondItem);
    QTest::qWait(110);
    check("old-success-timer-does-not-reconnect",!monitor.connected);
    check("latest-success-reconnects",QTest::qWaitFor([&](){return monitor.connected;},300));

    results.clear(); ids.clear(); publisher->succeeds=false;
    const int beforeBudget=publisher->calls;
    publisher->duringPublish=[](){ QTest::qSleep(620); };
    controller.requestClipboard(firstItem,false,222,&context,completed);
    check("native-call-budget-overrun-no-retry",QTest::qWaitFor([&](){return !results.isEmpty();},1000)
        && results==QList<Result>{Result::Failed} && publisher->calls==beforeBudget+1 && started.isEmpty());
    publisher->duringPublish={};

    results.clear(); ids.clear(); publisher->succeeds=true;
    publisher->duringPublish=[&](){controller.cancelPublication();};
    controller.requestClipboard(firstItem,false,222,&context,completed);
    check("cancel-during-native-call-clears-success",QTest::qWaitFor([&](){return !results.isEmpty();},300)
        && results==QList<Result>{Result::Cancelled} && monitor.connected && monitor.guard.isEmpty()
        && controller.lastPastedFingerprint().isEmpty());
    publisher->duringPublish={};

    results.clear(); ids.clear();
    publisher->duringPublish=[](){QTest::qSleep(620);};
    controller.requestClipboard(firstItem,false,222,&context,completed);
    check("late-native-success-is-not-send-permission",QTest::qWaitFor([&](){return !results.isEmpty();},1000)
        && results==QList<Result>{Result::Failed} && monitor.connected && monitor.guard.isEmpty()
        && controller.lastPastedFingerprint().isEmpty());
    publisher->duringPublish={};

    results.clear(); ids.clear();
    const int beforeEmpty=publisher->calls;
    controller.requestClipboard(ClipboardItem(),false,222,&context,completed);
    check("empty-payload-not-retried",QTest::qWaitFor([&](){return !results.isEmpty();},200)
        && results==QList<Result>{Result::Failed} && publisher->calls==beforeEmpty);

    results.clear(); ids.clear(); publisher->allowed=false;
    controller.requestClipboard(firstItem,false,222,&context,completed);
    check("disabled-request-not-retried",QTest::qWaitFor([&](){return !results.isEmpty();},200)
        && results==QList<Result>{Result::Failed} && publisher->calls==beforeEmpty);
    publisher->allowed=true;

    results.clear(); ids.clear(); publisher->succeeds=false;
    QWidget source;
    source.show();
    const int beforeHide=publisher->calls;
    controller.requestClipboard(firstItem,false,222,&source,completed);
    check("source-first-attempt",QTest::qWaitFor([&](){return publisher->calls>beforeHide;},100));
    source.hide();
    check("source-hide-cancels",QTest::qWaitFor([&](){return !results.isEmpty();},200)
        && results==QList<Result>{Result::Cancelled} && publisher->calls==beforeHide+1 && monitor.connected);

    results.clear(); ids.clear(); publisher->succeeds=true;
    source.show();
    controller.requestClipboard(firstItem,false,222,&source,[&](quint64 id,Result result) {
        completed(id,result); if (result==Result::Published) source.hide();
    });
    check("success-hide-does-not-cancel",QTest::qWaitFor([&](){return !results.isEmpty();},200)
        && results==QList<Result>{Result::Published} && !source.isVisible());
    QTest::qWait(60);
    check("success-completion-once",results.size()==1);

    results.clear(); ids.clear();
    ClipboardItem mutableItem=firstItem;
    publisher->failuresRemaining=2;
    controller.requestClipboard(mutableItem,false,0,&context,completed);
    mutableItem=secondItem;
    check("retry-uses-original-snapshot",QTest::qWaitFor([&](){return !results.isEmpty();},800)
        && results==QList<Result>{Result::Published} && publisher->payload
        && publisher->payload->text()==QStringLiteral("P01d first success"));

    results.clear(); ids.clear();
    QImage syntheticImage(8,6,QImage::Format_ARGB32); syntheticImage.fill(QColor("#1264a8"));
    QMimeData imageMime; imageMime.setImageData(syntheticImage);
    const ClipboardItem imageItem(QPixmap(),&imageMime);
    publisher->failuresRemaining=1;
    controller.requestClipboard(imageItem,false,0,&context,completed);
    check("recovery-keeps-typed-image",QTest::qWaitFor([&](){return !results.isEmpty();},500)
        && results==QList<Result>{Result::Published} && publisher->payload
        // QPixmap normalizes opaque ARGB32 to RGB32; compare every pixel in a common format.
        && qvariant_cast<QImage>(publisher->payload->imageData()).convertToFormat(QImage::Format_ARGB32)==syntheticImage);

    results.clear(); ids.clear();
    QMimeData colorMime; colorMime.setColorData(QColor("#93bc17"));
    const ClipboardItem colorItem(QPixmap(),&colorMime);
    publisher->failuresRemaining=1;
    controller.requestClipboard(colorItem,false,0,&context,completed);
    check("recovery-keeps-typed-color",QTest::qWaitFor([&](){return !results.isEmpty();},500)
        && results==QList<Result>{Result::Published} && publisher->payload
        && qvariant_cast<QColor>(publisher->payload->colorData())==QColor("#93bc17"));
    return passed;
}
#endif
