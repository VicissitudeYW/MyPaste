// input: Offscreen receiver process and a private local socket; no system input.
// output: Handshake, reset and foreground-handoff regressions with identity/lease and failure-stage guards.
// pos: Windows test helper contract, independent of real desktop acceptance.
// update: Keep tests/windows/README.md and paste_receiver.cpp in sync.
#include <QtTest>
#include <QDir>
#include <QLocalServer>
#include <QLocalSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QUuid>
#include <QMimeData>
#include "PasteReadbackProtocol.h"
#include "ControlledPasteEditor.h"
#include "ReceiverRoundControl.h"
#include "ReceiverForegroundRestore.h"

class ReceiverHandshakeTests : public QObject {
    Q_OBJECT
    QLocalServer server;
    QProcess receiver;
    std::unique_ptr<QLocalSocket> socket;
    QByteArray pending;
    QList<QJsonObject> messages;
    int sequence=0;
    QJsonObject lastRequest;
    void collect() {
        pending+=socket->readAll();
        while (pending.contains('\n')) {
            const int end=pending.indexOf('\n');
            messages.append(QJsonDocument::fromJson(pending.left(end)).object());
            pending.remove(0,end+1);
        }
    }
    QJsonObject request(const QString &action, QString process={}) {
        const int id=++sequence;
        if(process.isEmpty()) process=QString::number(QCoreApplication::applicationPid());
        lastRequest=QJsonObject{{"id",id},{"requestId",id},{"runId","contract-run"},
            {"round",0},{"pasteRequestId","contract-run:0"},{"action",action},{"process",process},
            {"nonce",QStringLiteral("contract-handshake-nonce")}};
        socket->write(QJsonDocument(lastRequest).toJson(QJsonDocument::Compact)+'\n');
        socket->flush();
        QJsonObject response;
        const bool replied=QTest::qWaitFor([&](){
            collect();
            for(int i=0;i<messages.size();++i) if(messages[i].value("id").toInt()==id) {
                response=messages.takeAt(i); return true;
            }
            return false;
        },3000);
        if(!replied) qWarning()<<"Receiver did not reply"<<action;
        return response;
    }
private slots:
    void init() {
        const QString serverName="mypaste-p01b-"+QUuid::createUuid().toString(QUuid::Id128);
        QVERIFY(server.listen(serverName));
        const QString work=QCoreApplication::applicationDirPath()+"/p01b-work";
        QVERIFY(QDir().mkpath(work));
        QTemporaryDir profile(work+"/handshake-contract-XXXXXX");
        QVERIFY(profile.isValid());
        profile.setAutoRemove(false); // Retain process evidence by project agreement.
        auto environment=QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM","offscreen");
        receiver.setProcessEnvironment(environment);
        receiver.start(QCoreApplication::applicationDirPath()+"/paste_receiver.exe",
            {"--test-profile",profile.path(),"--test-system-clipboard","--server",serverName,
             "--parent-process",QString::number(QCoreApplication::applicationPid())});
        QVERIFY(receiver.waitForStarted(3000));
        QVERIFY(QTest::qWaitFor([&](){return server.hasPendingConnections();},5000));
        socket.reset(server.nextPendingConnection());
        QVERIFY(QTest::qWaitFor([&](){collect();return !messages.isEmpty();},3000));
        const auto ready=messages.takeFirst();
        QCOMPARE(ready.value("type").toString(),QStringLiteral("ready"));
        QCOMPARE(ready.value("protocolVersion"),QJsonValue(4));
    }
    void commandCannotSubstituteForClick() {
        const auto response=request("start");
        QCOMPARE(response.value("commandAccepted"),QJsonValue(false));
        QCOMPARE(response.value("handshakeComplete"),QJsonValue(false));
        QVERIFY(messages.isEmpty());
    }
    void prepareCannotSubstituteForClick() {
        const auto armed=request("arm");
        QCOMPARE(armed.value("commandAccepted"),QJsonValue(true));
        QCOMPARE(armed.value("handshakeComplete"),QJsonValue(false));
        const auto prepared=request("prepare");
        QCOMPARE(prepared.value("commandAccepted"),QJsonValue(false));
        const auto state=request("read");
        QCOMPARE(state.value("handshakeComplete"),QJsonValue(false));
        QVERIFY(state.value("targetText").toString().isEmpty());
        QVERIFY(state.value("decoyText").toString().isEmpty());
        QVERIFY(messages.isEmpty());
    }
    void wrongParentCannotArm() {
        const auto response=request("arm",QString::number(QCoreApplication::applicationPid()+1));
        QCOMPARE(response.value("commandAccepted"),QJsonValue(false));
        QCOMPARE(response.value("handshakeComplete"),QJsonValue(false));
    }
    void responseCarriesRequestIdentity() {
        const auto response=request("read");
        QCOMPARE(response.value("runId"),QJsonValue("contract-run"));
        QCOMPARE(response.value("round"),QJsonValue(0));
        QCOMPARE(response.value("requestId"),QJsonValue(sequence));
        QCOMPARE(response.value("pasteRequestId"),QJsonValue("contract-run:0"));
        QCOMPARE(response.value("action"),QJsonValue("read"));
    }
    void wrongParentCannotRead() {
        const auto response=request("read",QString::number(QCoreApplication::applicationPid()+1));
        QCOMPARE(response.value("commandAccepted"),QJsonValue(false));
    }
    void commandCannotLockBeforeHandshake() {
        const auto response=request("hold-clipboard");
        QCOMPARE(response.value("commandAccepted"),QJsonValue(false));
        QCOMPARE(response.value("clipboardLockHeld"),QJsonValue(false));
        const auto shortLease=request("hold-clipboard-short");
        QCOMPARE(shortLease.value("commandAccepted"),QJsonValue(false));
        QCOMPARE(shortLease.value("clipboardLockHeld"),QJsonValue(false));
    }
    void recoveryResetCannotSubstituteForClick() {
        QCOMPARE(request("arm").value("commandAccepted"),QJsonValue(true));
        const auto response=request("reset-round");
        QCOMPARE(response.value("commandAccepted"),QJsonValue(false));
        QCOMPARE(response.value("handshakeComplete"),QJsonValue(false));
        QVERIFY(response.value("activeRound").toObject().isEmpty());
    }
    void recoveryResetClearsEditorsWithoutAdvancingRound() {
        ControlledPasteEditor editor;
        QTextEdit decoy;
        QJsonObject active;
        const auto initial=PasteReadbackProtocol::request("recovery-run",1,1,"prepare");
        QVERIFY(ReceiverRoundControl::prepareEditors(initial,true,true,false,active,editor,decoy));
        const auto preparedIdentity=active;
        for (int scenario=0;scenario<3;++scenario) {
            QTest::keyClick(&editor,Qt::Key_A);
            decoy.setPlainText("previous-scenario");
            const auto reset=PasteReadbackProtocol::request("recovery-run",1,scenario+2,"reset-round");
            QVERIFY(ReceiverRoundControl::prepareEditors(reset,true,true,false,active,editor,decoy));
            QCOMPARE(active,preparedIdentity);
            QVERIFY(editor.toPlainText().isEmpty());
            QVERIFY(decoy.toPlainText().isEmpty());
            QVERIFY(editor.inputEvents().isEmpty());
            QCOMPARE(editor.context,preparedIdentity);
        }
        const auto replay=PasteReadbackProtocol::request("recovery-run",1,5,"prepare");
        QVERIFY(!ReceiverRoundControl::prepareEditors(replay,true,true,false,active,editor,decoy));
        const auto skipped=PasteReadbackProtocol::request("recovery-run",3,6,"prepare");
        QVERIFY(!ReceiverRoundControl::prepareEditors(skipped,true,true,false,active,editor,decoy));
        const auto next=PasteReadbackProtocol::request("recovery-run",2,6,"prepare");
        QVERIFY(ReceiverRoundControl::prepareEditors(next,true,true,false,active,editor,decoy));
        QCOMPARE(active.value("round"),QJsonValue(2));
    }
    void recoveryResetRejectsInvalidContextWithoutClearing() {
        ControlledPasteEditor editor;
        QTextEdit decoy;
        const auto prepared=PasteReadbackProtocol::request("recovery-run",3,1,"prepare");
        const auto reset=PasteReadbackProtocol::request("recovery-run",3,2,"reset-round");
        for (int invalid=0;invalid<9;++invalid) {
            auto active=prepared;
            auto command=reset;
            if(invalid==3) command=PasteReadbackProtocol::request("stale-run",3,2,"reset-round");
            if(invalid==4) command=PasteReadbackProtocol::request("recovery-run",2,2,"reset-round");
            if(invalid==5) command=PasteReadbackProtocol::request("recovery-run",4,2,"reset-round");
            if(invalid==6) command.remove("pasteRequestId");
            if(invalid==7) active={};
            if(invalid==8) {
                active=PasteReadbackProtocol::request("recovery-run",0,1,"arm");
                command=PasteReadbackProtocol::request("recovery-run",0,2,"reset-round");
            }
            const auto unchanged=active;
            editor.setPlainText("keep-target"); decoy.setPlainText("keep-decoy");
            QVERIFY(!ReceiverRoundControl::prepareEditors(command,invalid!=0,invalid!=1,invalid==2,active,editor,decoy));
            QCOMPARE(editor.toPlainText(),QStringLiteral("keep-target"));
            QCOMPARE(decoy.toPlainText(),QStringLiteral("keep-decoy"));
            QCOMPARE(active,unchanged);
        }
    }
    void recoveryRestoreRegrantsEachReset() {
        ControlledPasteEditor editor;
        QTextEdit decoy;
        QJsonObject active=PasteReadbackProtocol::request("restore-run",1,1,"prepare");
        const auto original=active;
        const auto reset=PasteReadbackProtocol::request("restore-run",1,2,"reset-round");
        for (int scenario=0;scenario<3;++scenario) {
            editor.setPlainText("previous-target"); decoy.setPlainText("previous-decoy");
            // A prior grant back to the parent invalidated the receiver's lease.
            quint32 grantedProcess=0;
            bool receiverForeground=false;
            QStringList calls;
            const auto failure=ReceiverForegroundRestore::restorePanel(4242,ReceiverForegroundRestore::Source::Panel,
                [&](quint32 process) { calls.append("grant"); grantedProcess=process; return true; },
                [&](const QString &action) {
                    calls.append(action);
                    if(action=="grant") return receiverForeground;
                    const bool accepted=ReceiverRoundControl::prepareEditors(reset,true,true,false,active,editor,decoy);
                    receiverForeground=accepted && grantedProcess==4242;
                    return accepted;
                },
                [&]() { calls.append("receiver-foreground"); return receiverForeground; },
                [&]() { calls.append("activate-panel"); },
                [&]() { calls.append("panel-foreground"); return true; });
            QVERIFY2(failure.isEmpty(),qPrintable(failure));
            QCOMPARE(calls,QStringList({"grant","reset-round","receiver-foreground","grant","activate-panel","panel-foreground"}));
            QCOMPARE(active,original);
            QVERIFY(editor.toPlainText().isEmpty());
            QVERIFY(decoy.toPlainText().isEmpty());
        }
    }
    void recoveryResetReplyRequiresExactIdentityAndObservedEmptyEditors() {
        const auto req=PasteReadbackProtocol::request("restore-run",1,8,"reset-round");
        auto reply=PasteReadbackProtocol::identity(req);
        reply.insert("commandAccepted",true); reply.insert("handshakeComplete",true);
        reply.insert("clipboardLockHeld",false); reply.insert("targetText",""); reply.insert("decoyText","");
        reply.insert("activeRound",PasteReadbackProtocol::request("restore-run",1,2,"prepare"));
        QVERIFY(ReceiverForegroundRestore::resetVerified(req,reply,true));
        QVERIFY(!PasteReadbackProtocol::readbackVerified(req,reply,QString(),true));
        QVERIFY(!ReceiverForegroundRestore::resetVerified(req,reply,false));
        for(const auto key : {"runId","round","requestId","id","action","pasteRequestId",
                              "commandAccepted","handshakeComplete","clipboardLockHeld","targetText","decoyText","activeRound"}) {
            auto missing=reply; missing.remove(key);
            QVERIFY2(!ReceiverForegroundRestore::resetVerified(req,missing,true),key);
        }
        for(const auto key : {"targetText","decoyText"}) {
            auto dirty=reply; dirty.insert(key,"unexpected");
            QVERIFY2(!ReceiverForegroundRestore::resetVerified(req,dirty,true),key);
        }
        for(const auto key : {"commandAccepted","handshakeComplete","clipboardLockHeld"}) {
            auto invalid=reply; invalid.insert(key,key==QStringLiteral("clipboardLockHeld"));
            QVERIFY2(!ReceiverForegroundRestore::resetVerified(req,invalid,true),key);
        }
        for(const auto key : {"runId","round","pasteRequestId"}) {
            auto stale=reply; auto active=stale.value("activeRound").toObject(); active.remove(key);
            stale.insert("activeRound",active);
            QVERIFY2(!ReceiverForegroundRestore::resetVerified(req,stale,true),key);
        }
        const auto read=PasteReadbackProtocol::request("restore-run",1,9,"read");
        auto readReply=reply;
        for(const auto &key : PasteReadbackProtocol::identity(read).keys()) readReply.insert(key,read.value(key));
        QVERIFY(!ReceiverForegroundRestore::resetVerified(read,readReply,true));
    }
    void recoveryRestoreFromReceiverNeedsNoParentGrant() {
        // Covers both receiver target (short recovery) and receiver decoy (cancel).
        for(const auto &window : {QStringLiteral("target"),QStringLiteral("decoy")}) {
            QString foreground=window;
            QStringList commands;
            bool activated=false;
            int grants=0;
            const auto failure=ReceiverForegroundRestore::restorePanel(4242,ReceiverForegroundRestore::Source::Receiver,
                [&](quint32) { ++grants; return false; },
                [&](const QString &action) { commands.append(action); foreground="target"; return true; },
                [&]() { return foreground=="target"; },
                [&]() { activated=true; foreground="panel"; },
                [&]() { return foreground=="panel"; });
            QVERIFY2(failure.isEmpty(),qPrintable(failure));
            QCOMPARE(grants,0);
            QCOMPARE(commands,QStringList({"reset-round","grant"}));
            QVERIFY(activated);
        }
    }
    void recoveryRestoreStopsAtFailedBoundary_data() {
        QTest::addColumn<quint32>("process");
        QTest::addColumn<bool>("externalForeground");
        QTest::addColumn<QString>("failedBoundary");
        QTest::addColumn<QStringList>("expectedCalls");
        QTest::newRow("grant-refused") << quint32(4242) << false << QString("grant-receiver") << QStringList({"grant-receiver"});
        QTest::newRow("reset-refused") << quint32(4242) << false << QString("reset-round") << QStringList({"grant-receiver","reset-round"});
        QTest::newRow("reset-accepted-without-foreground") << quint32(4242) << false << QString("receiver-foreground")
            << QStringList({"grant-receiver","reset-round","receiver-foreground"});
        QTest::newRow("parent-grant-refused") << quint32(4242) << false << QString("grant-parent")
            << QStringList({"grant-receiver","reset-round","receiver-foreground","grant-parent"});
        QTest::newRow("panel-not-foreground") << quint32(4242) << false << QString("panel-foreground")
            << QStringList({"grant-receiver","reset-round","receiver-foreground","grant-parent","activate-panel","panel-foreground"});
        QTest::newRow("external-window") << quint32(4242) << true << QString("unexpected-foreground") << QStringList();
        QTest::newRow("zero-process") << quint32(0) << false << QString("receiver-process") << QStringList();
        QTest::newRow("no-broad-grant") << quint32(0xffffffffu) << false << QString("receiver-process") << QStringList();
    }
    void recoveryRestoreStopsAtFailedBoundary() {
        QFETCH(quint32,process);
        QFETCH(bool,externalForeground);
        QFETCH(QString,failedBoundary);
        QFETCH(QStringList,expectedCalls);
        QStringList calls;
        const auto source=externalForeground ? ReceiverForegroundRestore::Source::Other : ReceiverForegroundRestore::Source::Panel;
        const auto failure=ReceiverForegroundRestore::restorePanel(process,source,
            [&](quint32 actual) { calls.append("grant-receiver"); return actual==4242 && failedBoundary!="grant-receiver"; },
            [&](const QString &action) {
                const QString stage=action=="grant" ? QString("grant-parent") : action;
                calls.append(stage); return stage!=failedBoundary;
            },
            [&]() { calls.append("receiver-foreground"); return failedBoundary!="receiver-foreground"; },
            [&]() { calls.append("activate-panel"); },
            [&]() { calls.append("panel-foreground"); return false; });
        QCOMPARE(failure,failedBoundary);
        QCOMPARE(calls,expectedCalls);
    }
    void staleOrMalformedResponseCannotPass() {
        const auto req=PasteReadbackProtocol::request("run-a",3,12,"read");
        auto response=req;
        response.insert("activeRound",PasteReadbackProtocol::request("run-a",3,9,"prepare"));
        response.insert("commandAccepted",true); response.insert("targetText","round-three"); response.insert("decoyText","");
        QVERIFY(PasteReadbackProtocol::readbackVerified(req,response,"round-three",true));
        for(const auto key : {"runId","round","requestId","id","action","pasteRequestId"}) {
            auto stale=response;
            stale.insert(key,key==QStringLiteral("round") || key==QStringLiteral("requestId") || key==QStringLiteral("id")
                ? QJsonValue(1) : QJsonValue("old"));
            QVERIFY2(!PasteReadbackProtocol::readbackVerified(req,stale,"round-three",true),key);
        }
        auto stale=response; auto active=stale.value("activeRound").toObject(); active.insert("round",2);
        stale.insert("activeRound",active);
        QVERIFY(!PasteReadbackProtocol::readbackVerified(req,stale,"round-three",true));
        for(const auto key : {"targetText","decoyText","activeRound","commandAccepted"}) {
            auto incomplete=response; incomplete.remove(key);
            QVERIFY2(!PasteReadbackProtocol::readbackVerified(req,incomplete,"round-three",true),key);
        }
    }
    void enqueueWithoutExactConsumptionCannotPass() {
        const auto req=PasteReadbackProtocol::request("run-a",3,12,"read");
        auto response=req;
        response.insert("activeRound",PasteReadbackProtocol::request("run-a",3,9,"prepare"));
        response.insert("commandAccepted",true); response.insert("controllerResult","Sent"); response.insert("decoyText","");
        for(const auto &actual : {QString(),QStringLiteral("round-two"),QStringLiteral("round-three\n")}) {
            response.insert("targetText",actual);
            QVERIFY(!PasteReadbackProtocol::readbackVerified(req,response,"round-three",true));
        }
        response.insert("targetText","round-three"); response.insert("decoyText","unexpected");
        QVERIFY(!PasteReadbackProtocol::readbackVerified(req,response,"round-three",true));
    }
    void missingDecoyIsNotObservedEmpty() {
        QVERIFY(!PasteReadbackProtocol::decoyEmptyObserved({}));
        QVERIFY(!PasteReadbackProtocol::decoyEmptyObserved({{"decoyText",QJsonValue::Null}}));
        QVERIFY(!PasteReadbackProtocol::decoyEmptyObserved({{"decoyText",true}}));
        QVERIFY(!PasteReadbackProtocol::decoyEmptyObserved({{"decoyText","unexpected"}}));
        QVERIFY(PasteReadbackProtocol::decoyEmptyObserved({{"decoyText",""}}));
    }
    void receiverExitCannotUseCachedReadback() {
        auto cached=request("read");
        QVERIFY(!cached.isEmpty());
        const auto req=lastRequest;
        // An otherwise valid cached reply must fail solely because IPC exited.
        cached.insert("activeRound",req);
        QVERIFY(PasteReadbackProtocol::readbackVerified(req,cached,QString(),true));
        receiver.kill(); QVERIFY(receiver.waitForFinished(3000));
        QVERIFY(QTest::qWaitFor([&](){return socket->state()!=QLocalSocket::ConnectedState;},1000));
        QVERIFY(!PasteReadbackProtocol::readbackVerified(req,cached,QString(),socket->state()==QLocalSocket::ConnectedState));
    }
    void editorPreservesKeysAndRecordsConsumption() {
        class Editor : public ControlledPasteEditor { public: using ControlledPasteEditor::insertFromMimeData; } editor;
        const auto identity=PasteReadbackProtocol::request("editor-run",2,7,"prepare");
        editor.prepare(identity);
        QTest::keyClick(&editor,Qt::Key_A);
        QCOMPARE(editor.toPlainText(),QStringLiteral("a"));
        QCOMPARE(editor.inputEvents().size(),3);
        QMimeData mime; mime.setText("-synthetic-consumed");
        editor.insertFromMimeData(&mime);
        QCOMPARE(editor.toPlainText(),QStringLiteral("a-synthetic-consumed"));
        QStringList phases;
        for(const auto &value : editor.trace.events) {
            const auto event=value.toObject(); phases.append(event.value("phase").toString());
            const auto details=event.value("details").toObject();
            QCOMPARE(details.value("runId"),identity.value("runId"));
            QCOMPARE(details.value("requestId"),identity.value("requestId"));
            QCOMPARE(details.value("round"),identity.value("round"));
            QVERIFY(details.value("summary").toObject().contains("sha256"));
            QVERIFY(details.value("clipboard").toObject().contains("owner"));
        }
        QVERIFY(phases.indexOf("mime-consume-before")<phases.lastIndexOf("text-changed"));
        QVERIFY(phases.lastIndexOf("text-changed")<phases.indexOf("mime-consume-after"));
        for(int i=0;i<60;++i) QTest::keyClick(&editor,Qt::Key_A);
        QCOMPARE(editor.trace.events.size(),128);
        QVERIFY(editor.trace.dropped>0);
        QVERIFY(editor.toPlainText().endsWith(QString(60,'a')));
    }
    void boundedJournalPreservesEvidenceOnSave() {
        PasteFocusDiagnostics::Journal journal(2);
        for(int i=0;i<4;++i) journal.append("stage",{{"round",i}});
        QCOMPARE(journal.events.size(),2); QCOMPARE(journal.dropped,2);
        const QString work=QCoreApplication::applicationDirPath()+"/p01c-work";
        QVERIFY(QDir().mkpath(work));
        QTemporaryDir dir(work+"/journal-XXXXXX"); QVERIFY(dir.isValid()); dir.setAutoRemove(false);
        const QString path=dir.filePath("bounded-diagnostics.json");
        QVERIFY(journal.save(path,{{"failedRound",3}}));
        QFile file(path); QVERIFY(file.open(QIODevice::ReadOnly));
        const auto saved=QJsonDocument::fromJson(file.readAll()).object();
        QCOMPARE(saved.value("failedRound"),QJsonValue(3));
        QCOMPARE(saved.value("events").toArray().size(),2);
        QCOMPARE(saved.value("ioThroughPreviousSave").toObject().value("dropped"),QJsonValue(2));
        QCOMPARE(journal.stats().value("completedSaves"),QJsonValue(1));
        QVERIFY(journal.stats().value("lastWriteMicros").toString().toLongLong()>=0);
    }
    void cleanup() {
        if(socket && socket->state()==QLocalSocket::ConnectedState) request("quit");
        if(receiver.state()!=QProcess::NotRunning && !receiver.waitForFinished(3000)) {
            receiver.kill(); receiver.waitForFinished(3000);
        }
        socket.reset(); server.close(); pending.clear(); messages.clear();
    }
};
QTEST_MAIN(ReceiverHandshakeTests)
#include "receiver_handshake_tests.moc"
