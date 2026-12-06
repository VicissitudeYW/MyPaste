// input: Synthetic profiles, the real local MCP service and independent stdio bridge process.
// output: Focused MCP contracts and a fresh-profile Unicode host for official SDK verification.
// pos: Optional MCP tests, with no desktop integration or system clipboard permission.
// update: Keep tests/mcp/README.md and P16 verification in sync.
#include "LocalMcpContracts.h"
#include "app/ClipboardApplication.h"
#include "app/ClipboardBoardSession.h"
#include "app/LocalMcpService.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardMonitor.h"
#include "utils/LocalMcpCredentialStore.h"
#include "utils/RuntimeProfile.h"
#include "widget/LocalMcpSettingsDialog.h"
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLineEdit>
#include <QListWidget>
#include <QLocalSocket>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStringEncoder>
#include <QTimer>
#include <QtTest>
#include <cstdio>

namespace {
const QString historyCategory = QStringLiteral("mcp-contract-history");
const QString allowedBoard = QStringLiteral("mcp-visible-board");

struct Host {
    ClipboardBoardSession history{historyCategory};
    ClipboardBoardSession other{QStringLiteral("mcp-contract-other")};
    ClipboardApplication application{{{allowedBoard, &history}, {QStringLiteral("other"), &other}},
                                      &history, &other, std::make_unique<ClipboardMonitor>()};
    Host() {
        history.setRetainAfterHistoryExpiry(true);
        other.setRetainAfterHistoryExpiry(true);
        application.setCapturePaused(true);
    }
};

QJsonObject rpc(int id, const QString &method, QJsonObject params = {}) {
    params.insert(QStringLiteral("_meta"), QJsonObject{
        {QStringLiteral("io.modelcontextprotocol/protocolVersion"), QStringLiteral("2026-07-28")},
        {QStringLiteral("io.modelcontextprotocol/clientInfo"), QJsonObject{{"name", "MyPasteContractHarness"}, {"version", "1"}}},
        {QStringLiteral("io.modelcontextprotocol/clientCapabilities"), QJsonObject{}}});
    return {{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}};
}

QJsonObject tool(int id, const QString &name, const QJsonObject &arguments) {
    return rpc(id, QStringLiteral("tools/call"), {{"name", name}, {"arguments", arguments}});
}

QJsonObject exchange(QProcess &bridge, const QJsonObject &request) {
    const QByteArray bytes = QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n';
    if (bridge.write(bytes) != bytes.size()) return {};
    QElapsedTimer elapsed;
    elapsed.start();
    while (!bridge.canReadLine() && bridge.state() != QProcess::NotRunning && elapsed.elapsed() < 6000)
        QTest::qWait(10);
    const QByteArray line = bridge.readLine(1048578);
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(line, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) return {};
    const QJsonObject response = document.object();
    if (response.value("jsonrpc") != "2.0" || response.value("id") != request.value("id")) return {};
    return response;
}

void startBridge(QProcess &bridge, const QString &clientId) {
    QString binary = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("MPasteMcpBridge"));
#ifdef Q_OS_WIN
    binary += QStringLiteral(".exe");
#endif
    bridge.setProgram(binary);
    bridge.setArguments({QStringLiteral("--client"), clientId,
                         QStringLiteral("--test-profile"), RuntimeProfile::rootDir()});
    bridge.setProcessChannelMode(QProcess::SeparateChannels);
    bridge.start();
}

bool finishProcess(QProcess &process) {
    process.closeWriteChannel();
    QElapsedTimer elapsed;
    elapsed.start();
    while (process.state() != QProcess::NotRunning && elapsed.elapsed() < 2000) QTest::qWait(10);
    const bool exited = process.state() == QProcess::NotRunning;
    if (!exited) {
        process.kill();
        process.waitForFinished(1000);
    }
    return exited;
}

QJsonObject structured(const QJsonObject &response) {
    return response.value("result").toObject().value("structuredContent").toObject();
}

