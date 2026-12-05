// input: Synthetic saved MIME, independent profile processes and an in-memory publisher.
// output: Exact disk roundtrip, restart/idempotency, invalid bundle and offscreen UI contracts.
// pos: Optional folder-sharing tests, before normal desktop host initialization.
// update: Keep tests/sharing/README.md and the P18a verification report in sync.
#include "FolderShareContracts.h"
#include "app/ClipboardApplication.h"
#include "app/ClipboardBoardSession.h"
#include "app/FolderShareService.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardMonitor.h"
#include "utils/RuntimeProfile.h"
#include "widget/FolderShareDialog.h"
#include <QApplication>
#include <QBuffer>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QSaveFile>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelHost.h"
#include <QQuickWindow>
#endif
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
const QString customFormat = QStringLiteral("application/x-mpaste-p18-contract");

class QuietMonitor final : public ClipboardMonitor {
public:
    void primeCurrentClipboard() override {}
    void disconnectMonitor() override {}
    void connectMonitor() override {}
    void setSelfPasteGuardFromMimeData(const QMimeData *) override {}
};

#ifdef Q_OS_WIN
class MemoryPublisher final : public ClipboardPasteController::PublicationBackend {
public:
    quint32 sequence = 1;
    std::unique_ptr<QMimeData> payload;
    bool enabled() const override { return true; }
    bool ownsClipboard() const override { return bool(payload); }
    WId foreground() const override { return WId(111); }
    WindowsPasteSession::Target identify(WId window) const override {
        return {quintptr(window), 71U, 8U};
    }
    quint32 clipboardSequence() const override { return sequence; }
    bool escapePressed() const override { return false; }
    bool publish(QMimeData *data) override {
        payload.reset(data);
        ++sequence;
        return true;
    }
};

std::unique_ptr<MemoryPublisher> makePublisher(MemoryPublisher **observer) {
    auto backend = std::make_unique<MemoryPublisher>();
    *observer = backend.get();
    return backend;
}
#endif

struct Host {
    ClipboardBoardSession history{QStringLiteral("sharing-contract-history")};
    ClipboardBoardSession target{QStringLiteral("sharing-contract-target")};
#ifdef Q_OS_WIN
    MemoryPublisher *publisher = nullptr;
#endif
    ClipboardApplication application;

    Host() : application({{"history", &history}, {"target", &target}},
        &history, &target, std::make_unique<QuietMonitor>(), nullptr
#ifdef Q_OS_WIN
        , makePublisher(&publisher)
#endif
        ) {
        history.setRetainAfterHistoryExpiry(true);
        target.setRetainAfterHistoryExpiry(true);
        application.setCapturePaused(true);
        history.loadFromSaveDirDeferred();
        target.loadFromSaveDirDeferred();
    }

    bool ready() const {
        return QTest::qWaitFor([&] {
            return history.service()->isIndexReady() && target.service()->isIndexReady();
        }, 10000);
    }
};

bool isolated() {
    return RuntimeProfile::isTest() && !RuntimeProfile::isInteractive()
        && !RuntimeProfile::systemClipboardEnabled()
        && !RuntimeProfile::desktopIntegrationEnabled()
        && QGuiApplication::platformName() == QStringLiteral("offscreen");
}

QString newId() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QMap<QString, QByteArray> fixtureMime(bool rich) {
    const QByteArray text = rich ? QStringLiteral("P18 快照契约 Ω\nsecond line").toUtf8()
                                 : QByteArrayLiteral("P18 text snapshot\nsecond line");
    QMap<QString, QByteArray> formats{
        {QStringLiteral("text/plain"), text},
        {QStringLiteral("text/plain;charset=utf-8"), text}};
    if (rich) {
        formats.insert(customFormat, QByteArray::fromHex("503138000102ff807f0d0a"));
        const QByteArray page = QStringLiteral(
            "<html><body><!--StartFragment--><p><b>P18 快照契约 Ω</b></p>"
            "<p>second line</p><!--EndFragment--></body></html>").toUtf8();
        const auto header = [](qsizetype start, qsizetype end,
                               qsizetype fragmentStart, qsizetype fragmentEnd) {
            return QByteArray("Version:1.0\r\nStartHTML:")
                + QByteArray::number(start).rightJustified(10, '0')
                + "\r\nEndHTML:" + QByteArray::number(end).rightJustified(10, '0')
                + "\r\nStartFragment:" + QByteArray::number(fragmentStart).rightJustified(10, '0')
                + "\r\nEndFragment:" + QByteArray::number(fragmentEnd).rightJustified(10, '0') + "\r\n";
        };
        const qsizetype start = header(0, 0, 0, 0).size();
        formats.insert(QStringLiteral("text/html"), header(start, start + page.size(),
            start + page.indexOf("<!--StartFragment-->") + QByteArray("<!--StartFragment-->").size(),
            start + page.indexOf("<!--EndFragment-->")) + page + "\r\nP18 synthetic trailer\r\n");
    }
    return formats;
}

