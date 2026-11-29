// input: Test-only receiver process, real native foreground and paste controller.
// output: Actual readback/refusal/recovery with scoped restore grants and per-stage prerequisite diagnostics.
// pos: Windows system-clipboard integration; invoked only by explicit opt-in.
// update: Keep tests/windows/README.md and tools/windows/verify.ps1 in sync.
#include "PasteFocusSmoke.h"
#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QSaveFile>
#include <QSignalSpy>
#include <QUuid>
#include <QtTest/QTest>
#include <qt_windows.h>
#include "PasteFocusDiagnostics.h"
#include "PasteReadbackProtocol.h"
#include "PublicationRecoveryEvidence.h"
#include "ReceiverForegroundRestore.h"
#include "utils/RuntimeProfile.h"
#include "widget/ClipboardPasteController.h"
#include "widget/MPasteWidget.h"

namespace {
struct OwnedReceiver {
    QProcess process;
    ~OwnedReceiver() {
        if (process.state() != QProcess::NotRunning) { process.kill(); process.waitForFinished(3000); }
    }
};
}

bool runWindowsPasteSmoke(MPasteWidget &panel, ClipboardPasteController &paste, const ClipboardItem &item,
                          QJsonArray &checks, QJsonObject &system) {
    system.insert(QStringLiteral("pasteRounds"),0);
    system.insert(QStringLiteral("startHandshakeVerified"),false);
    const QString runId=QUuid::createUuid().toString(QUuid::Id128);
    int roundIndex=0;
    QJsonArray rounds;
    QJsonObject currentRound;
    PasteFocusDiagnostics::Journal journal;
    system.insert("readbackRunId",runId);
    const auto syncRound=[&]() {
        if(!currentRound.isEmpty()) {
            if(rounds.size()<roundIndex) rounds.append(currentRound);
            else rounds[roundIndex-1]=currentRound;
        }
        system.insert("rounds",rounds);
    };
    const auto record=[&](const QString &phase, const QJsonObject &details) {
        auto correlated=details;
        correlated.insert("runId",runId); correlated.insert("round",roundIndex);
        correlated.insert("pasteRequestId",runId+":"+QString::number(roundIndex));
        correlated.insert("clipboard",PasteFocusDiagnostics::clipboard());
        journal.append(phase,correlated);
        syncRound();
        if(!journal.save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/paste-focus-diagnostics.json"),
                        {{"runId",runId},{"rounds",rounds},{"pasteRounds",system.value("pasteRounds")}}))
            qWarning()<<"[paste-focus-smoke] could not save diagnostics";
        system.insert("focusDiagnostics",journal.events);
        system.insert("diagnosticIo",journal.stats());
    };
    record("before-receiver",PasteFocusDiagnostics::snapshot());
    const auto check = [&](const QString &name,bool ok) {
        checks.append(QJsonObject{{QStringLiteral("name"),name},{QStringLiteral("passed"),ok}});
        qInfo().noquote() << "[paste-focus-smoke]" << name << (ok ? "PASS" : "FAIL");
        if (!ok && system.value(QStringLiteral("status")).toString()!=QStringLiteral("prerequisite_failed"))
            system.insert(QStringLiteral("status"),QStringLiteral("failed"));
        return ok;
    };
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    const QString name = QStringLiteral("mypaste-p01b-") + QUuid::createUuid().toString(QUuid::Id128);
    if (!check(QStringLiteral("receiver-server"),server.listen(name))) return false;
    OwnedReceiver receiver;
    receiver.process.start(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("paste_receiver.exe")),
        {QStringLiteral("--test-profile"), QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("receiver-profile")),
         QStringLiteral("--test-system-clipboard"),QStringLiteral("--server"),name,
         QStringLiteral("--parent-process"),QString::number(GetCurrentProcessId())});
    if (!check(QStringLiteral("receiver-started"),receiver.process.waitForStarted(5000)
        && QTest::qWaitFor([&](){return server.hasPendingConnections();},5000))) return false;
    std::unique_ptr<QLocalSocket> socket(server.nextPendingConnection());
    QByteArray pending;
    QList<QJsonObject> messages;
    const auto collect = [&]() {
        pending.append(socket->readAll());
        while(pending.contains('\n')) {
            const int end = pending.indexOf('\n');
            messages.append(QJsonDocument::fromJson(pending.left(end)).object()); pending.remove(0,end+1);
        }
    };
    if (!check(QStringLiteral("receiver-ready"),QTest::qWaitFor([&](){collect();return !messages.isEmpty();},5000))) return false;
    const auto hello=messages.takeFirst();
    record("receiver-ready",hello);
    if(!check("receiver-handshake-protocol",hello.value("type").toString()==QStringLiteral("ready")
        && hello.value("protocolVersion").toInt()==4)) return false;
    const quintptr target=hello.value(QStringLiteral("target")).toString().toULongLong();
    const quintptr decoy=hello.value(QStringLiteral("decoy")).toString().toULongLong();
    DWORD process=0,decoyProcess=0;
    const DWORD targetThread=GetWindowThreadProcessId(reinterpret_cast<HWND>(target),&process);
    const DWORD decoyThread=GetWindowThreadProcessId(reinterpret_cast<HWND>(decoy),&decoyProcess);
    if (!check(QStringLiteral("receiver-owned-window"),target && decoy && process == receiver.process.processId()
        && decoyProcess==process && targetThread && targetThread==decoyThread
        && IsWindow(reinterpret_cast<HWND>(decoy)))) return false;
    const QString nonce=QUuid::createUuid().toString(QUuid::Id128);
    int commandId=0;
    QJsonObject lastRequest;
    QObject::connect(&receiver.process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),&server,
        [&](int exitCode,QProcess::ExitStatus status) {
            system.insert("receiverExit",QJsonObject{{"code",exitCode},{"status",int(status)}});
            record("receiver-exit",system.value("receiverExit").toObject());
        });
    const auto command = [&](const QString &action) {
        const int id=++commandId;
        auto request=PasteReadbackProtocol::request(runId,roundIndex,id,action);
        request.insert("nonce",nonce); request.insert("process",QString::number(GetCurrentProcessId()));
        lastRequest=request;
        record("request-"+action,{{"identity",PasteReadbackProtocol::identity(request)},
            {"socketState",int(socket->state())}});
        const bool writeAccepted=socket->write(QJsonDocument(request).toJson(QJsonDocument::Compact)+'\n')>=0;
        socket->flush();
        QJsonObject response;
        const bool replied=QTest::qWaitFor([&](){
            collect();
            for(int i=0;i<messages.size();) {
                const auto candidate=messages[i];
                if(PasteReadbackProtocol::matches(request,candidate)) {
                    response=messages.takeAt(i);return true;
                }
                if(candidate.contains("requestId") || candidate.contains("id")) {
                    record("rejected-response",{{"identity",PasteReadbackProtocol::identity(messages.takeAt(i))}});
                } else ++i;
            }
            return !writeAccepted || socket->state()!=QLocalSocket::ConnectedState || receiver.process.state()==QProcess::NotRunning;
        },3000) && !response.isEmpty();
        if (!replied) qWarning() << "[paste-focus-smoke] receiver command failed" << action << id;
        system.insert("receiverIpc",QJsonObject{{"replied",replied},{"socketState",int(socket->state())},
            {"processState",int(receiver.process.state())},{"error",socket->errorString()}});
        record("receiver-"+action,QJsonObject{{"identity",PasteReadbackProtocol::identity(request)},
            {"replied",replied},{"ipc",system.value("receiverIpc")},{"native",response.value("native")},
            {"operation",response.value("operation")},{"commandAccepted",response.value("commandAccepted")},
            {"editorFocused",response.value("editorFocused")},
            {"inputEvents",response.value("inputEvents")},{"targetSummary",response.value("targetSummary")},
            {"decoySummary",response.value("decoySummary")},
            {"receiverClipboard",response.value("clipboard")},{"replyAt",response.value("replyAt")},
            {"activeRound",response.value("activeRound")},{"receiverEvents",response.value("receiverEvents")},
            {"receiverTrace",response.value("receiverTrace")},
            {"handshakeComplete",response.value("handshakeComplete")}});
        return response;
    };
    const auto fg = [](){return reinterpret_cast<quintptr>(GetForegroundWindow());};
    const auto ownedForeground=[&]() {
        DWORD currentProcess=0;
        const DWORD currentThread=GetWindowThreadProcessId(reinterpret_cast<HWND>(target),&currentProcess);
        return fg()==target && currentProcess==process && currentThread==targetThread;
    };
    if(!check("receiver-arm-start",command("arm").value("commandAccepted").toBool())) return false;
    qInfo().noquote()<<"[paste-focus-smoke] P01B_WAIT_START: 请在 MyPaste P01b synthetic paste target 窗口点击“开始验证”（120秒）；未握手不发送粘贴。";
    QJsonObject start;
    const bool startReceived=QTest::qWaitFor([&]() {
        collect();
        for(int i=0;i<messages.size();++i) if(messages[i].value("type").toString()==QStringLiteral("start")) {
            start=messages.takeAt(i); return true;
        }
        return socket->state()!=QLocalSocket::ConnectedState || receiver.process.state()==QProcess::NotRunning;
    },120000) && !start.isEmpty();
    record("start-event",start);
    const auto clickNative=start.value("clickNative").toObject();
    const auto clickedTarget=clickNative.value("target").toObject();
    const bool handshake=startReceived && start.value("nonce").toString()==nonce
        && start.value("accepted").toBool() && start.value("mouseRelease").toBool()
        && start.value("handshakeComplete").toBool() && start.value("editorFocused").toBool()
        && start.value("parentGrant").toObject().value("accepted").toBool()
        && clickedTarget.value("hwnd").toString()==QString::number(target)
        && clickedTarget.value("process").toString()==QString::number(process)
        && clickedTarget.value("thread").toString()==QString::number(targetThread)
        && clickNative.value("foreground").toObject().value("hwnd")==clickedTarget.value("hwnd")
        && ownedForeground();
    record("parent-start-recheck",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy)));
    system.insert("startHandshake",start);
    if(!handshake) {
        system.insert("status","prerequisite_failed");
        system.insert("prerequisite",startReceived ? "receiver click/native-foreground handshake rejected"
                                                   : "receiver Start validation click was not received before timeout or disconnect");
        check("receiver-start-native-handshake",false); return false;
    }
    check("receiver-start-native-handshake",true);
    system.insert("startHandshakeVerified",true);
    qInfo()<<"[paste-focus-smoke] P01B_START_CONFIRMED: native foreground and click verified; starting publication-refusal check and ten rounds";
    QSignalSpy finished(&paste,&ClipboardPasteController::pastingFinished);
    QSignalSpy failed(&paste,&ClipboardPasteController::pastingFailed);
    QSignalSpy started(&paste,&ClipboardPasteController::pastingStarted);
    for(int round=1;round<=10;++round) {
        roundIndex=round;
        const QString expected=item.getText()+QStringLiteral(" | P01c %1 round %2").arg(runId).arg(round);
        QMimeData roundMime; roundMime.setText(expected);
        const ClipboardItem roundItem(QPixmap(),&roundMime);
        currentRound={{"runId",runId},{"round",round},{"pasteRequestId",runId+":"+QString::number(round)},
            {"expectedSummary",PasteFocusDiagnostics::textSummary(expected)},{"readback",false}};
        record("round-begin",currentRound);
        if (!check(QStringLiteral("round-%1-prepare").arg(round),command(QStringLiteral("prepare")).value("commandAccepted").toBool())) return false;
        qInfo() << "[paste-focus-smoke] waiting for owned native receiver foreground, round" << round;
        if (!QTest::qWaitFor([&](){return fg()==target;},30000)) {
            record("round-foreground-timeout",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy)));
            system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
            system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled receiver did not obtain native foreground"));
            check(QStringLiteral("round-%1-native-foreground-prerequisite").arg(round),false); return false;
        }
        if(round==1) {
            // Real publication rejection is separate from the ten successful rounds.
            // Keep the lock on the other process/thread; the parent never reads any
            // pre-existing clipboard payload and never sends after a false return.
            if(!check("publication-refusal-target-foreground",QTest::qWaitFor(ownedForeground,3000))) return false;
            const auto locked=command("hold-clipboard");
            const bool held=locked.value("commandAccepted").toBool() && locked.value("clipboardLockHeld").toBool()
                && locked.value("clipboard").toObject().value("openWindow").toObject().value("hwnd").toString()==QString::number(target);
            if(!check("publication-refusal-native-lock",held)) return false;
            const int beforeStart=started.size(), beforeComplete=finished.size();
            record("locked-publish-before",{});
            const bool accepted=paste.setClipboard(item);
            record("locked-publish-returned",{{"returned",accepted},{"fingerprintEmpty",paste.lastPastedFingerprint().isEmpty()}});
            // Preserve P01d's single-attempt gate independently of P01e recovery.
            if(accepted) paste.pasteToTarget(WId(target));
            const auto blockedRead=command("read");
            const bool empty=PasteReadbackProtocol::readbackVerified(lastRequest,blockedRead,QString(),
                socket->state()==QLocalSocket::ConnectedState);
            const bool lockStillHeld=blockedRead.value("clipboardLockHeld").toBool();
            const auto unlocked=command("release-clipboard");
            const bool refused=!accepted && lockStillHeld && empty && paste.lastPastedFingerprint().isEmpty()
                && started.size()==beforeStart && finished.size()==beforeComplete && !paste.isPasting();
            system.insert("publicationRefusal",QJsonObject{{"verified",refused},{"returned",accepted},
                {"lockHeldDuringRead",lockStillHeld},{"bothEmpty",empty},{"sessionStarts",started.size()-beforeStart},
                {"lockReleased",unlocked.value("commandAccepted")}});
            if(!check("publication-refusal-lock-released",unlocked.value("commandAccepted").toBool()
                && !unlocked.value("clipboardLockHeld").toBool())) return false;
            if(!check("publication-refusal-no-send-both-empty",refused)) return false;
            system.insert("publicationRefusalVerified",true);
        }
        if (!check(QStringLiteral("round-%1-grant-parent").arg(round),command(QStringLiteral("grant")).value("commandAccepted").toBool())) return false;
        panel.show(); panel.raise(); panel.activateWindow();
        const bool panelActivation=SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
        record("panel-activation",QJsonObject{{"activationAccepted",panelActivation},
            {"panel",PasteFocusDiagnostics::window(reinterpret_cast<HWND>(panel.winId()))},
            {"native",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy))}});
        if (!QTest::qWaitFor([&](){return fg()==quintptr(panel.winId());},3000)) {
            system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
            system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled panel did not obtain native foreground"));
            check(QStringLiteral("round-%1-panel-foreground-prerequisite").arg(round),false); return false;
        }
        if (round==1) {
            // Dedicated recovery scenarios precede (and cannot replace) the original ten rounds.
            using Result=ClipboardPasteController::PublicationResult;
            const auto restorePanel=[&](const QString &scenario) {
                const auto foreground=fg();
                const auto sameWindow=[](quintptr window,DWORD expectedProcess,DWORD expectedThread) {
                    DWORD actualProcess=0;
                    return IsWindow(reinterpret_cast<HWND>(window))
                        && GetWindowThreadProcessId(reinterpret_cast<HWND>(window),&actualProcess)==expectedThread
                        && actualProcess==expectedProcess;
                };
                const bool receiverIdentity=receiver.process.state()==QProcess::Running
                    && receiver.process.processId()==process && sameWindow(target,process,targetThread)
                    && sameWindow(decoy,process,decoyThread);
                using Source=ReceiverForegroundRestore::Source;
                const auto source=foreground==quintptr(panel.winId())
                    && sameWindow(foreground,GetCurrentProcessId(),GetCurrentThreadId()) ? Source::Panel
                    : receiverIdentity && (foreground==target || foreground==decoy) ? Source::Receiver : Source::Other;
                QJsonObject restore{{"source",source==Source::Panel ? "panel" : source==Source::Receiver ? "receiver" : "other"},
                    {"receiverIdentity",receiverIdentity},{"grantRequired",source==Source::Panel},{"grantAttempted",false},
                    {"receiverProcess",QString::number(process)},
                    {"before",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy))}};
                const auto resetFailure=!receiverIdentity ? QStringLiteral("receiver-identity")
                    : ReceiverForegroundRestore::restorePanel(process,source,
                    [&](quint32 receiverProcess) {
                        SetLastError(ERROR_SUCCESS);
                        const bool granted=AllowSetForegroundWindow(receiverProcess)!=0;
                        const DWORD error=granted ? ERROR_SUCCESS : GetLastError();
                        restore.insert("grantAttempted",true); restore.insert("grantAccepted",granted);
                        restore.insert("grantError",int(error));
                        record("recovery-"+scenario+"-grant-receiver",restore);
                        return granted;
                    },
                    [&](const QString &action) {
                        const auto response=command(action);
                        restore.insert(action=="grant" ? "parentGrant" : "reset",QJsonObject{
                            {"accepted",response.value("commandAccepted")},{"operation",response.value("operation")}});
                        return response.value("commandAccepted").toBool() && (action!="reset-round"
                            || ReceiverForegroundRestore::resetVerified(lastRequest,response,
                                socket->state()==QLocalSocket::ConnectedState));
                    },
                    [&]() { return QTest::qWaitFor(ownedForeground,3000); },
                    [&]() { panel.show(); panel.raise(); panel.activateWindow();
                        const bool activated=SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
                        restore.insert("panelActivationAccepted",activated); },
                    [&]() { return QTest::qWaitFor([&](){return fg()==quintptr(panel.winId());},3000); });
                restore.insert("failedStage",resetFailure); restore.insert("verified",resetFailure.isEmpty());
                restore.insert("after",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy)));
                system.insert("publicationRecovery-"+scenario+"-restore",restore);
                record("recovery-"+scenario+"-restore",restore);
                if(!resetFailure.isEmpty()) {
                    const bool protocolFailure=resetFailure=="reset-round";
                    system.insert("recoveryRestoreFailure",QJsonObject{{"scenario",scenario},{"stage",resetFailure},
                        {"kind",protocolFailure ? "receiver-command" : "native-foreground-prerequisite"}});
                    if(!protocolFailure) {
                        system.insert("status","prerequisite_failed");
                        system.insert("prerequisite","recovery-"+scenario+" restore failed at "+resetFailure);
                    }
                }
                return resetFailure.isEmpty();
            };
            for (const QString &scenario : {QStringLiteral("persistent"),QStringLiteral("focus-cancel"),QStringLiteral("short")}) {
                const auto lock=command(scenario=="short" ? "hold-clipboard-short" : "hold-clipboard");
                if (!check("recovery-"+scenario+"-lock",lock.value("commandAccepted").toBool()
                    && lock.value("clipboardLockHeld").toBool())) return false;
                if (scenario=="focus-cancel" && !check("recovery-cancel-grant",AllowSetForegroundWindow(process))) return false;
                QObject requestLifetime;
                QJsonArray attempts;
                QObject::connect(&paste,&ClipboardPasteController::publicationAttemptFinished,&requestLifetime,
                    [&](quint64 requestId,int attempt,bool confirmed,qint64 nativeMs) {
                        attempts.append(QJsonObject{{"requestId",QString::number(requestId)},
                            {"attempt",attempt},{"confirmed",confirmed},{"nativeMs",nativeMs}});
                    });
                bool done=false;
                Result result=Result::Failed;
                const int startsBefore=started.size(), finishesBefore=finished.size(), failuresBefore=failed.size();
                const quint64 scenarioRequest=paste.requestClipboard(roundItem,false,WId(target),&requestLifetime,[&](quint64,Result value) {
                    result=value; done=true;
                    if(value==Result::Published) { panel.hide(); paste.pasteToTarget(WId(target)); }
                });
                QJsonObject beforeSwitch;
                if(scenario=="focus-cancel") {
                    // Observe an actual refused attempt while completion is still pending;
                    // a fixed delay alone cannot prove a retry wait was exercised.
                    const bool observed=QTest::qWaitFor([&](){return done || !attempts.isEmpty();},1000);
                    const bool pendingAfterRefusal=observed && PublicationRecoveryEvidence::waitingAfterRefusal(
                        &requestLifetime,attempts,done,scenarioRequest);
                    const auto foregroundBeforeSwitch=fg();
                    const bool waiting=pendingAfterRefusal && foregroundBeforeSwitch==quintptr(panel.winId());
                    beforeSwitch={{"requestId",QString::number(scenarioRequest)},{"completed",done},
                        {"attempts",attempts},{"waitingAfterRefusal",waiting},
                        {"foreground",QString::number(foregroundBeforeSwitch)},
                        {"expectedPanel",QString::number(quintptr(panel.winId()))}};
                    system.insert("publicationRecovery-focus-cancel-beforeSwitch",beforeSwitch);
                    record("recovery-cancel-before-switch",beforeSwitch);
                    if (!check("recovery-cancel-pending-after-refusal",waiting)) {
                        paste.cancelPublication(); return false;
                    }
                    DWORD_PTR activation=0;
                    const bool processed=SendMessageTimeoutW(reinterpret_cast<HWND>(decoy),
                        PasteFocusDiagnostics::activateDecoyMessage,GetCurrentProcessId(),0,
                        SMTO_BLOCK|SMTO_ABORTIFHUNG,3000,&activation)!=0;
                    if (!check("recovery-cancel-decoy-foreground",processed && (activation&2) && fg()==decoy)) {
                        paste.cancelPublication(); return false;
                    }
                }
                const bool completed=QTest::qWaitFor([&](){return done;},1800);
                if (!completed) paste.cancelPublication();
                QJsonObject read;
                bool verified=false;
                if (scenario=="short") {
                    const bool refusedBeforeRecovery=attempts.size()>1 && !attempts.first().toObject().value("confirmed").toBool();
                    const bool sent=completed && refusedBeforeRecovery && result==Result::Published
                        && QTest::qWaitFor([&](){return finished.size()>finishesBefore;},4000)
                        && failed.size()==failuresBefore && started.size()==startsBefore+1;
                    verified=sent && QTest::qWaitFor([&]() {
                        read=command("read");
                        return PasteReadbackProtocol::readbackVerified(lastRequest,read,expected,
                            socket->state()==QLocalSocket::ConnectedState);
                    },4000);
                } else {
                    read=command("read");
                    verified=completed && result==(scenario=="persistent" ? Result::Failed : Result::Cancelled)
                        && started.size()==startsBefore && !paste.isPasting()
                        && paste.lastPastedFingerprint().isEmpty() && read.value("clipboardLockHeld").toBool()
                        && PasteReadbackProtocol::readbackVerified(lastRequest,read,QString(),
                            socket->state()==QLocalSocket::ConnectedState);
                }
                const auto release=command("release-clipboard");
                system.insert("publicationRecovery-"+scenario,QJsonObject{{"verified",verified},
                    {"result",int(result)},{"sessionStarts",started.size()-startsBefore},
                    {"attempts",attempts},{"beforeSwitch",beforeSwitch},{"readback",read},{"release",release}});
                record("recovery-"+scenario,system.value("publicationRecovery-"+scenario).toObject());
                if (!check("recovery-"+scenario,verified && release.value("commandAccepted").toBool()
                    && !release.value("clipboardLockHeld").toBool())) return false;
                if (!check("recovery-"+scenario+"-restore",restorePanel(scenario))) return false;
            }
        }
        record("publish-before",{{"expectedSummary",PasteFocusDiagnostics::textSummary(expected)}});
        QObject publicationLifetime;
        bool publicationDone=false;
        auto publicationResult=ClipboardPasteController::PublicationResult::Failed;
        paste.requestClipboard(roundItem,false,WId(target),&publicationLifetime,
            [&](quint64,ClipboardPasteController::PublicationResult result) {
                publicationDone=true; publicationResult=result;
            });
        const bool exported=QTest::qWaitFor([&](){return publicationDone;},1500)
            && publicationResult==ClipboardPasteController::PublicationResult::Published;
        if (!publicationDone) paste.cancelPublication();
        record("publish-returned",{{"returned",exported}});
        if (!check(QStringLiteral("round-%1-export").arg(round),exported)) return false;
        const int before=finished.size(), beforeFailure=failed.size();
        panel.hide();
        record("paste-request-before",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy)));
        paste.pasteToTarget(WId(target));
        const bool controllerFinished=QTest::qWaitFor([&](){return finished.size()>before;},4000)
            && !paste.isPasting() && failed.size()==beforeFailure;
        currentRound.insert("controllerFinished",controllerFinished);
        record("controller-returned",{{"finished",controllerFinished},
            {"failure",failed.size()>beforeFailure ? failed.last()[0].toString() : QString()}});
        if (!check(QStringLiteral("round-%1-controller-finished").arg(round),controllerFinished)) return false;
        QJsonObject readback;
        const bool received=QTest::qWaitFor([&](){
            readback=command(QStringLiteral("read"));
            const bool connected=socket->state()==QLocalSocket::ConnectedState && receiver.process.state()!=QProcess::NotRunning;
            return PasteReadbackProtocol::readbackVerified(lastRequest,readback,expected,connected) || !connected;
        },4000);
        const bool exact=received && PasteReadbackProtocol::readbackVerified(lastRequest,readback,expected,
            socket->state()==QLocalSocket::ConnectedState && receiver.process.state()!=QProcess::NotRunning);
        const bool decoyEmpty=PasteReadbackProtocol::decoyEmptyObserved(readback);
        currentRound.insert("readback",exact); currentRound.insert("decoyEmpty",decoyEmpty);
        for(const auto key : {"targetSummary","decoySummary","inputEvents","receiverEvents","receiverTrace","activeRound"})
            currentRound.insert(key,readback.value(key));
        currentRound.insert("readRequest",PasteReadbackProtocol::identity(lastRequest));
        currentRound.insert("readReply",PasteReadbackProtocol::identity(readback));
        record("readback-complete",currentRound);
        if (!check(QStringLiteral("round-%1-target-readback").arg(round),exact && decoyEmpty)) return false;
        system.insert(QStringLiteral("pasteRounds"),round);
    }
    system.insert(QStringLiteral("targetReadbackVerified"),true);
    currentRound={}; roundIndex=11;
    if(!check("decoy-prepare",command("prepare").value("commandAccepted").toBool())) return false;
    if(!check("decoy-target-foreground",QTest::qWaitFor(ownedForeground,3000))) return false;
    if(!check("decoy-grant-parent",command("grant").value("commandAccepted").toBool())) return false;
    panel.show(); panel.activateWindow(); SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
    if (!check(QStringLiteral("decoy-panel-foreground"),QTest::qWaitFor([&](){return fg()==quintptr(panel.winId());},3000))) return false;
    SetLastError(ERROR_SUCCESS);
    const bool receiverGrant=AllowSetForegroundWindow(process);
    const DWORD receiverGrantError=receiverGrant ? ERROR_SUCCESS : GetLastError();
    record("decoy-grant-receiver",QJsonObject{{"accepted",receiverGrant},{"error",int(receiverGrantError)},
        {"process",QString::number(process)}});
    if(!check("decoy-grant-receiver",receiverGrant)) return false;
    const int beforeFailure=failed.size(), beforeFinished=finished.size();
    panel.hide(); paste.pasteToTarget(WId(target));
    const HWND decoyWindow=reinterpret_cast<HWND>(decoy);
    // Execute activation on the receiver's own input queue, after the request
    // starts and before this thread can dispatch any paste timer.
    DWORD_PTR activationResult=0;
    const bool activationProcessed=SendMessageTimeoutW(decoyWindow,PasteFocusDiagnostics::activateDecoyMessage,
        GetCurrentProcessId(),0,SMTO_BLOCK | SMTO_ABORTIFHUNG,3000,&activationResult)!=0;
    const bool activationAccepted=(activationResult & 1)!=0;
    const bool receiverConfirmed=(activationResult & 2)!=0;
    const quintptr foreground=fg();
    system.insert(QStringLiteral("foregroundChangeSetup"),QJsonObject{
        {QStringLiteral("activationAccepted"),activationAccepted},
        {QStringLiteral("activationProcessed"),activationProcessed},
        {QStringLiteral("receiverConfirmed"),receiverConfirmed},
        {QStringLiteral("method"),QStringLiteral("receiver-thread-synchronous-activation")},
        {QStringLiteral("expectedWindow"),QString::number(decoy)},
        {QStringLiteral("actualWindow"),QString::number(foreground)}});
    collect();
    for(int i=0;i<messages.size();++i) if(messages[i].value("type").toString()==QStringLiteral("decoy-activation")) {
        record("decoy-activation",messages.takeAt(i)); break;
    }
    record("decoy-parent-recheck",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),decoyWindow));
    if (!activationProcessed || !receiverConfirmed || foreground!=decoy) {
        system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
        system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled decoy did not obtain native foreground"));
        check(QStringLiteral("decoy-native-foreground"),false); return false;
    }
    check(QStringLiteral("decoy-native-foreground"),true);
    if (!check(QStringLiteral("foreground-change-rejected"),QTest::qWaitFor([&](){return finished.size()>beforeFinished;},4000)
        && failed.size()==beforeFailure+1 && failed.last()[0].toString()==QStringLiteral("ForegroundChanged") && !paste.isPasting())) return false;
    const auto rejected=command(QStringLiteral("read"));
    if (!check(QStringLiteral("rejected-paste-left-both-targets-empty"),
        PasteReadbackProtocol::readbackVerified(lastRequest,rejected,QString(),socket->state()==QLocalSocket::ConnectedState))) return false;
    system.insert(QStringLiteral("foregroundChangeRejected"),true);
    system.insert(QStringLiteral("status"),QStringLiteral("passed"));
    command(QStringLiteral("quit"));
    return true;
}