bool rejected(const QJsonObject &response) {
    return response.contains("error") || response.value("result").toObject().value("isError").toBool();
}

ClipboardItem textItem(const QString &name, const QString &text) {
    QMimeData mime;
    mime.setData(QStringLiteral("application/x-mcp-synthetic"), QByteArray(1024 * 1024, 'x'));
    mime.setText(text);
    mime.setData(QStringLiteral("text/plain;charset=utf-8"), text.toUtf8());
    ClipboardItem item(QPixmap(), &mime);
    item.setName(name);
    item.setAlias(QStringLiteral("Original Alias"));
    return item;
}

QJsonObject clientRecord(const QString &id) {
    QJsonObject document;
    if (!LocalMcpCredentialStore::load(&document)) return {};
    for (const QJsonValue &value : document.value("clients").toArray())
        if (value.toObject().value("id").toString() == id) return value.toObject();
    return {};
}

QByteArray envelope(const QJsonObject &client, const QJsonObject &request) {
    return QJsonDocument(QJsonObject{{"clientId", client.value("id")},
        {"secret", client.value("secret")}, {"rpc", request}}).toJson(QJsonDocument::Compact) + '\n';
}
}

class LocalMcpContracts final : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        QVERIFY(!QFileInfo::exists(LocalMcpCredentialStore::storagePath()));
        Host host;
        QVERIFY(!host.application.localMcpService()->isEnabled());
        QVERIFY(!host.application.localMcpService()->isListening());
        QVERIFY(host.application.localMcpService()->clients().isEmpty());
        QVERIFY(!QFileInfo::exists(LocalMcpCredentialStore::storagePath()));
    }

    void bridgeRoundtripGrantUiAndRestart() {
        auto resetGrants = qScopeGuard([] {
            QJsonObject document;
            if (LocalMcpCredentialStore::load(&document)) {
                document.insert("enabled", false);
                document.insert("clients", QJsonArray{});
                LocalMcpCredentialStore::save(document);
            }
        });
        QString clientId;
        QString itemPath;
        const QString itemId = QStringLiteral("roundtrip-item");
        const QString original = QStringLiteral("中文😀 ") + QString(1800, QLatin1Char('a'))
            + QStringLiteral(" NeedleBeyondPreviewTail");
        const QString encodedItemId = QStringLiteral("utf16be-item");
        const QString encodedQuery = QStringLiteral("中文😀NeedleAcrossChunk");
        const QString encodedText = QString(32765, QLatin1Char('a')) + encodedQuery;
        {
            Host host;
            host.history.service()->saveItemQuiet(textItem(itemId, original));
            QMimeData encodedMime;
            QStringEncoder encoder(QStringEncoder::Utf16BE);
            const QByteArray encodedBytes = encoder.encode(encodedText);
            QVERIFY(!encodedBytes.startsWith(QByteArray::fromHex("feff")));
            encodedMime.setData(QStringLiteral("text/plain;charset=utf-16be"), encodedBytes);
            ClipboardItem encodedItem(QPixmap(), &encodedMime);
            encodedItem.setName(encodedItemId);
            host.history.service()->saveItemQuiet(encodedItem);
            itemPath = host.history.service()->filePathForName(itemId);
            host.history.loadFromSaveDirDeferred();
            host.other.loadFromSaveDirDeferred();
            QTRY_VERIFY(host.history.service()->isIndexReady());
            QTRY_VERIFY(host.other.service()->isIndexReady());
            host.history.model()->clear();
            QCOMPARE(host.history.model()->rowCount(), 0);
            auto *service = host.application.localMcpService();
            LocalMcpSettingsDialog dialog(service, {{allowedBoard, QStringLiteral("Synthetic History")}});
            auto *label = dialog.findChild<QLineEdit *>(QStringLiteral("mcpClientLabel"));
            auto *tools = dialog.findChild<QListWidget *>(QStringLiteral("mcpTools"));
            auto *boards = dialog.findChild<QListWidget *>(QStringLiteral("mcpBoards"));
            auto *save = dialog.findChild<QPushButton *>(QStringLiteral("mcpSaveGrant"));
            auto *enabled = dialog.findChild<QCheckBox *>(QStringLiteral("mcpEnabled"));
            QVERIFY(label && tools && boards && save && enabled);
            label->setText(QStringLiteral("Synthetic approved client"));
            for (int row = 0; row < tools->count(); ++row) tools->item(row)->setCheckState(Qt::Checked);
            for (int row = 0; row < boards->count(); ++row) {
                if (boards->item(row)->data(Qt::UserRole).toString() == allowedBoard)
                    boards->item(row)->setCheckState(Qt::Checked);
            }
            save->click();
            QCOMPARE(service->clients().size(), 1);
            clientId = service->clients().first().toMap().value("id").toString();
            QVERIFY(!clientId.isEmpty());
            enabled->setChecked(true);
            QVERIFY(service->isListening());
            const QByteArray configuration = QJsonDocument(service->bridgeConfiguration(clientId)).toJson();
            const QString secret = clientRecord(clientId).value("secret").toString();
            QVERIFY(!secret.isEmpty());
            QVERIFY(!configuration.contains(secret.toUtf8()));
            QVERIFY(!configuration.contains("secret"));
            QFile sealed(LocalMcpCredentialStore::storagePath());
            QVERIFY(sealed.open(QIODevice::ReadOnly));
            const QByteArray sealedBytes = sealed.readAll();
            sealed.close();
#ifdef Q_OS_WIN
            QVERIFY(!sealedBytes.contains(secret.toUtf8()));
            QVERIFY(!sealedBytes.contains("Synthetic approved client"));
#endif

            QProcess bridge;
            auto cleanup = qScopeGuard([&] { finishProcess(bridge); });
            startBridge(bridge, clientId);
            QTRY_COMPARE(bridge.state(), QProcess::Running);
            const QJsonObject discovery = exchange(bridge, rpc(1, "server/discover")).value("result").toObject();
            QCOMPARE(discovery.value("resultType").toString(), QStringLiteral("complete"));
            QVERIFY(discovery.value("supportedVersions").toArray().contains("2026-07-28"));
            QCOMPARE(discovery.value("cacheScope").toString(), QStringLiteral("private"));
            const auto listed = exchange(bridge, rpc(2, "tools/list")).value("result").toObject();
            QCOMPARE(listed.value("tools").toArray().size(), 3);
            QCOMPARE(listed.value("ttlMs").toInt(-1), 0);
            QString discoveredBoard;
            for (const QJsonValue &value : listed.value("tools").toArray()) {
                const QJsonArray boardIds = value.toObject().value("inputSchema").toObject()
                    .value("properties").toObject().value("boardId").toObject().value("enum").toArray();
                QCOMPARE(boardIds, QJsonArray{allowedBoard});
                discoveredBoard = boardIds.first().toString();
            }
            const auto found = structured(exchange(bridge, tool(3, "search_items",
                {{"boardId", discoveredBoard}, {"query", "NeedleBeyondPreviewTail"}, {"limit", 1}})));
            QCOMPARE(found.value("items").toArray().size(), 1);
            QCOMPARE(found.value("items").toArray().first().toObject().value("itemId").toString(), itemId);
            QCOMPARE(found.value("items").toArray().first().toObject().value("alias").toString(), QStringLiteral("Original Alias"));
            QCOMPARE(host.history.model()->rowCount(), 0);
            const auto limited = structured(exchange(bridge, tool(4, "get_item_text",
                {{"boardId", discoveredBoard}, {"itemId", itemId}, {"maxBytes", 7}})));
            const QString limitedText = limited.value("text").toString();
            QVERIFY(limited.value("truncated").toBool());
            QVERIFY(!limitedText.isEmpty());
            QVERIFY(limitedText.toUtf8().size() <= 7);
            QVERIFY(original.startsWith(limitedText));
            QCOMPARE(limited.value("sourcePayloadBytes").toInteger(), qint64(original.toUtf8().size()));
            const auto full = structured(exchange(bridge, tool(5, "get_item_text",
                {{"boardId", discoveredBoard}, {"itemId", itemId}})));
            QCOMPARE(full.value("text").toString(), original);
            QVERIFY(!full.value("truncated").toBool());
            const auto renamed = structured(exchange(bridge, tool(6, "rename_item",
                {{"boardId", discoveredBoard}, {"itemId", itemId}, {"alias", "Renamed by MCP"}})));
            QCOMPARE(renamed.value("alias").toString(), QStringLiteral("Renamed by MCP"));
            QCOMPARE(LocalSaver().loadFromFileLight(itemPath).getAlias(), QStringLiteral("Renamed by MCP"));
            const auto encodedFound = structured(exchange(bridge, tool(9, "search_items",
                {{"boardId", discoveredBoard}, {"query", encodedQuery}})));
            QCOMPARE(encodedFound.value("items").toArray().size(), 1);
            QCOMPARE(encodedFound.value("items").toArray().first().toObject().value("itemId").toString(), encodedItemId);
            const auto encodedRead = structured(exchange(bridge, tool(10, "get_item_text",
                {{"boardId", discoveredBoard}, {"itemId", encodedItemId}})));
            QCOMPARE(encodedRead.value("text").toString(), encodedText);
            QCOMPARE(encodedRead.value("sourcePayloadBytes").toInteger(), qint64(encodedBytes.size()));
            QVERIFY(finishProcess(bridge));
            QCOMPARE(bridge.exitCode(), 0);
            QVERIFY(bridge.readAllStandardOutput().isEmpty());
        }

        QProcess restarted;
        auto stopHost = qScopeGuard([&] {
            restarted.kill();
            restarted.waitForFinished(1000);
        });
        restarted.start(QCoreApplication::applicationFilePath(),
            {QStringLiteral("--test-profile"), RuntimeProfile::rootDir(), QStringLiteral("--mcp-contract-host")});
        QTRY_COMPARE(restarted.state(), QProcess::Running);
        QTRY_VERIFY(restarted.canReadLine());
        QCOMPARE(restarted.readLine().trimmed(), QByteArray("mcp-contract-host-ready"));
        QProcess bridge;
        auto cleanup = qScopeGuard([&] { finishProcess(bridge); });
        startBridge(bridge, clientId);
        QTRY_COMPARE(bridge.state(), QProcess::Running);
        const auto afterRestart = structured(exchange(bridge, tool(7, "search_items",
            {{"boardId", allowedBoard}, {"query", "Renamed by MCP"}})));
        QCOMPARE(afterRestart.value("items").toArray().size(), 1);
        QCOMPARE(afterRestart.value("items").toArray().first().toObject().value("alias").toString(), QStringLiteral("Renamed by MCP"));
        const auto readBack = structured(exchange(bridge, tool(8, "get_item_text",
            {{"boardId", allowedBoard}, {"itemId", itemId}})));
        QCOMPARE(readBack.value("text").toString(), original);
        QVERIFY(finishProcess(bridge));
        restarted.kill();
        QVERIFY(restarted.waitForFinished(1000));
        stopHost.dismiss();
        QJsonObject document;
        QVERIFY(LocalMcpCredentialStore::load(&document));
        document.insert("enabled", false);
        document.insert("clients", QJsonArray{});
        QVERIFY(LocalMcpCredentialStore::save(document));
    }

    void permissionsBoundsRevocationAndSourceChanges() {
        Host host;
        auto *service = host.application.localMcpService();
        QVERIFY(!service->isEnabled());
        const QString itemId = QStringLiteral("permission-item");
        host.history.service()->saveItemQuiet(textItem(itemId, QStringLiteral("private synthetic body")));
        host.history.loadFromSaveDirDeferred();
        host.other.loadFromSaveDirDeferred();
        QTRY_VERIFY(host.history.service()->isIndexReady());
        QTRY_VERIFY(host.other.service()->isIndexReady());
        QString error;
        const QString id = service->addClient("Reader", {"search_items", "get_item_text"}, {allowedBoard}, &error);
        QVERIFY2(!id.isEmpty(), qPrintable(error));
        QVERIFY(service->setEnabled(true, &error));
        auto disable = qScopeGuard([&] { service->setEnabled(false); });
        QProcess bridge;
        auto cleanup = qScopeGuard([&] { finishProcess(bridge); });
        startBridge(bridge, id);
        QTRY_COMPARE(bridge.state(), QProcess::Running);
        const auto listed = exchange(bridge, rpc(20, "tools/list")).value("result").toObject();
        QCOMPARE(listed.value("tools").toArray().size(), 2);
        QVERIFY(rejected(exchange(bridge, tool(21, "rename_item", {{"boardId", allowedBoard}, {"itemId", itemId}, {"alias", "Denied"}}))));
        QVERIFY(rejected(exchange(bridge, tool(22, "get_item_text", {{"boardId", "other"}, {"itemId", itemId}}))));
        QVERIFY(rejected(exchange(bridge, tool(23, "get_item_text", {{"boardId", allowedBoard}, {"itemId", "../permission-item"}}))));
        QVERIFY(rejected(exchange(bridge, tool(24, "get_item_text", {{"boardId", allowedBoard}, {"itemId", itemId}, {"maxBytes", 65537}}))));
        QVERIFY(rejected(exchange(bridge, tool(25, "search_items", {{"boardId", allowedBoard}, {"limit", 51}}))));
        QVERIFY(rejected(exchange(bridge, tool(26, "search_items", {{"boardId", allowedBoard}, {"unexpected", true}}))));
        auto oldVersion = rpc(27, "ping");
        auto params = oldVersion.value("params").toObject();
        auto meta = params.value("_meta").toObject();
        meta.insert("io.modelcontextprotocol/protocolVersion", "2025-11-25");
        params.insert("_meta", meta);
        oldVersion.insert("params", params);
        QCOMPARE(exchange(bridge, oldVersion).value("error").toObject().value("code").toInt(), -32022);
        auto missingMeta = rpc(28, "tools/list");
        missingMeta.insert("params", QJsonObject{});
        QVERIFY(rejected(exchange(bridge, missingMeta)));

        const auto snapshotClient = clientRecord(id);
        QVERIFY(!snapshotClient.isEmpty());
        QLocalSocket forged;
        forged.connectToServer(LocalMcpCredentialStore::serverName());
        QTRY_COMPARE(forged.state(), QLocalSocket::ConnectedState);
        auto badClient = snapshotClient;
        badClient.insert("secret", QString(44, QLatin1Char('a')));
        forged.write(envelope(badClient, rpc(29, "tools/list")));
        QTRY_COMPARE(forged.state(), QLocalSocket::UnconnectedState);
        QVERIFY(forged.readAll().isEmpty());

        QLocalSocket oversized;
        oversized.connectToServer(LocalMcpCredentialStore::serverName());
        QTRY_COMPARE(oversized.state(), QLocalSocket::ConnectedState);
        oversized.write(QByteArray(1048577, 'x'));
        QTRY_COMPARE(oversized.state(), QLocalSocket::UnconnectedState);
        QVERIFY(oversized.readAll().isEmpty());

        QSignalSpy completed(host.history.service(), &ClipboardBoardService::externalPlainTextFinished);
        const quint64 token = host.history.service()->requestExternalPlainText(itemId, 64);
        QVERIFY(token != 0);
        QVERIFY(host.history.renameItem(itemId, QStringLiteral("Changed during read"), &error));
        QTRY_COMPARE(completed.count(), 1);
        const auto changed = qvariant_cast<ClipboardBoardService::ExternalPlainTextResult>(completed.first().at(1));
        QCOMPARE(changed.status, ClipboardBoardService::ExternalAccessStatus::SourceChanged);
        completed.clear();
        const quint64 cancelled = host.history.service()->requestExternalPlainText(itemId, 64);
        host.history.service()->cancelExternalRequest(cancelled);
        QTest::qWait(60);
        QVERIFY(completed.isEmpty());

        QLocalSocket pending;
        pending.connectToServer(LocalMcpCredentialStore::serverName());
        QTRY_COMPARE(pending.state(), QLocalSocket::ConnectedState);
        pending.write(envelope(snapshotClient, tool(30, "get_item_text", {{"boardId", allowedBoard}, {"itemId", itemId}})));
        pending.flush();
        QVERIFY(service->revokeClient(id, &error));
        QTRY_COMPARE(pending.state(), QLocalSocket::UnconnectedState);
        QVERIFY(pending.readAll().isEmpty());
        QTRY_COMPARE(bridge.state(), QProcess::NotRunning);
        QVERIFY(bridge.readAllStandardOutput().isEmpty());
        QCOMPARE(LocalSaver().loadFromFileLight(host.history.service()->filePathForName(itemId)).getAlias(), QStringLiteral("Changed during read"));
        QVERIFY(service->clients().isEmpty());
        QVERIFY(service->setEnabled(false, &error));
        QVERIFY(!service->isListening());
    }
};