ClipboardItem fixtureItem(bool rich) {
    const auto formats = fixtureMime(rich);
    QMimeData mime;
    for (auto it = formats.cbegin(); it != formats.cend(); ++it) mime.setData(it.key(), it.value());
    ClipboardItem item(QPixmap(), &mime);
    // Seed legacy raw HTML after the normal capture constructor has cleaned it.
    if (rich) item.setMimeFormat(QStringLiteral("text/html"), formats.value(QStringLiteral("text/html")));
    item.setName(newId());
    item.setAlias(QStringLiteral("P18 synthetic alias"));
    item.setTitle(QStringLiteral("P18 synthetic title"));
    item.setSourceApp(QStringLiteral("P18 synthetic source"));
    item.setPinned(true);
    item.setTime(QDateTime::fromString(QStringLiteral("2024-01-02T03:04:05Z"), Qt::ISODate));
    return item;
}

QByteArray fileBytes(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeBytes(const QString &path, const QByteArray &bytes) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

QByteArray utf16Bytes(const QString &text, bool littleEndian) {
    QByteArray bytes = QByteArray::fromHex(littleEndian ? "fffe" : "feff");
    for (const QChar character : text) {
        const ushort code = character.unicode();
        const char low = char(code & 0xff);
        const char high = char(code >> 8);
        bytes.append(littleEndian ? low : high);
        bytes.append(littleEndian ? high : low);
    }
    return bytes;
}

bool cloneBundleWithMime(const QString &exchange, const QString &templateId,
                         const QString &id, const QMap<QString, QByteArray> &mime) {
    QJsonParseError error;
    const QJsonDocument original = QJsonDocument::fromJson(fileBytes(
        QDir(exchange).filePath(templateId + "/manifest.json")), &error);
    if (error.error != QJsonParseError::NoError || !original.isObject()) return false;
    QJsonObject manifest = original.object();
    if (manifest.value("id").toString() != templateId
        || manifest.value("schema").toString() != QStringLiteral("mpaste.folder-share")) return false;
    QByteArray payload;
    QJsonArray formats;
    for (auto it = mime.cbegin(); it != mime.cend(); ++it) {
        formats.append(QJsonObject{{QStringLiteral("name"), it.key()},
            {QStringLiteral("offset"), payload.size()}, {QStringLiteral("length"), it.value().size()}});
        payload.append(it.value());
    }
    manifest.insert(QStringLiteral("id"), id);
    manifest.insert(QStringLiteral("type"), int(RichText));
    manifest.insert(QStringLiteral("formats"), formats);
    manifest.insert(QStringLiteral("payloadBytes"), payload.size());
    manifest.insert(QStringLiteral("payloadSha256"), QString::fromLatin1(
        QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex()));
    const QString directory = QDir(exchange).filePath(id);
    return !QFileInfo::exists(directory) && QDir().mkpath(directory)
        && writeBytes(QDir(directory).filePath("payload.bin"), payload)
        && writeBytes(QDir(directory).filePath("manifest.json"), QJsonDocument(manifest).toJson());
}

bool seed(ClipboardBoardSession &board, const ClipboardItem &item) {
    QString error;
    if (!board.service()->saveItemChecked(item, false, &error)) return false;
    return board.appendLoaded(board.service()->loadItemLight(board.service()->filePathForItem(item)));
}

bool rawMimeMatches(ClipboardBoardSession &board, const QString &id,
                    const QMap<QString, QByteArray> &expected) {
    const QString path = board.service()->filePathForName(id);
    ClipboardItem item = board.service()->loadItemLight(path);
    if (item.getName() != id || !LocalSaver::loadMimeSection(
            path, item.mimeDataFileOffset(), item, false, true)) return false;
    const QMimeData *mime = item.getMimeData();
    QMap<QString, QByteArray> actual;
    if (mime) for (const QString &format : mime->formats()) actual.insert(format, mime->data(format));
    return actual == expected;
}

bool rawMatches(ClipboardBoardSession &board, const QString &id, bool rich) {
    return rawMimeMatches(board, id, fixtureMime(rich));
}

bool idle(FolderShareService *service) {
    return QTest::qWaitFor([&] { return !service->state().value("busy").toBool(); }, 10000);
}

bool listed(FolderShareService *service, const QString &id) {
    for (const QVariant &row : service->available()) {
        if (row.toMap().value("id").toString() == id) return true;
    }
    return false;
}

bool importRejected(FolderShareService *service, const QString &id, const QString &board) {
    service->requestImport(id, board);
    return idle(service) && !service->state().value("error").toString().isEmpty();
}

#ifdef Q_OS_WIN
bool copyItem(Host &host, QObject *context, const QString &boardId, const QString &id) {
    host.publisher->payload.reset();
    const auto copied = std::make_shared<bool>(false);
    if (!host.application.requestItemClipboard(boardId, id, false, 0, context,
                                               [copied] { *copied = true; })) return false;
    if (!QTest::qWaitFor([&] { return *copied; }, 10000) || !host.publisher->payload) {
        host.application.cancelPublication();
        return false;
    }
    return true;
}

bool copyMatches(Host &host, QObject *context, const QString &boardId,
                 const QString &id, bool rich) {
    if (!copyItem(host, context, boardId, id)) return false;
    const auto expected = fixtureMime(rich);
    const QMimeData *mime = host.publisher->payload.get();
    if (mime->data(QStringLiteral("text/plain")) != expected.value(QStringLiteral("text/plain"))
        || mime->data(customFormat) != expected.value(customFormat)) return false;
    if (rich && mime->html() != cleanClipboardHtml(QString::fromUtf8(
            expected.value(QStringLiteral("text/html"))))) return false;
    return true;
}
#endif

class OwnedPeer final : public QProcess {
public:
    ~OwnedPeer() override {
        if (state() != QProcess::NotRunning) {
            kill();
            waitForFinished(3000);
        }
    }
};

QJsonObject runPeer(const QString &profile, const QString &exchange, const QString &action,
                   const QString &shareId = {}, const QString &localId = {},
                   const QString &sourceId = {}) {
    OwnedPeer peer;
    auto environment = QProcessEnvironment::systemEnvironment();
    const QString resultPath = QDir(profile).filePath(QStringLiteral("artifacts/share-peer-%1.json").arg(action));
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_ACTION"), action);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_EXCHANGE"), exchange);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_SHARE_ID"), shareId);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_LOCAL_ID"), localId);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_SOURCE_ID"), sourceId);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_RESULT"), resultPath);
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
    environment.insert(QStringLiteral("QT_QUICK_BACKEND"), QStringLiteral("software"));
    peer.setProcessEnvironment(environment);
    peer.setProgram(QCoreApplication::applicationFilePath());
    peer.setArguments({QStringLiteral("--test-profile"), profile, QStringLiteral("--sharing-contract-peer")});
