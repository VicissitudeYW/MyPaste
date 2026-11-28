// input: Offscreen receiver process and a private local socket; no system input.
// output: Handshake protocol regressions, including command-only bypass rejection.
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

class ReceiverHandshakeTests : public QObject {
    Q_OBJECT
    QLocalServer server;
    QProcess receiver;
    std::unique_ptr<QLocalSocket> socket;
    QByteArray pending;
    QList<QJsonObject> messages;
    int sequence=0;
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
        socket->write(QJsonDocument(QJsonObject{{"id",id},{"action",action},{"process",process},
            {"nonce",QStringLiteral("contract-handshake-nonce")}}).toJson(QJsonDocument::Compact)+'\n');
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
    void cleanup() {
        if(socket) request("quit");
        if(receiver.state()!=QProcess::NotRunning && !receiver.waitForFinished(3000)) {
            receiver.kill(); receiver.waitForFinished(3000);
        }
        socket.reset(); server.close(); pending.clear(); messages.clear();
    }
};
QTEST_GUILESS_MAIN(ReceiverHandshakeTests)
#include "receiver_handshake_tests.moc"