int runLocalMcpContracts() {
    LocalMcpContracts tests;
    const QString directory = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts"));
    QDir().mkpath(directory);
    QByteArray output = (directory + QStringLiteral("/mcp-contracts.txt,txt")).toLocal8Bit();
    char program[] = "mcp-contracts";
    char option[] = "-o";
    char *arguments[] = {program, option, output.data()};
    return QTest::qExec(&tests, 3, arguments);
}

int runLocalMcpContractHost(QApplication &application) {
    Host host;
    bool ready = false;
    const auto reportReady = [&] {
        if (!ready && host.history.service()->isIndexReady() && host.other.service()->isIndexReady()
            && host.application.localMcpService()->isListening()) {
            ready = true;
            std::fputs("mcp-contract-host-ready\n", stdout);
            std::fflush(stdout);
        }
    };
    QObject::connect(host.history.service(), &ClipboardBoardService::indexReady, &application, reportReady);
    QObject::connect(host.other.service(), &ClipboardBoardService::indexReady, &application, reportReady);
    host.history.loadFromSaveDirDeferred();
    host.other.loadFromSaveDirDeferred();
    reportReady();
    QTimer::singleShot(15000, &application, &QCoreApplication::quit);
    return application.exec();
}

int runLocalMcpSdkHost(QApplication &application) {
    if (!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled()
        || RuntimeProfile::isInteractive() || RuntimeProfile::desktopIntegrationEnabled()) {
        qCritical("MCP SDK host requires an isolated profile without desktop integration");
        return 2;
    }

    Host host;
    QObject hostContext;
    auto *service = host.application.localMcpService();
    const QString itemId = QStringLiteral("sdk-unicode-item");
    const QString query = QStringLiteral("官方SDK中文联验😀");
    const QString text = QStringLiteral("MyPaste 合成正文😀\n") + QString(1800, QLatin1Char('a'))
        + QLatin1Char('\n') + query + QStringLiteral("\n完整尾部🚀");
    QString clientId;
    quint64 verificationToken = 0;
    bool seedStarted = false;
    bool saveVerified = false;
    bool ready = false;
    bool failed = false;
    const auto fail = [&](const QString &message) {
        if (failed) return;
        failed = true;
        qCritical().noquote() << message;
        application.exit(2);
    };
    const auto reportReady = [&] {
        if (failed || ready || !saveVerified || clientId.isEmpty()
            || !host.history.service()->isIndexReady() || !host.other.service()->isIndexReady()
            || !service->isListening()) return;
        const QJsonObject bridge = service->bridgeConfiguration(clientId);
        if (bridge.isEmpty()) {
            fail(QStringLiteral("MCP SDK host could not produce its bridge configuration"));
            return;
        }
        const QJsonObject event{{QStringLiteral("event"), QStringLiteral("mcp-sdk-host-ready")},
            {QStringLiteral("bridge"), bridge}, {QStringLiteral("clientId"), clientId},
            {QStringLiteral("boardId"), allowedBoard}, {QStringLiteral("deniedBoardId"), QStringLiteral("other")},
            {QStringLiteral("itemId"), itemId}, {QStringLiteral("text"), text},
            {QStringLiteral("query"), query}, {QStringLiteral("hostPid"), QCoreApplication::applicationPid()}};
        const QByteArray line = QJsonDocument(event).toJson(QJsonDocument::Compact) + '\n';
        if (std::fputs(line.constData(), stdout) == EOF || std::fflush(stdout) != 0) {
            fail(QStringLiteral("MCP SDK host could not write its ready event"));
            return;
        }
        ready = true;
    };
    QObject::connect(service, &LocalMcpService::stateChanged, &hostContext, reportReady);
    QObject::connect(host.history.service(), &ClipboardBoardService::externalPlainTextFinished,
        &hostContext, [&](quint64 token, const ClipboardBoardService::ExternalPlainTextResult &result) {
            if (failed || verificationToken == 0 || token != verificationToken) return;
            verificationToken = 0;
            if (result.status != ClipboardBoardService::ExternalAccessStatus::Ok
                || result.source.meta.name != itemId || result.text != text || result.truncated
                || result.sourcePayloadBytes != text.toUtf8().size()) {
                fail(QStringLiteral("MCP SDK host could not verify the complete saved Unicode text"));
                return;
            }
            saveVerified = true;
            QString error;
            clientId = service->addClient(QStringLiteral("Official Python SDK synthetic reader"),
                {QStringLiteral("search_items"), QStringLiteral("get_item_text")}, {allowedBoard}, &error);
            if (clientId.isEmpty()) {
                fail(QStringLiteral("MCP SDK host could not grant its synthetic reader: ") + error);
                return;
            }
            if (!service->setEnabled(true, &error)) {
                fail(QStringLiteral("MCP SDK host could not enable its local listener: ") + error);
                return;
            }
            reportReady();
        });
    const auto seedWhenIndexed = [&] {
        if (failed || seedStarted || !host.history.service()->isIndexReady()
            || !host.other.service()->isIndexReady()) return;
        seedStarted = true;
        host.history.service()->processPendingItemCheckedAsync(textItem(itemId, text),
            [&](bool success, const ClipboardItem &saved) {
                if (failed) return;
                if (!success || saved.getName() != itemId) {
                    fail(QStringLiteral("MCP SDK host could not save its synthetic item"));
                    return;
                }
                verificationToken = host.history.service()->requestExternalPlainText(itemId, 65536);
                if (verificationToken == 0)
                    fail(QStringLiteral("MCP SDK host could not request its saved text verification"));
            });
    };
    QObject::connect(host.history.service(), &ClipboardBoardService::indexReady, &hostContext, seedWhenIndexed);
    QObject::connect(host.other.service(), &ClipboardBoardService::indexReady, &hostContext, seedWhenIndexed);
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&timeout, &QTimer::timeout, &hostContext, [&] {
        fail(QStringLiteral("MCP SDK host reached its 90 second lifetime limit"));
    });
    timeout.start(90000);
    QTimer::singleShot(0, &hostContext, [&] {
        host.history.loadFromSaveDirDeferred();
        host.other.loadFromSaveDirDeferred();
        seedWhenIndexed();
    });
    return application.exec();
}

#include "LocalMcpContracts.moc"