#ifdef Q_OS_WIN
    peer.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *arguments) {
        arguments->flags |= CREATE_NO_WINDOW;
    });
#endif
    peer.start();
    if (!peer.waitForStarted(5000)
        || !QTest::qWaitFor([&] { return peer.state() == QProcess::NotRunning; }, 30000)
        || peer.exitStatus() != QProcess::NormalExit || peer.exitCode() != 0) {
        qWarning().noquote() << "Sharing peer failed:" << action << peer.readAllStandardError().left(4000);
        return {};
    }
    return QJsonDocument::fromJson(fileBytes(resultPath)).object();
}

int execute(QObject *tests, const QString &name) {
    const QString artifacts = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts"));
    if (!QDir().mkpath(artifacts)) return 2;
    QByteArray output = (QDir(artifacts).filePath(name + QStringLiteral(".txt"))
                         + QStringLiteral(",txt")).toLocal8Bit();
    QByteArray program = name.toLocal8Bit();
    char option[] = "-o";
    char *arguments[] = {program.data(), option, output.data()};
    return QTest::qExec(tests, 3, arguments);
}
}

class FolderShareContractPeer final : public QObject {
    Q_OBJECT
private slots:
    void profileOperation() {
        QVERIFY(isolated());
        const QString action = qEnvironmentVariable("MPASTE_SHARE_PEER_ACTION");
        const QString exchange = qEnvironmentVariable("MPASTE_SHARE_PEER_EXCHANGE");
        const QString resultPath = qEnvironmentVariable("MPASTE_SHARE_PEER_RESULT");
        QVERIFY(action == "publish" || action == "import" || action == "restart");
        QCOMPARE(QFileInfo(resultPath).absolutePath(),
                 QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts")));
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QVERIFY(service);
        QString error;
        if (action == "restart") QCOMPARE(service->folder(), exchange);
        QVERIFY2(service->configureFolder(exchange, &error), qPrintable(error));
        QJsonObject result{{"action", action}, {"instanceId", RuntimeProfile::instanceId()}};
        if (action == "publish") {
            const ClipboardItem source = fixtureItem(true);
            QCOMPARE(source.getContentType(), RichText);
            QVERIFY(seed(host.history, source));
            QVERIFY(rawMatches(host.history, source.getName(), true));
            const QString sourcePath = host.history.service()->filePathForItem(source);
            const QByteArray original = fileBytes(sourcePath);
            QVERIFY(service->requestPublish("history", source.getName()));
            QVERIFY(idle(service));
            QVERIFY2(service->state().value("error").toString().isEmpty(),
                     qPrintable(service->state().value("error").toString()));
            const QString shareId = service->state().value("shareId").toString();
            QVERIFY(!QUuid(shareId).isNull());
            QVERIFY(QFileInfo::exists(QDir(exchange).filePath(shareId + "/manifest.json")));
            QCOMPARE(fileBytes(sourcePath), original);
            result.insert("shareId", shareId);
            result.insert("sourceItemId", source.getName());
        } else {
            const QString shareId = qEnvironmentVariable("MPASTE_SHARE_PEER_SHARE_ID");
            const QString expectedLocalId = qEnvironmentVariable("MPASTE_SHARE_PEER_LOCAL_ID");
            if (action == "restart") {
                QVERIFY(!expectedLocalId.isEmpty());
                QVERIFY(rawMatches(host.history, expectedLocalId, true));
                QCOMPARE(host.history.service()->totalItemCount(), 1);
            } else {
                QCOMPARE(host.history.service()->totalItemCount(), 0);
            }
            QVERIFY(service->requestRefresh());
            QVERIFY(idle(service));
            QVERIFY(listed(service, shareId));
            QVERIFY(service->requestImport(shareId, "history"));
            QVERIFY(idle(service));
            QVERIFY2(service->state().value("error").toString().isEmpty(),
                     qPrintable(service->state().value("error").toString()));
            const QString id = service->state().value("importedItemId").toString();
            QVERIFY(!QUuid(id).isNull());
            QVERIFY(id != qEnvironmentVariable("MPASTE_SHARE_PEER_SOURCE_ID"));
            if (action == "restart") QCOMPARE(id, expectedLocalId);
            QVERIFY(rawMatches(host.history, id, true));
            const ClipboardItem imported = host.application.resolveItem("history", id);
            QCOMPARE(imported.getName(), id);
            QVERIFY(!imported.isPinned());
            QVERIFY(imported.getTime().secsTo(QDateTime::currentDateTime()) >= -5);
            QVERIFY(imported.getTime().secsTo(QDateTime::currentDateTime()) < 120);
            QCOMPARE(host.history.service()->filteredItemCount(RichText, QStringLiteral("p18"), {}), 1);
#ifdef Q_OS_WIN
            QVERIFY(!host.publisher->payload);
            QVERIFY(copyMatches(host, this, "history", id, true));
#endif
            const QString path = host.history.service()->filePathForName(id);
            const QByteArray saved = fileBytes(path);
            QVERIFY(service->requestImport(shareId, "history"));
            QVERIFY(idle(service));
            QVERIFY2(service->state().value("error").toString().isEmpty(),
                     qPrintable(service->state().value("error").toString()));
            QCOMPARE(service->state().value("importedItemId").toString(), id);
            QCOMPARE(host.history.service()->totalItemCount(), 1);
            QCOMPARE(fileBytes(path), saved);
            result.insert("shareId", shareId);
            result.insert("localItemId", id);
            result.insert("rawMimeVerified", true);
#ifdef Q_OS_WIN
            result.insert("memoryCopyVerified", true);
#endif
        }
#ifdef Q_OS_WIN
        if (action == "publish") QVERIFY(!host.publisher->payload);
#endif
        QVERIFY(writeBytes(resultPath, QJsonDocument(result).toJson()));
    }
};

class FolderShareContracts final : public QObject {
    Q_OBJECT
private slots:
    void independentProfilesRoundtripAndRestart() {
        QVERIFY(isolated());
        const QString root = QDir(RuntimeProfile::rootDir()).filePath(
            QStringLiteral("artifacts/sharing-profiles-") + newId());
        const QString profileA = QDir(root).filePath(QStringLiteral("A"));
        const QString profileB = QDir(root).filePath(QStringLiteral("B"));
        const QString exchange = QDir(root).filePath(QStringLiteral("exchange"));
        QVERIFY(QDir().mkpath(exchange));
        const QJsonObject published = runPeer(profileA, exchange, "publish");
        QVERIFY2(!published.isEmpty(), "Publisher peer failed; inspect its isolated artifacts");
        const QString shareId = published.value("shareId").toString();
        const QString sourceId = published.value("sourceItemId").toString();
        const QJsonObject imported = runPeer(profileB, exchange, "import", shareId, {}, sourceId);
        QVERIFY2(!imported.isEmpty(), "Import peer failed; inspect its isolated artifacts");
        QVERIFY(published.value("instanceId") != imported.value("instanceId"));
        QVERIFY(imported.value("rawMimeVerified").toBool());
        const QString localId = imported.value("localItemId").toString();
        const QJsonObject restarted = runPeer(profileB, exchange, "restart", shareId, localId, sourceId);
        QVERIFY2(!restarted.isEmpty(), "Restart peer failed; inspect its isolated artifacts");
        QCOMPARE(restarted.value("instanceId"), imported.value("instanceId"));
        QCOMPARE(restarted.value("localItemId").toString(), localId);
        QVERIFY(restarted.value("rawMimeVerified").toBool());
#ifdef Q_OS_WIN
        QVERIFY(imported.value("memoryCopyVerified").toBool());
        QVERIFY(restarted.value("memoryCopyVerified").toBool());
#endif
    }

    void textCopyIdempotencyAndInvalidPackages() {
        QVERIFY(isolated());
        // Destroy services and their owned workers before removing their exchange directory.
        QTemporaryDir exchange(QDir(RuntimeProfile::rootDir()).filePath("artifacts/sharing-invalid-XXXXXX"));
        QVERIFY(exchange.isValid());
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QVERIFY(service);
        QVERIFY(service->configureFolder({}));
        QVERIFY(!service->requestPublish("history", "missing"));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QString error;
        QVERIFY(!service->configureFolder(RuntimeProfile::dataDir(), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY2(service->configureFolder(exchange.path(), &error), qPrintable(error));
        const ClipboardItem source = fixtureItem(false);
        QVERIFY(seed(host.history, source));
        QVERIFY(service->requestPublish("history", source.getName()));
        QVERIFY(idle(service));
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        const QString shareId = service->state().value("shareId").toString();
        QVERIFY(!QUuid(shareId).isNull());
        QVERIFY(service->requestImport(shareId, "target"));
        QVERIFY(idle(service));
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        const QString localId = service->state().value("importedItemId").toString();
        QVERIFY(!localId.isEmpty() && localId != source.getName());
        QVERIFY(rawMatches(host.target, localId, false));
#ifdef Q_OS_WIN
        QVERIFY(!host.publisher->payload);
        QVERIFY(copyMatches(host, this, "target", localId, false));
#endif
        QVERIFY2(host.target.updateItemText(localId, QStringLiteral("P18 recipient edit"), &error),
                 qPrintable(error));
        const QString importedPath = host.target.service()->filePathForName(localId);
        const QByteArray editedBytes = fileBytes(importedPath);
        const int targetCount = host.target.service()->totalItemCount();
        QVERIFY(service->requestImport(shareId, "target"));
        QVERIFY(idle(service));
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        QCOMPARE(service->state().value("importedItemId").toString(), localId);
        QCOMPARE(host.target.service()->totalItemCount(), targetCount);
        QCOMPARE(fileBytes(importedPath), editedBytes);

        const int historyCount = host.history.service()->totalItemCount();
        const QString halfId = newId();
        QVERIFY(QDir(exchange.path()).mkpath(halfId));
        QVERIFY(writeBytes(QDir(exchange.path()).filePath(halfId + "/payload.bin"), "half"));
        QVERIFY(service->requestRefresh());
        QVERIFY(idle(service));
        QVERIFY(listed(service, shareId));
        QVERIFY(!listed(service, halfId));
        QVERIFY(importRejected(service, halfId, "history"));
        QVERIFY(importRejected(service, QStringLiteral("../") + shareId, "history"));
        const QString payloadPath = QDir(exchange.path()).filePath(shareId + "/payload.bin");
        QByteArray damaged = fileBytes(payloadPath);
        QVERIFY(!damaged.isEmpty());
        damaged[0] = char(damaged.at(0) ^ 0x7f);
        QVERIFY(writeBytes(payloadPath, damaged));
        QVERIFY(importRejected(service, shareId, "history"));
        QCOMPARE(host.history.service()->totalItemCount(), historyCount);
        QCOMPARE(host.target.service()->totalItemCount(), targetCount);
        QCOMPARE(fileBytes(importedPath), editedBytes);

        QImage pixels(2, 3, QImage::Format_ARGB32);
        pixels.fill(QColor(255, 0, 255, 127));
        pixels.setPixelColor(1, 2, QColor(200, 41, 9, 255));
        QByteArray png;
        QBuffer pngBuffer(&png);
        QVERIFY(pngBuffer.open(QIODevice::WriteOnly));
        QVERIFY(pixels.save(&pngBuffer, "PNG"));
        pngBuffer.close();
        const QMap<QString, QByteArray> imageFormats{
            {QStringLiteral("image/png"), png},
            {customFormat, QByteArrayLiteral("P18 image custom bytes")}};
        ClipboardItem imageSource;
        auto *imageMime = new QMimeData;
        for (auto it = imageFormats.cbegin(); it != imageFormats.cend(); ++it)
            imageMime->setData(it.key(), it.value());
        imageSource.setMimeData(imageMime);
        imageSource.setName(newId());
        imageSource.setTime(QDateTime::currentDateTime());
        QCOMPARE(imageSource.getContentType(), Image);
        QVERIFY(seed(host.history, imageSource));
        QVERIFY(rawMimeMatches(host.history, imageSource.getName(), imageFormats));
        QVERIFY(service->requestPublish("history", imageSource.getName()));
        QVERIFY(idle(service));
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        const QString imageShareId = service->state().value("shareId").toString();
        QVERIFY(!QUuid(imageShareId).isNull());
#ifdef Q_OS_WIN
        host.publisher->payload.reset();
#endif
        QVERIFY(service->requestImport(imageShareId, "target"));
        QVERIFY(idle(service));
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        const QString imageLocalId = service->state().value("importedItemId").toString();
        QVERIFY(!imageLocalId.isEmpty() && imageLocalId != imageSource.getName());
        QVERIFY(rawMimeMatches(host.target, imageLocalId, imageFormats));
#ifdef Q_OS_WIN
        QVERIFY(!host.publisher->payload);
        QVERIFY(copyItem(host, this, "target", imageLocalId));
        QCOMPARE(host.publisher->payload->data(customFormat), imageFormats.value(customFormat));
        const QImage copiedImage = qvariant_cast<QImage>(host.publisher->payload->imageData());
        QCOMPARE(copiedImage.convertToFormat(QImage::Format_ARGB32), pixels);
#endif

        QVERIFY(service->requestRefresh());
        service->cancel();
        QVERIFY(idle(service));
        QTest::qWait(40);
        QVERIFY(!service->state().value("busy").toBool());
        QVERIFY(service->configureFolder({}));
    }

    void encodedHtmlLocalReferences_data() {
        QTest::addColumn<QString>("mimeFormat");
        QTest::addColumn<QByteArray>("content");
        QTest::addColumn<bool>("reject");
        const QString htmlFormat = QStringLiteral("text/html");
        const QString absolute = QStringLiteral(
            "<html><body><p>P18 shared note</p>"
            "<a href=\"file:///C:/P18/local.txt\">local file</a></body></html>");
        QTest::newRow("utf16le-bom-absolute") << htmlFormat << utf16Bytes(absolute, true) << true;
        QTest::newRow("utf16be-bom-absolute") << htmlFormat << utf16Bytes(absolute, false) << true;
        QTest::newRow("utf8-relative") << htmlFormat << QByteArrayLiteral(
            "<html><body><a href=\"file:relative.txt\">local file</a></body></html>") << true;
        QTest::newRow("utf8-numeric-entity") << htmlFormat << QByteArrayLiteral(
            "<html><body><a href=\"&#102;&#105;&#108;&#101;&#58;relative.txt\">"
            "local file</a></body></html>") << true;
        QTest::newRow("utf16le-declared-text-relative")
            << QStringLiteral("text/plain;charset=\"UTF-16LE\"")
            << utf16Bytes(QStringLiteral("file:relative.txt"), true).mid(2) << true;
        QTest::newRow("utf16le-bom-safe") << htmlFormat << utf16Bytes(QStringLiteral(
            "<html><head><meta charset=\"utf-16\"></head><body>"
            "<p>P18 shared note</p><b>safe Ω 中文</b></body></html>"), true) << false;
    }

    void encodedHtmlLocalReferences() {
        QFETCH(QString, mimeFormat);
        QFETCH(QByteArray, content);
        QFETCH(bool, reject);
        QVERIFY(isolated());
        QTemporaryDir exchange(QDir(RuntimeProfile::rootDir()).filePath("artifacts/sharing-encoded-XXXXXX"));
        QVERIFY(exchange.isValid());
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QVERIFY(service);
        QString error;
        QVERIFY2(service->configureFolder(exchange.path(), &error), qPrintable(error));

        const ClipboardItem baseline = fixtureItem(true);
        QVERIFY(seed(host.history, baseline));
        QVERIFY(service->requestPublish("history", baseline.getName()));
        QVERIFY(idle(service));
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        const QString templateId = service->state().value("shareId").toString();
        QVERIFY(!QUuid(templateId).isNull());

        QMap<QString, QByteArray> formats{
            {QStringLiteral("text/plain"), QByteArrayLiteral("P18 shared note")},
            {QStringLiteral("text/html"), QByteArrayLiteral("<p>P18 shared note</p>")},
            {customFormat, QByteArray::fromHex("50313800ff80")}};
        formats.insert(mimeFormat, content);
        ClipboardItem source;
        for (auto it = formats.cbegin(); it != formats.cend(); ++it)
            source.setMimeFormat(it.key(), it.value());
        source.setName(newId());
        source.setTime(QDateTime::currentDateTime());
        QCOMPARE(source.getContentType(), RichText);
        QVERIFY(seed(host.history, source));
        QVERIFY(rawMimeMatches(host.history, source.getName(), formats));
        const QString sourcePath = host.history.service()->filePathForName(source.getName());
        const QByteArray sourceBytes = fileBytes(sourcePath);
        QVERIFY(!sourceBytes.isEmpty());
        const int historyCount = host.history.service()->totalItemCount();
        const int targetCount = host.target.service()->totalItemCount();
        const QString fileReferenceError = QCoreApplication::translate(
            "FolderShareBundle", "Local file references cannot be shared as snapshots.");

        QVERIFY(service->requestPublish("history", source.getName()));
        QVERIFY(idle(service));
        const QString shareId = service->state().value("shareId").toString();
        QVERIFY(!QUuid(shareId).isNull());
        if (reject) {
            QCOMPARE(service->state().value("error").toString(), fileReferenceError);
            QVERIFY(!QFileInfo::exists(QDir(exchange.path()).filePath(shareId + "/manifest.json")));
        } else {
            QVERIFY2(service->state().value("error").toString().isEmpty(),
                     qPrintable(service->state().value("error").toString()));
            QVERIFY(service->requestImport(shareId, "target"));
            QVERIFY(idle(service));
            QVERIFY2(service->state().value("error").toString().isEmpty(),
                     qPrintable(service->state().value("error").toString()));
            const QString importedId = service->state().value("importedItemId").toString();
            QVERIFY(!importedId.isEmpty() && importedId != source.getName());
            QVERIFY(rawMimeMatches(host.target, importedId, formats));
        }

        // Rebuild a valid manifest so external file references reach content validation.
        const QString externalId = newId();
        QVERIFY(cloneBundleWithMime(exchange.path(), templateId, externalId, formats));
        QVERIFY(service->requestImport(externalId, "target"));
        QVERIFY(idle(service));
        if (reject) {
            QCOMPARE(service->state().value("error").toString(), fileReferenceError);
            QCOMPARE(host.target.service()->totalItemCount(), targetCount);
        } else {
            QVERIFY2(service->state().value("error").toString().isEmpty(),
                     qPrintable(service->state().value("error").toString()));
            const QString importedId = service->state().value("importedItemId").toString();
            QVERIFY(!importedId.isEmpty() && importedId != source.getName());
            QVERIFY(rawMimeMatches(host.target, importedId, formats));
            QCOMPARE(host.target.service()->totalItemCount(), targetCount + 2);
        }
        QCOMPARE(host.history.service()->totalItemCount(), historyCount);
        QCOMPARE(fileBytes(sourcePath), sourceBytes);
        QVERIFY(rawMimeMatches(host.history, source.getName(), formats));
#ifdef Q_OS_WIN
        QVERIFY(!host.publisher->payload);
#endif
        QVERIFY(service->configureFolder({}));
    }

    void offscreenDialogAndQuickMenuEntry() {
        QVERIFY(isolated());
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QVERIFY(service);
        QVERIFY(service->configureFolder({}));
        const QMap<QString, QString> titles{{"history", QStringLiteral("History")},
                                            {"target", QStringLiteral("Recipient")}};
        FolderShareDialog dialog(service, titles);
        QCOMPARE(dialog.objectName(), QStringLiteral("folderShareDialog"));
        QVERIFY(dialog.findChild<QLineEdit *>("shareFolderPath"));
        QVERIFY(dialog.findChild<QPushButton *>("applyShareFolderButton"));
        auto *publish = dialog.findChild<QPushButton *>("publishSnapshotButton");
        QVERIFY(publish && !publish->isEnabled());
        QVERIFY(dialog.findChild<QListWidget *>("availableSnapshots"));
        QVERIFY(dialog.findChild<QPushButton *>("refreshSnapshotsButton"));
        QVERIFY(dialog.findChild<QPushButton *>("importSnapshotButton"));
        auto *target = dialog.findChild<QComboBox *>("shareTargetBoard");
        QVERIFY(target && target->count() == 2);
        auto *status = dialog.findChild<QLabel *>("shareStatus");
        QVERIFY(status && status->textFormat() == Qt::PlainText);
        auto *notice = dialog.findChild<QLabel *>("shareNotice");
        QVERIFY(notice && notice->textFormat() == Qt::PlainText);
#ifdef MPASTE_ENABLE_QUICK_UI
        const ClipboardItem source = fixtureItem(true);
        QVERIFY(seed(host.history, source));
        QTemporaryDir metadata;
        QuickPanelHost hostView(&host.application, nullptr, metadata.filePath("pinboards.json"));
        QString error;
        QVERIFY2(hostView.initialize(&error), qPrintable(error));
        hostView.selectBoard("history");
        hostView.showPanel();
        auto *menu = hostView.window()->findChild<QObject *>("itemContextMenu");
        auto *action = hostView.window()->findChild<QObject *>("shareItemSnapshotMenuItem");
        QVERIFY(menu && action);
        QVERIFY(menu->setProperty("sourceBoardId", QStringLiteral("history")));
        QVERIFY(menu->setProperty("itemId", source.getName()));
        QVERIFY(menu->setProperty("contentType", int(RichText)));
        const QVariantMap selected{{"boardId", QStringLiteral("history")}, {"itemId", source.getName()}};
        QVERIFY(menu->setProperty("itemIds", QVariantList{selected}));
        QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
        QTRY_VERIFY(action->property("visible").toBool());
        QVERIFY(menu->setProperty("contentType", int(File)));
        QVERIFY(!action->property("visible").toBool());
        QVERIFY(menu->setProperty("contentType", int(RichText)));
        QVERIFY(menu->setProperty("itemIds", QVariantList{selected, selected}));
        QVERIFY(!action->property("visible").toBool());
        QVERIFY(menu->setProperty("itemIds", QVariantList{selected}));
        QTRY_VERIFY(action->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(action, "triggered", Qt::DirectConnection));
        QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
        QPointer<QWidget> opened;
        QTRY_VERIFY(([&] {
            for (QWidget *window : QApplication::topLevelWidgets()) {
                if (window->objectName() == "folderShareDialog" && window->isVisible()) {
                    opened = window;
                    return true;
                }
            }
            return false;
        })());
        const auto closeOpened = qScopeGuard([&] { if (opened) opened->close(); });
        QVERIFY(!service->state().value("busy").toBool());
        QVERIFY(service->state().value("shareId").toString().isEmpty());
        hostView.hidePanel();
#endif
    }
};

int runFolderShareContracts() {
    if (!isolated()) return 2;
    FolderShareContracts tests;
    return execute(&tests, QStringLiteral("sharing-contracts"));
}

int runFolderShareContractPeer() {
    if (!isolated()) return 2;
    FolderShareContractPeer tests;
    return execute(&tests, QStringLiteral("sharing-peer-contracts"));
}

#include "FolderShareContracts.moc"
