// input: Synthetic saved MIME, independent profile processes and an in-memory publisher.
// output: Paired signing/recipient identities, bounded input and isolated trust/restart recovery.
// pos: Optional folder-sharing tests, before normal desktop host initialization.
// update: Keep tests/sharing/README.md and folder-sharing verification reports in sync.
#include "FolderShareContracts.h"
#include "app/ClipboardApplication.h"
#include "app/ClipboardBoardSession.h"
#include "app/FolderShareService.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardMonitor.h"
#include "utils/FolderShareBundle.h"
#include "utils/FolderShareIdentity.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"
#include "widget/ClipboardAppController.h"
#include "widget/FolderShareDialog.h"
#include "widget/MPasteWidget.h"
#include <QApplication>
#include <QBuffer>
#include <QCheckBox>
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
#include <QLockFile>
#include <QPointer>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QSaveFile>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTabWidget>
#include <QUuid>
#include <QtTest>
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelHost.h"
#include <QQuickWindow>
#endif
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincrypt.h>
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

#ifdef Q_OS_WIN
// Synthetic profile fault injection only. Production never exposes decrypted records.
bool recipientRecordPlain(const QByteArray &record, QByteArray *plain) {
    const QByteArray header("MyPaste recipient DPAPI v1\n");
    if (!record.startsWith(header)) return false;
    const QByteArray protectedBytes = record.mid(header.size());
    DATA_BLOB input{DWORD(protectedBytes.size()),
        reinterpret_cast<BYTE *>(const_cast<char *>(protectedBytes.constData()))};
    DATA_BLOB output{};
    if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output)) return false;
    *plain = QByteArray(reinterpret_cast<char *>(output.pbData), output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return true;
}
bool writeRecipientRecord(const QString &path, const QJsonObject &object) {
    QByteArray plain = QJsonDocument(object).toJson(QJsonDocument::Compact);
    const auto wipe = qScopeGuard([&] { plain.fill('\0'); });
    DATA_BLOB input{DWORD(plain.size()), reinterpret_cast<BYTE *>(plain.data())};
    DATA_BLOB output{};
    if (!CryptProtectData(&input, L"MyPaste sharing identity", nullptr, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &output)) return false;
    const QByteArray stored = QByteArray("MyPaste recipient DPAPI v1\n")
        + QByteArray(reinterpret_cast<char *>(output.pbData), output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return writeBytes(path, stored);
}
#endif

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
                   const QString &sourceId = {}, const QString &publicIdentity = {},
                   const QString &confirmedFingerprint = {}) {
    OwnedPeer peer;
    auto environment = QProcessEnvironment::systemEnvironment();
    const QString resultPath = QDir(profile).filePath(QStringLiteral("artifacts/share-peer-%1.json").arg(action));
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_ACTION"), action);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_EXCHANGE"), exchange);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_SHARE_ID"), shareId);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_LOCAL_ID"), localId);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_SOURCE_ID"), sourceId);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_RESULT"), resultPath);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_PUBLIC_IDENTITY"), publicIdentity);
    environment.insert(QStringLiteral("MPASTE_SHARE_PEER_FINGERPRINT"), confirmedFingerprint);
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

QMap<QString, QByteArray> linkedMime(int revision) {
    auto mime = fixtureMime(true);
    if (revision > 0) {
        const QByteArray text = QByteArray("P18 linked revision ") + QByteArray::number(revision) + "\nraw whitespace  ";
        mime.insert(QStringLiteral("text/plain"), text);
        mime.insert(QStringLiteral("text/plain;charset=utf-8"), text);
        mime.insert(QStringLiteral("text/html"), QByteArray("<html><body><p><b>") + text
            + "</b></p></body></html>\r\nP18 exact trailer\r\n");
        mime.insert(customFormat, QByteArray::fromHex("50313800ff80") + QByteArray::number(revision));
    }
    return mime;
}

bool replaceLinkedContent(ClipboardBoardSession &board, const QString &id,
                          const QMap<QString, QByteArray> &mime) {
    QMap<QString, QByteArray> current;
    QString error;
    return board.sharedItemMime(id, &current, &error)
        && board.applySharedUpdate(id, FolderShareBundle::mimeRevision(current), mime, &error);
}

QImage linkedMetadataImage(const QSize &size) {
    QImage image(size, QImage::Format_ARGB32);
    for (int y = 0; y < size.height(); ++y) {
        auto *pixels = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < size.width(); ++x)
            pixels[x] = qRgba((x * 3 + y) % 256, (y * 5 + x) % 256, (x + y * 7) % 256, 255);
    }
    return image;
}

bool setLinkedMetadata(ClipboardBoardSession &board, const QString &id) {
    const QString path = board.service()->filePathForName(id);
    LocalSaver saver;
    ClipboardItem item = saver.loadFromFile(path);
    if (item.getName() != id || !LocalSaver::loadMimeSection(path, item.mimeDataFileOffset(), item, false, true))
        return false;
    item.setAlias(QStringLiteral("P18 latest receiver alias"));
    item.setPinned(true);
    item.setTime(QDateTime::fromString(QStringLiteral("2025-03-04T05:06:07Z"), Qt::ISODate));
    item.setSourceApp(QStringLiteral("P18 receiver local app"));
    item.setTitle(QStringLiteral("P18 receiver local title"));
    item.setUrl(QStringLiteral("https://example.com/local-metadata"));
    item.setIcon(QPixmap::fromImage(linkedMetadataImage(QSize(128, 96))));
    item.setFavicon(QPixmap::fromImage(linkedMetadataImage(QSize(96, 128))));
    QString error;
    if (!board.service()->saveItemChecked(item, true, &error)) return false;
    const int row = board.model()->rowForName(id);
    if (row >= 0) board.model()->updateItem(row, board.service()->loadItemLight(path), true);
    return true;
}

bool linkedMetadataMatches(ClipboardBoardSession &board, const QString &id) {
    LocalSaver saver;
    const ClipboardItem item = saver.loadFromFile(board.service()->filePathForName(id));
    return item.getName() == id && item.isPinned()
        && item.getAlias() == QStringLiteral("P18 latest receiver alias")
        && item.getTime() == QDateTime::fromString(QStringLiteral("2025-03-04T05:06:07Z"), Qt::ISODate)
        && item.getSourceApp() == QStringLiteral("P18 receiver local app")
        && item.getTitle() == QStringLiteral("P18 receiver local title")
        && item.getUrl() == QStringLiteral("https://example.com/local-metadata")
        && item.getIcon().size() == QSize(128, 96)
        && item.getIcon().toImage().convertToFormat(QImage::Format_ARGB32) == linkedMetadataImage(QSize(128, 96))
        && item.getFavicon().size() == QSize(96, 128)
        && item.getFavicon().toImage().convertToFormat(QImage::Format_ARGB32) == linkedMetadataImage(QSize(96, 128));
}

QString sharingLedgerPath() {
    return QDir(QFileInfo(RuntimeProfile::settingsFile()).absolutePath())
        .filePath(QStringLiteral("folder-sharing/imports.json"));
}

QJsonObject sharingLedger() { return QJsonDocument::fromJson(fileBytes(sharingLedgerPath())).object(); }

bool saveSharingLedger(const QJsonObject &ledger) {
    return writeBytes(sharingLedgerPath(), QJsonDocument(ledger).toJson(QJsonDocument::Compact));
}

QJsonObject linkedRelation(FolderShareService *service, const QString &board, const QString &item) {
    for (const QVariant &value : service->relations()) {
        const QVariantMap link = value.toMap();
        if (link.value("board").toString() == board && link.value("item").toString() == item)
            return QJsonObject::fromVariantMap(link);
    }
    return {};
}

QString makeLinkedSuccessor(const QString &exchange, const QString &parent,
                            const QMap<QString, QByteArray> &mime) {
    FolderShareBundle::Snapshot snapshot;
    FolderShareBundle::Prepared prepared;
    QString error;
    if (!FolderShareBundle::read(exchange, parent, &snapshot, &error)) return {};
    snapshot.id = newId();
    snapshot.publisherId = newId();
    snapshot.parentVersionId = parent;
    snapshot.mime = mime;
    if (!FolderShareBundle::prepare(exchange, snapshot, &prepared, &error)
        || !FolderShareBundle::commit(exchange, prepared, &error)) return {};
    return snapshot.id;
}

bool demoteLinkedIntent(const QString &version, const QString &board, const QString &item,
                        const QJsonObject &baseline) {
    QJsonObject ledger = sharingLedger();
    QJsonArray operations = ledger.value("operations").toArray();
    bool found = false;
    for (int index = 0; index < operations.size(); ++index) {
        QJsonObject op = operations.at(index).toObject();
        if (op.value("version").toString() == version && op.value("board").toString() == board
            && op.value("item").toString() == item) {
            op.insert(QStringLiteral("state"), QStringLiteral("pending"));
            operations.replace(index, op);
            found = true;
        }
    }
    if (!found) return false;
    QJsonArray links;
    for (const QJsonValue &value : ledger.value("links").toArray()) {
        const QJsonObject link = value.toObject();
        if (link.value("board").toString() != board || link.value("item").toString() != item) links.append(link);
    }
    if (!baseline.isEmpty()) links.append(baseline);
    ledger.insert(QStringLiteral("links"), links);
    ledger.insert(QStringLiteral("operations"), operations);
    return saveSharingLedger(ledger);
}

bool sharingSucceeded(FolderShareService *service) {
    return idle(service) && service->state().value("error").toString().isEmpty();
}

int execute(QObject *tests, const QString &name) {
    const QString artifacts = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts"));
    if (!QDir().mkpath(artifacts)) return 2;
    QByteArray output = (QDir(artifacts).filePath(name + QStringLiteral(".txt"))
                         + QStringLiteral(",txt")).toLocal8Bit();
    QByteArray program = name.toLocal8Bit();
    QList<QByteArray> arguments{program, QByteArrayLiteral("-o"), output};
    if (name == QStringLiteral("sharing-contracts")) {
        const QByteArray filter = qgetenv("MPASTE_SHARING_CONTRACTS_FILTER");
        for (const QByteArray &function : filter.split(','))
            if (!function.trimmed().isEmpty()) arguments.append(function.trimmed());
    }
    QVector<char *> argv;
    for (QByteArray &argument : arguments) argv.append(argument.data());
    return QTest::qExec(tests, argv.size(), argv.data());
}
}

class FolderShareContractPeer final : public QObject {
    Q_OBJECT
private:
    void recipientOperation() {
#ifdef Q_OS_WIN
        const QString action = qEnvironmentVariable("MPASTE_SHARE_PEER_ACTION");
        const QString resultPath = qEnvironmentVariable("MPASTE_SHARE_PEER_RESULT");
        QCOMPARE(QFileInfo(resultPath).absolutePath(), QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        const QString identityDirectory = FolderShareIdentity::storageDirectory();
        const QString signingPath = QDir(identityDirectory).filePath("state.dat");
        const QString markerPath = QDir(identityDirectory).filePath("public.json");
        if (action == "recipient-damaged-new-signing") {
            const QString profileBefore = MPasteSettings::getInst()->getFolderSharePublisherId();
            QVERIFY(!FolderShareBundle::isUuid(profileBefore));
            QVERIFY(QDir().mkpath(identityDirectory));
            QVERIFY(writeBytes(QDir(identityDirectory).filePath("recipient-state.dat"), "damaged recipient state"));
            QSignalSpy signingChanged(service, &FolderShareService::identityChanged);
            QSignalSpy recipientChanged(service, &FolderShareService::recipientIdentityChanged);
            QVERIFY(!service->createRecipientIdentity());
            QVERIFY(!QFileInfo::exists(signingPath) && !QFileInfo::exists(markerPath));
            QCOMPARE(MPasteSettings::getInst()->getFolderSharePublisherId(), profileBefore);
            QCOMPARE(signingChanged.count(), 0);
            QCOMPARE(recipientChanged.count(), 0);
            QVERIFY(!host.publisher->payload);
            QVERIFY(writeBytes(resultPath, QJsonDocument(QJsonObject{{"rejectedDamage", true}}).toJson()));
            return;
        }
        const bool newSigning = action == "recipient-create-new-signing";
        const bool creating = action == "recipient-create" || newSigning;
        if (creating) {
            const QString profile = qEnvironmentVariable("MPASTE_SHARE_PEER_SOURCE_ID");
            if (!profile.isEmpty()) {
                QVERIFY(FolderShareBundle::isUuid(profile));
                MPasteSettings::getInst()->setFolderSharePublisherId(profile);
                MPasteSettings::getInst()->saveSettings();
            }
            QVERIFY(service->localRecipientIdentity().isEmpty());
            QVERIFY(!QFileInfo::exists(QDir(identityDirectory).filePath("recipient-state.dat")));
            if (!newSigning) QVERIFY(service->createIdentity());
        }
        const QByteArray signingBefore = fileBytes(signingPath);
        const QByteArray markerBefore = fileBytes(markerPath);
        if (newSigning) QVERIFY(signingBefore.isEmpty() && markerBefore.isEmpty());
        else QVERIFY(!signingBefore.isEmpty() && !markerBefore.isEmpty());
        FolderShareDialog dialog(service);
        if (creating) {
            auto *create = dialog.findChild<QPushButton *>("createShareRecipientButton");
            QVERIFY(create && create->isEnabled());
            create->click();
            QVERIFY2(service->state().value("error").toString().isEmpty(), qPrintable(service->state().value("error").toString()));
        } else if (action == "recipient-pair" || action == "recipient-reject-replacement") {
            const QString text = qEnvironmentVariable("MPASTE_SHARE_PEER_PUBLIC_IDENTITY");
            const QString fingerprint = qEnvironmentVariable("MPASTE_SHARE_PEER_FINGERPRINT");
            QVERIFY(!service->pairRecipient(text, QString(64, QLatin1Char('0')), "synthetic recipient"));
            if (action == "recipient-reject-replacement") {
                const QByteArray before = fileBytes(QDir(identityDirectory).filePath("recipient-state.dat"));
                QVERIFY(!service->pairRecipient(text, fingerprint, "synthetic recipient"));
                QCOMPARE(fileBytes(QDir(identityDirectory).filePath("recipient-state.dat")), before);
            } else {
                auto *card = dialog.findChild<QLineEdit *>("pairShareRecipientCard");
                auto *confirmation = dialog.findChild<QLineEdit *>("pairShareRecipientFingerprint");
                auto *label = dialog.findChild<QLineEdit *>("pairShareRecipientLabel");
                auto *pair = dialog.findChild<QPushButton *>("pairShareRecipientButton");
                QVERIFY(card && confirmation && label && pair && pair->isEnabled());
                card->setText(text);
                confirmation->setText(fingerprint);
                label->setText("synthetic recipient");
                pair->click();
                QVERIFY2(service->state().value("error").toString().isEmpty(), qPrintable(service->state().value("error").toString()));
                const QByteArray before = fileBytes(QDir(identityDirectory).filePath("recipient-state.dat"));
                QVERIFY(service->pairRecipient(text, fingerprint, "synthetic recipient"));
                QCOMPARE(fileBytes(QDir(identityDirectory).filePath("recipient-state.dat")), before);
            }
        } else if (action == "recipient-remove") {
            QVERIFY(service->removeRecipient(qEnvironmentVariable("MPASTE_SHARE_PEER_SOURCE_ID")));
        } else QVERIFY(action == "recipient-restart");
        const QVariantMap identity = service->localRecipientIdentity();
        QVERIFY(identity.value("error").toString().isEmpty());
        QVERIFY(!identity.value("publicCard").toString().isEmpty());
        QVariantMap parsed;
        QString error;
        QVERIFY2(FolderShareIdentity::parseRecipientCard(identity.value("publicCard").toString(), &parsed, &error), qPrintable(error));
        QCOMPARE(parsed, identity);
        auto *publicCard = dialog.findChild<QPlainTextEdit *>("shareRecipientCard");
        auto *display = dialog.findChild<QLabel *>("shareRecipientFingerprint");
        QVERIFY(publicCard && publicCard->isReadOnly() && display);
        QCOMPARE(publicCard->toPlainText(), identity.value("publicCard").toString());
        QVERIFY(display->text().contains(identity.value("fingerprint").toString()));
        if (!newSigning) {
            QCOMPARE(fileBytes(signingPath), signingBefore);
            QCOMPARE(fileBytes(markerPath), markerBefore);
        } else {
            QVERIFY(!fileBytes(signingPath).isEmpty() && !fileBytes(markerPath).isEmpty());
            QCOMPARE(MPasteSettings::getInst()->getFolderSharePublisherId(), identity.value("profileId").toString());
        }
        const QVariantList recipients = service->pairedRecipients(&error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QJsonArray recipientResults;
        for (const QVariant &value : recipients) {
            const QVariantMap recipient = value.toMap();
            recipientResults.append(QJsonObject{{"profileId", recipient.value("profileId").toString()},
                {"keyId", recipient.value("keyId").toString()}, {"fingerprint", recipient.value("fingerprint").toString()},
                {"publicCard", recipient.value("publicCard").toString()}, {"label", recipient.value("label").toString()}});
        }
        const QVariantMap signing = service->localIdentity();
        QJsonObject result{{"publicCard", identity.value("publicCard").toString()},
            {"profileId", identity.value("profileId").toString()}, {"keyId", identity.value("keyId").toString()},
            {"fingerprint", identity.value("fingerprint").toString()},
            {"publicIdentity", signing.value("publicIdentity").toString()},
            {"signingFingerprint", signing.value("fingerprint").toString()},
            {"recipients", recipientResults}};
        QVERIFY(!host.publisher->payload);
        QVERIFY(writeBytes(resultPath, QJsonDocument(result).toJson()));
#else
        QFAIL("Recipient identity requires Windows CNG");
#endif
    }
    void authenticatedOperation() {
#ifdef Q_OS_WIN
        const QString action = qEnvironmentVariable("MPASTE_SHARE_PEER_ACTION");
        const QString exchange = qEnvironmentVariable("MPASTE_SHARE_PEER_EXCHANGE");
        const QString share = qEnvironmentVariable("MPASTE_SHARE_PEER_SHARE_ID");
        const QString local = qEnvironmentVariable("MPASTE_SHARE_PEER_LOCAL_ID");
        const QString resultPath = qEnvironmentVariable("MPASTE_SHARE_PEER_RESULT");
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QVERIFY2(service->createIdentity(), qPrintable(service->state().value("error").toString()));
        const QVariantMap identity = service->localIdentity();
        QVERIFY(identity.value("error").toString().isEmpty());
        QVERIFY(!identity.value("publicIdentity").toString().isEmpty());
        const QString pairedText = qEnvironmentVariable("MPASTE_SHARE_PEER_PUBLIC_IDENTITY");
        if (!pairedText.isEmpty()) {
            QVERIFY(!service->pairPublisher(pairedText, QString(64, QLatin1Char('0')), "synthetic peer"));
            QVERIFY2(service->pairPublisher(pairedText, qEnvironmentVariable("MPASTE_SHARE_PEER_FINGERPRINT"),
                                            "synthetic peer"), qPrintable(service->state().value("error").toString()));
        }
        QJsonObject result{{"publicIdentity", identity.value("publicIdentity").toString()},
            {"fingerprint", identity.value("fingerprint").toString()},
            {"publisherId", identity.value("publisherId").toString()}, {"instanceId", RuntimeProfile::instanceId()}};
        QString error;
        if (action != "auth-identity") {
            QVERIFY(service->configureFolder(exchange, &error));
            QString id = local;
            QString version = share;
            if (action == "auth-pending-start" || action == "auth-pending-recover") {
                if (action == "auth-pending-start") {
                    const ClipboardItem source = fixtureItem(true);
                    id = source.getName();
                    QVERIFY(seed(host.history, source));
                    const bool wasSet = qEnvironmentVariableIsSet("MPASTE_SHARE_TEST_STOP_AFTER_INTENT");
                    const QByteArray previous = qgetenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT");
                    const auto restore = qScopeGuard([&] {
                        if (wasSet) qputenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT", previous);
                        else qunsetenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT");
                    });
                    qputenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT", "1");
                    QVERIFY(service->requestPublishLinkedRootAuthenticated("history", id));
                    QVERIFY(idle(service));
                    QVERIFY(!service->state().value("error").toString().isEmpty());
                }
                const QJsonObject intent = sharingLedger().value("operations").toArray().last().toObject();
                QCOMPARE(intent.value("state").toString(), QStringLiteral("pending"));
                QCOMPARE(intent.value("item").toString(), id);
                const QString intendedId = intent.value("version").toString();
                const QByteArray manifest = intent.value("manifestJson").toString().toUtf8();
                QVERIFY(intent.value("authenticated").toBool());
                QVERIFY(!manifest.isEmpty());
                if (action == "auth-pending-start") {
                    QVERIFY(!QFileInfo::exists(QDir(exchange).filePath(intendedId)));
                } else {
                    QCOMPARE(intendedId, share);
                    QVERIFY(service->requestPublishLinkedRootAuthenticated("history", id));
                    QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                    QCOMPARE(service->state().value("shareId").toString(), intendedId);
                    QCOMPARE(fileBytes(QDir(exchange).filePath(intendedId + "/manifest.json")), manifest);
                    FolderShareBundle::Snapshot restored;
                    QVERIFY(FolderShareBundle::read(exchange, intendedId, &restored, &error));
                    QVERIFY(restored.authenticated);
                    QCOMPARE(restored.mime, linkedMime(0));
                    QCOMPARE(restored.signerPublicKey, identity.value("publicKey").toByteArray());
                    const QJsonObject relation = linkedRelation(service, "history", id);
                    QCOMPARE(relation.value("version").toString(), intendedId);
                    QVERIFY(relation.value("authenticated").toBool());
                }
                QVERIFY(rawMimeMatches(host.history, id, linkedMime(0)));
                result.insert("shareId", intendedId);
                result.insert("localItemId", id);
                result.insert("manifestJson", QString::fromUtf8(manifest));
                result.insert("rawMimeVerified", true);
                QVERIFY(!host.publisher->payload);
                QVERIFY(writeBytes(resultPath, QJsonDocument(result).toJson(QJsonDocument::Compact)));
                return;
            }
            if (action == "auth-root") {
                const ClipboardItem source = fixtureItem(true);
                id = source.getName();
                QVERIFY(seed(host.history, source));
                QVERIFY(service->requestPublishAuthenticated("history", id));
                QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                result.insert("independentId", service->state().value("shareId").toString());
                QVERIFY(service->requestPublishLinkedRootAuthenticated("history", id));
                QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                version = service->state().value("shareId").toString();
                QVERIFY(rawMimeMatches(host.history, id, linkedMime(0)));
            } else if (action == "auth-import-publish") {
                const QString independent = qEnvironmentVariable("MPASTE_SHARE_PEER_SOURCE_ID");
                QVERIFY(service->requestImport(independent, "target"));
                QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                QVERIFY(rawMimeMatches(host.target, service->state().value("importedItemId").toString(), linkedMime(0)));
                QVERIFY(service->requestImportAndLink(share, "history"));
                QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                id = service->state().value("importedItemId").toString();
                QVERIFY(rawMimeMatches(host.history, id, linkedMime(0)));
                QVERIFY(setLinkedMetadata(host.history, id));
                QVERIFY(replaceLinkedContent(host.history, id, linkedMime(1)));
                QVERIFY(service->requestPublishUpdate("history", id));
                QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                version = service->state().value("shareId").toString();
            } else {
                QVERIFY(action == "auth-apply" || action == "auth-restart");
                if (action == "auth-apply") QVERIFY(setLinkedMetadata(host.history, id));
                const QByteArray before = fileBytes(host.history.service()->filePathForName(id));
                QVERIFY(service->requestApplyUpdate(share, "history", id));
                QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
                QVERIFY(rawMimeMatches(host.history, id, linkedMime(1)));
                QVERIFY(linkedMetadataMatches(host.history, id));
                if (action == "auth-restart") QCOMPARE(fileBytes(host.history.service()->filePathForName(id)), before);
            }
            QVERIFY(service->requestRefresh());
            QVERIFY(sharingSucceeded(service));
            const QJsonObject relation = linkedRelation(service, "history", id);
            QVERIFY(relation.value("authenticated").toBool());
            QCOMPARE(relation.value("version").toString(), version);
            FolderShareBundle::Snapshot snapshot;
            QVERIFY2(FolderShareBundle::read(exchange, version, &snapshot, &error), qPrintable(error));
            QVERIFY(snapshot.authenticated);
            QCOMPARE(snapshot.mime, linkedMime(action == "auth-root" ? 0 : 1));
            result.insert("shareId", version);
            result.insert("localItemId", id);
            result.insert("signerPublisherId", snapshot.publisherId);
            result.insert("rawMimeVerified", true);
        }
        QVERIFY(!host.publisher->payload);
        QVERIFY(writeBytes(resultPath, QJsonDocument(result).toJson(QJsonDocument::Compact)));
#else
        QFAIL("Authenticated peer requires Windows CNG");
#endif
    }

    void linkedOperation() {
        const QString action = qEnvironmentVariable("MPASTE_SHARE_PEER_ACTION");
        const QString exchange = qEnvironmentVariable("MPASTE_SHARE_PEER_EXCHANGE");
        const QString share = qEnvironmentVariable("MPASTE_SHARE_PEER_SHARE_ID");
        const QString expectedId = qEnvironmentVariable("MPASTE_SHARE_PEER_LOCAL_ID");
        const QString originalId = qEnvironmentVariable("MPASTE_SHARE_PEER_SOURCE_ID");
        const QString resultPath = qEnvironmentVariable("MPASTE_SHARE_PEER_RESULT");
        QCOMPARE(QFileInfo(resultPath).absolutePath(), QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QString error;
        QVERIFY2(service->configureFolder(exchange, &error), qPrintable(error));
        QJsonObject result{{"instanceId", RuntimeProfile::instanceId()}, {"action", action}};
        QString id = expectedId;
        QString version = share;
        if (action == "linked-root") {
            const ClipboardItem source = fixtureItem(true);
            id = source.getName();
            QVERIFY(seed(host.history, source));
            QVERIFY(service->requestPublishLinkedRoot("history", id));
            QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
            version = service->state().value("shareId").toString();
            QVERIFY(rawMatches(host.history, id, true));
            result.insert("sourceItemId", id);
        } else if (action == "linked-import-publish") {
            QCOMPARE(host.history.service()->totalItemCount(), 0);
            QVERIFY(service->requestImportAndLink(share, "history"));
            QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
            id = service->state().value("importedItemId").toString();
            QVERIFY(id != originalId && FolderShareBundle::isUuid(id));
            QVERIFY(rawMatches(host.history, id, true));
            QVERIFY(setLinkedMetadata(host.history, id));
            QVERIFY(replaceLinkedContent(host.history, id, linkedMime(1)));
            QVERIFY(service->requestPublishUpdate("history", id));
            QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
            version = service->state().value("shareId").toString();
            QVERIFY(version != share);
            FolderShareBundle::Snapshot snapshot;
            QVERIFY(FolderShareBundle::read(exchange, version, &snapshot, &error));
            QCOMPARE(snapshot.parentVersionId, share);
            QCOMPARE(snapshot.mime, linkedMime(1));
        } else if (action == "linked-apply") {
            id = originalId;
            QVERIFY(!id.isEmpty());
            QCOMPARE(host.history.service()->totalItemCount(), 1);
            QVERIFY(setLinkedMetadata(host.history, id));
            QVERIFY(service->requestApplyUpdate(share, "history", id));
            QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
            QVERIFY(rawMimeMatches(host.history, id, linkedMime(1)));
            QVERIFY(linkedMetadataMatches(host.history, id));
        } else {
            QVERIFY(action == "linked-restart");
            QVERIFY(!id.isEmpty());
            QVERIFY(rawMimeMatches(host.history, id, linkedMime(1)));
            QVERIFY(linkedMetadataMatches(host.history, id));
            const QString path = host.history.service()->filePathForName(id);
            const QByteArray bytes = fileBytes(path);
            QVERIFY(service->requestApplyUpdate(share, "history", id));
            QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
            QCOMPARE(fileBytes(path), bytes);
        }
        QVERIFY(service->requestRefresh());
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        QCOMPARE(host.history.service()->totalItemCount(), 1);
        const QJsonObject link = linkedRelation(service, "history", id);
        QCOMPARE(link.value("version").toString(), version);
        QVERIFY(FolderShareBundle::isUuid(link.value("lineage").toString()));
        QVERIFY(FolderShareBundle::isUuid(link.value("origin").toString()));
        result.insert("shareId", version);
        result.insert("localItemId", id);
        result.insert("rawMimeVerified", true);
        result.insert("lineage", link.value("lineage"));
        result.insert("origin", link.value("origin"));
#ifdef Q_OS_WIN
        QVERIFY(!host.publisher->payload);
#endif
        QVERIFY(writeBytes(resultPath, QJsonDocument(result).toJson()));
    }
private slots:
    void profileOperation() {
        QVERIFY(isolated());
        const QString action = qEnvironmentVariable("MPASTE_SHARE_PEER_ACTION");
        const QString exchange = qEnvironmentVariable("MPASTE_SHARE_PEER_EXCHANGE");
        const QString resultPath = qEnvironmentVariable("MPASTE_SHARE_PEER_RESULT");
        if (action.startsWith(QStringLiteral("recipient-"))) {
            recipientOperation();
            return;
        }
        if (action.startsWith(QStringLiteral("auth-"))) {
            authenticatedOperation();
            return;
        }
        if (action.startsWith(QStringLiteral("linked-"))) {
            linkedOperation();
            return;
        }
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
    void recipientIdentityPairingAndRestart() {
#ifdef Q_OS_WIN
        QVERIFY(isolated());
        const QString root = QDir(RuntimeProfile::rootDir()).filePath("artifacts/recipient-profiles-" + newId());
        const QString a = QDir(root).filePath("A");
        const QString b = QDir(root).filePath("B");
        const QString replacement = QDir(root).filePath("replacement-B");
        const QJsonObject identityA = runPeer(a, {}, "recipient-create-new-signing");
        const QJsonObject identityB = runPeer(b, {}, "recipient-create");
        QVERIFY(!identityA.isEmpty() && !identityB.isEmpty());
        QVERIFY(identityA.value("keyId") != identityB.value("keyId"));
        QVERIFY(identityA.value("fingerprint") != identityA.value("signingFingerprint"));
        const QJsonObject pairedA = runPeer(a, {}, "recipient-pair", {}, {}, {},
            identityB.value("publicCard").toString(), identityB.value("fingerprint").toString());
        QVERIFY(!pairedA.isEmpty());
        QCOMPARE(pairedA.value("publicCard"), identityA.value("publicCard"));
        QCOMPARE(pairedA.value("recipients").toArray().size(), 1);
        const QJsonObject pairedB = runPeer(b, {}, "recipient-pair", {}, {}, {},
            identityA.value("publicCard").toString(), identityA.value("fingerprint").toString());
        QVERIFY(!pairedB.isEmpty());
        QCOMPARE(pairedB.value("recipients").toArray().size(), 1);
        for (const auto &profile : {qMakePair(a, pairedA), qMakePair(b, pairedB)}) {
            const QJsonObject restarted = runPeer(profile.first, {}, "recipient-restart");
            QVERIFY(!restarted.isEmpty());
            QCOMPARE(restarted, profile.second);
        }
        const QJsonObject replacementB = runPeer(replacement, {}, "recipient-create", {}, {},
            identityB.value("profileId").toString());
        QVERIFY(!replacementB.isEmpty());
        QCOMPARE(replacementB.value("profileId"), identityB.value("profileId"));
        QVERIFY(replacementB.value("keyId") != identityB.value("keyId"));
        const QJsonObject selfRejected = runPeer(b, {}, "recipient-reject-replacement", {}, {}, {},
            replacementB.value("publicCard").toString(), replacementB.value("fingerprint").toString());
        QCOMPARE(selfRejected, pairedB);
        const QJsonObject rejected = runPeer(a, {}, "recipient-reject-replacement", {}, {}, {},
            replacementB.value("publicCard").toString(), replacementB.value("fingerprint").toString());
        QCOMPARE(rejected, pairedA);
        const QJsonObject removed = runPeer(a, {}, "recipient-remove", {}, {}, identityB.value("profileId").toString());
        QVERIFY(!removed.isEmpty());
        QVERIFY(removed.value("recipients").toArray().isEmpty());
        const QJsonObject repaired = runPeer(a, {}, "recipient-pair", {}, {}, {},
            replacementB.value("publicCard").toString(), replacementB.value("fingerprint").toString());
        QVERIFY(!repaired.isEmpty());
        QCOMPARE(repaired.value("recipients").toArray().at(0).toObject().value("keyId"), replacementB.value("keyId"));
#else
        QSKIP("Recipient identity requires Windows CNG");
#endif
    }

    void recipientIdentityRejectsDamageAndPreservesCompatibility() {
#ifdef Q_OS_WIN
        QVERIFY(isolated());
        const QString root = QDir(RuntimeProfile::rootDir()).filePath("artifacts/recipient-boundaries-" + newId());
        const QJsonObject damagedFresh = runPeer(QDir(root).filePath("damaged-fresh"), {}, "recipient-damaged-new-signing");
        QVERIFY(damagedFresh.value("rejectedDamage").toBool());
        const QJsonObject remote = runPeer(QDir(root).filePath("remote"), {}, "recipient-create");
        QVERIFY(!remote.isEmpty());
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QVERIFY(service->createIdentity());
        QVERIFY(service->pairPublisher(remote.value("publicIdentity").toString(),
            remote.value("signingFingerprint").toString(), "existing publisher"));
        const QString directory = FolderShareIdentity::storageDirectory();
        const QString statePath = QDir(directory).filePath("state.dat");
        const QString publicPath = QDir(directory).filePath("public.json");
        const QString recipientPath = QDir(directory).filePath("recipient-state.dat");
        const QString markerPath = QDir(directory).filePath("recipient-public.json");
        const QByteArray signingBefore = fileBytes(statePath);
        const QByteArray publicBefore = fileBytes(publicPath);
        const QVariantList trustBefore = service->trustedPublishers();
        QVERIFY(service->createRecipientIdentity());
        const QVariantMap identity = service->localRecipientIdentity();
        QVERIFY(identity.value("error").toString().isEmpty());
        const QString card = remote.value("publicCard").toString();
        const QString fingerprint = remote.value("fingerprint").toString();
        QString error;
        QVariantMap parsed;
        QVERIFY(FolderShareIdentity::parseRecipientCard(card, &parsed, &error));
        const auto signedLocalCard = [&](const QByteArray &encryptionKey) {
            QJsonObject binding{{"schema", "mpaste.folder-share.recipient"}, {"version", 1},
                {"profileId", identity.value("profileId").toString()},
                {"signingPublicKey", QString::fromLatin1(identity.value("signingPublicKey").toByteArray().toBase64())},
                {"algorithm", "ECDH-P256"}, {"encryptionPublicKey", QString::fromLatin1(encryptionKey.toBase64())}};
            const QByteArray bytes = QJsonDocument(binding).toJson(QJsonDocument::Compact);
            QByteArray signingKey;
            QByteArray signature;
            if (!FolderShareIdentity::sign(identity.value("profileId").toString(),
                    QByteArray("MyPaste recipient binding v1\n") + bytes, &signingKey, &signature, &error)) return QString();
            binding.insert("keyId", FolderShareIdentity::fingerprint(QByteArray("MyPaste recipient key ID v1\n") + bytes));
            binding.insert("fingerprint", FolderShareIdentity::fingerprint(QByteArray("MyPaste recipient fingerprint v1\n") + bytes));
            binding.insert("signature", QString::fromLatin1(signature.toBase64()));
            return QString::fromUtf8(QJsonDocument(binding).toJson(QJsonDocument::Compact));
        };
        QByteArray invalidKey = identity.value("encryptionPublicKey").toByteArray();
        for (int index = 8; index < invalidKey.size(); ++index) invalidKey[index] = '\0';
        const QString invalidPoint = signedLocalCard(invalidKey);
        QVERIFY(!invalidPoint.isEmpty());
        QVERIFY(!FolderShareIdentity::parseRecipientCard(invalidPoint, &parsed, &error));
        const QString replacedLocal = signedLocalCard(QByteArray::fromBase64(
            QJsonDocument::fromJson(card.toUtf8()).object().value("encryptionPublicKey").toString().toLatin1()));
        QVERIFY(FolderShareIdentity::parseRecipientCard(replacedLocal, &parsed, &error));
        const QByteArray beforeSelfRejection = fileBytes(recipientPath);
        QVERIFY(!service->pairRecipient(replacedLocal, parsed.value("fingerprint").toString(), "local replacement"));
        QCOMPARE(fileBytes(recipientPath), beforeSelfRejection);
        QVERIFY(!service->pairRecipient(card, fingerprint.left(63), "remote"));
        const QJsonObject original = QJsonDocument::fromJson(card.toUtf8()).object();
        for (const QString &field : {QStringLiteral("encryptionPublicKey"), QStringLiteral("signingPublicKey"),
                QStringLiteral("profileId"), QStringLiteral("algorithm"), QStringLiteral("signature")}) {
            QJsonObject changed = original;
            if (field == "profileId") changed.insert(field, newId());
            else if (field == "algorithm") changed.insert(field, "ECDH-P384");
            else if (field == "signature") changed.insert(field, QString::fromLatin1(QByteArray(64, '\0').toBase64()));
            else changed.insert(field, QJsonDocument::fromJson(identity.value("publicCard").toString().toUtf8()).object().value(field));
            QVERIFY(!FolderShareIdentity::parseRecipientCard(QString::fromUtf8(QJsonDocument(changed).toJson(QJsonDocument::Compact)), &parsed, &error));
        }
        QJsonObject changed = original;
        changed.insert("version", 1e100);
        QVERIFY(!FolderShareIdentity::parseRecipientCard(QString::fromUtf8(QJsonDocument(changed).toJson(QJsonDocument::Compact)), &parsed, &error));
        changed = original;
        changed.insert("encryptionPublicKey", original.value("encryptionPublicKey").toString() + "=");
        QVERIFY(!FolderShareIdentity::parseRecipientCard(QString::fromUtf8(QJsonDocument(changed).toJson(QJsonDocument::Compact)), &parsed, &error));
        const QString duplicate = card.left(card.size() - 1) + ",\"version\":1}";
        QVERIFY(!FolderShareIdentity::parseRecipientCard(duplicate, &parsed, &error));
        QVERIFY(!FolderShareIdentity::parseRecipientCard(card + " ", &parsed, &error));
        QVERIFY(!FolderShareIdentity::parseRecipientCard(QString(FolderShareIdentity::MaxRecipientCardBytes + 1, QLatin1Char('x')), &parsed, &error));
        QVERIFY(!service->pairRecipient(card, fingerprint, QString(257, QLatin1Char('x'))));
        QVERIFY(!service->pairRecipient(card, fingerprint, QString(QChar::Null)));
        QVERIFY(service->pairRecipient(card, fingerprint, "remote"));
        QCOMPARE(service->pairedRecipients(&error).size(), 1);
        QVERIFY(error.isEmpty());
        FolderShareDialog dialog(service);
        auto *input = dialog.findChild<QLineEdit *>("pairShareRecipientCard");
        QVERIFY(input);
        QCOMPARE(input->maxLength(), FolderShareIdentity::MaxRecipientCardBytes);
        input->setText(QString(FolderShareIdentity::MaxRecipientCardBytes + 20, QLatin1Char('x')));
        QCOMPARE(input->text().size(), FolderShareIdentity::MaxRecipientCardBytes);
        input->clear();
        input->insert(QString(FolderShareIdentity::MaxRecipientCardBytes + 20, QLatin1Char('x')));
        QCOMPARE(input->text().size(), FolderShareIdentity::MaxRecipientCardBytes);
        const QByteArray recipientBefore = fileBytes(recipientPath);
        const QByteArray markerBefore = fileBytes(markerPath);
        QSignalSpy changedSignal(service, &FolderShareService::recipientIdentityChanged);
        {
            QLockFile held(QDir(directory).filePath("state.lock"));
            QVERIFY(held.tryLock(0));
            QVERIFY(!service->createRecipientIdentity());
            QVERIFY(!service->pairRecipient(card, fingerprint, "remote"));
            QVERIFY(!service->localRecipientIdentity().value("error").toString().isEmpty());
            QVERIFY(service->pairedRecipients(&error).isEmpty());
            QVERIFY(!error.isEmpty());
        }
        QCOMPARE(fileBytes(recipientPath), recipientBefore);
        const auto restore = qScopeGuard([&] {
            QDir().rmdir(recipientPath);
            QDir().rmdir(markerPath);
            writeBytes(recipientPath, recipientBefore);
            writeBytes(markerPath, markerBefore);
        });
        QVERIFY(QFile::remove(recipientPath));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(!service->removeRecipient(remote.value("profileId").toString()));
        QVERIFY(QDir().mkdir(recipientPath));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(QDir().rmdir(recipientPath));
        QVERIFY(writeBytes(recipientPath, "damaged recipient state"));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(writeBytes(recipientPath, recipientBefore));
        QVERIFY(QFile::remove(markerPath));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(QDir().mkdir(markerPath));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(QDir().rmdir(markerPath));
        QVERIFY(writeBytes(markerPath, card.toUtf8()));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(writeBytes(markerPath, markerBefore));
        QByteArray plain;
        QVERIFY(recipientRecordPlain(recipientBefore, &plain));
        const auto clearPlain = qScopeGuard([&] { plain.fill('\0'); });
        QJsonObject protectedState = QJsonDocument::fromJson(plain).object();
        QByteArray privateKey = QByteArray::fromBase64(protectedState.value("privateKey").toString().toLatin1());
        const auto clearKey = qScopeGuard([&] { privateKey.fill('\0'); });
        QCOMPARE(privateKey.size(), 104);
        privateKey[103] = char(privateKey.at(103) ^ 1);
        protectedState.insert("privateKey", QString::fromLatin1(privateKey.toBase64()));
        QVERIFY(writeRecipientRecord(recipientPath, protectedState));
        QVERIFY(!service->createRecipientIdentity());
        QVERIFY(!service->localRecipientIdentity().value("error").toString().isEmpty());
        QVERIFY(writeBytes(recipientPath, recipientBefore));
        QVERIFY(service->localRecipientIdentity().value("error").toString().isEmpty());
        QCOMPARE(changedSignal.count(), 0);
        QCOMPARE(fileBytes(statePath), signingBefore);
        QCOMPARE(fileBytes(publicPath), publicBefore);
        QCOMPARE(service->trustedPublishers(), trustBefore);
        const QVariantMap signing = service->localIdentity();
        QString publisher;
        QByteArray publicKey;
        QVERIFY(FolderShareIdentity::parsePublicText(signing.value("publicIdentity").toString(), &publisher, &publicKey, &error));
        QCOMPARE(publicKey, signing.value("publicKey").toByteArray());
        QTemporaryDir exchange(QDir(root).filePath("packages-XXXXXX"));
        QVERIFY(exchange.isValid());
        for (int mode : {1, 2, 3}) {
            FolderShareBundle::Snapshot snapshot;
            snapshot.id = newId();
            snapshot.publisherId = publisher;
            snapshot.sourceTime = QDateTime::currentDateTimeUtc();
            snapshot.type = Text;
            snapshot.mime = fixtureMime(false);
            if (mode == 2) {
                snapshot.version = 2;
                snapshot.originPublisherId = publisher;
                snapshot.lineageId = newId();
            }
            FolderShareBundle::Prepared prepared;
            QVERIFY2(FolderShareBundle::serialize(exchange.path(), snapshot, &prepared, &error), qPrintable(error));
            if (mode == 3) QVERIFY(FolderShareBundle::authenticate(&prepared, &error));
            QVERIFY(FolderShareBundle::stage(exchange.path(), prepared, &error));
            QVERIFY(FolderShareBundle::commit(exchange.path(), prepared, &error));
            FolderShareBundle::Snapshot decoded;
            QVERIFY(FolderShareBundle::read(exchange.path(), snapshot.id, &decoded, &error));
            QCOMPARE(decoded.version, snapshot.version);
            QCOMPARE(decoded.authenticated, mode == 3);
            QCOMPARE(decoded.mime, snapshot.mime);
        }
        QCOMPARE(fileBytes(statePath), signingBefore);
        QCOMPARE(fileBytes(publicPath), publicBefore);
        QVERIFY(!host.publisher->payload);
#else
        QSKIP("Recipient identity requires Windows CNG");
#endif
    }

    void authenticatedProfilesRoundtripAndRestart() {
#ifdef Q_OS_WIN
        QVERIFY(isolated());
        const QString root = QDir(RuntimeProfile::rootDir()).filePath("artifacts/auth-profiles-" + newId());
        const QString a = QDir(root).filePath("A");
        const QString b = QDir(root).filePath("B");
        const QString exchange = QDir(root).filePath("exchange");
        QVERIFY(QDir().mkpath(exchange));
        const QJsonObject identityA = runPeer(a, exchange, "auth-identity");
        const QJsonObject identityB = runPeer(b, exchange, "auth-identity");
        QVERIFY(!identityA.isEmpty() && !identityB.isEmpty());
        QVERIFY(identityA.value("fingerprint") != identityB.value("fingerprint"));
        {
            FolderShareDialog dialog(nullptr);
            auto *identityInput = dialog.findChild<QLineEdit *>("pairShareIdentity");
            QVERIFY(identityInput);
            QCOMPARE(identityInput->maxLength(), FolderShareIdentity::MaxIdentityBytes);
            const QString oversizedIdentity(FolderShareIdentity::MaxIdentityBytes + 128, QLatin1Char('x'));
            identityInput->setText(oversizedIdentity);
            QCOMPARE(identityInput->text(), oversizedIdentity.left(FolderShareIdentity::MaxIdentityBytes));
            identityInput->clear();
            identityInput->insert(oversizedIdentity);
            QCOMPARE(identityInput->text(), oversizedIdentity.left(FolderShareIdentity::MaxIdentityBytes));
            const QString publicIdentity = identityA.value("publicIdentity").toString();
            identityInput->setText(publicIdentity);
            QCOMPARE(identityInput->text(), publicIdentity);
        }
        const QJsonObject published = runPeer(a, exchange, "auth-root", {}, {}, {},
            identityB.value("publicIdentity").toString(), identityB.value("fingerprint").toString());
        QVERIFY(!published.isEmpty());
        QCOMPARE(published.value("fingerprint"), identityA.value("fingerprint"));
        const QJsonObject updated = runPeer(b, exchange, "auth-import-publish", published.value("shareId").toString(), {},
            published.value("independentId").toString(), identityA.value("publicIdentity").toString(),
            identityA.value("fingerprint").toString());
        QVERIFY(!updated.isEmpty());
        QVERIFY(updated.value("localItemId") != published.value("localItemId"));
        QCOMPARE(updated.value("signerPublisherId"), identityB.value("publisherId"));
        const QJsonObject applied = runPeer(a, exchange, "auth-apply", updated.value("shareId").toString(),
            published.value("localItemId").toString());
        QVERIFY(!applied.isEmpty());
        QCOMPARE(applied.value("localItemId"), published.value("localItemId"));
        for (const auto &profile : {qMakePair(a, published.value("localItemId").toString()),
                                    qMakePair(b, updated.value("localItemId").toString())}) {
            const QJsonObject restarted = runPeer(profile.first, exchange, "auth-restart",
                updated.value("shareId").toString(), profile.second);
            QVERIFY(!restarted.isEmpty());
            QVERIFY(restarted.value("rawMimeVerified").toBool());
        }
#else
        QSKIP("Authenticated sharing requires Windows CNG");
#endif
    }

    void authenticatedTamperTrustRevocationAndPending() {
#ifdef Q_OS_WIN
        QVERIFY(isolated());
        QTemporaryDir exchange(QDir(RuntimeProfile::rootDir()).filePath("artifacts/auth-boundaries-XXXXXX"));
        QVERIFY(exchange.isValid());
        const QString remoteProfile = QDir(RuntimeProfile::rootDir()).filePath("artifacts/auth-remote-" + newId());
        const QJsonObject remote = runPeer(remoteProfile, exchange.path(), "auth-root");
        QVERIFY(!remote.isEmpty());
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QString error;
        QVERIFY(service->configureFolder(exchange.path(), &error));
        QVERIFY(service->createIdentity());
        const QVariantMap localIdentity = service->localIdentity();
        const QString signedId = remote.value("shareId").toString();
        const QString manifestPath = QDir(exchange.path()).filePath(signedId + "/manifest.json");
        const QByteArray originalManifest = fileBytes(manifestPath);
        const QString payloadPath = QDir(exchange.path()).filePath(signedId + "/payload.bin");
        const QByteArray originalPayload = fileBytes(payloadPath);
        FolderShareBundle::Snapshot decoded;
        QVERIFY(FolderShareBundle::read(exchange.path(), signedId, &decoded, &error));
        QVERIFY(decoded.authenticated);
        QVERIFY(service->requestImport(signedId, "target"));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(host.target.service()->totalItemCount(), 0);
        QVERIFY(!service->pairPublisher(remote.value("publicIdentity").toString(), "", "remote"));
        QVERIFY(service->pairPublisher(remote.value("publicIdentity").toString(), remote.value("fingerprint").toString(), "remote"));
        QJsonObject replacement = QJsonDocument::fromJson(localIdentity.value("publicIdentity").toString().toUtf8()).object();
        replacement.insert("publisherId", remote.value("publisherId"));
        QVERIFY(!service->pairPublisher(QString::fromUtf8(QJsonDocument(replacement).toJson(QJsonDocument::Compact)),
            localIdentity.value("fingerprint").toString(), "wrong key"));

        QJsonObject envelope = QJsonDocument::fromJson(originalManifest).object();
        QJsonObject statement = QJsonDocument::fromJson(QByteArray::fromBase64(envelope.value("statement").toString().toLatin1())).object();
        QByteArray changedPayload = originalPayload;
        changedPayload[0] = char(changedPayload.at(0) ^ 1);
        statement.insert("payloadSha256", QString::fromLatin1(QCryptographicHash::hash(changedPayload, QCryptographicHash::Sha256).toHex()));
        envelope.insert("statement", QString::fromLatin1(QJsonDocument(statement).toJson(QJsonDocument::Compact).toBase64()));
        QVERIFY(writeBytes(payloadPath, changedPayload));
        QVERIFY(writeBytes(manifestPath, QJsonDocument(envelope).toJson(QJsonDocument::Compact)));
        QVERIFY(!FolderShareBundle::read(exchange.path(), signedId, &decoded, &error));
        QVERIFY(writeBytes(payloadPath, originalPayload));
        envelope = QJsonDocument::fromJson(originalManifest).object();
        envelope.insert("publicKey", QString::fromLatin1(localIdentity.value("publicKey").toByteArray().toBase64()));
        QVERIFY(writeBytes(manifestPath, QJsonDocument(envelope).toJson(QJsonDocument::Compact)));
        QVERIFY(!FolderShareBundle::read(exchange.path(), signedId, &decoded, &error));
        envelope = QJsonDocument::fromJson(originalManifest).object();
        envelope.insert("signature", "invalid");
        QVERIFY(writeBytes(manifestPath, QJsonDocument(envelope).toJson(QJsonDocument::Compact)));
        QVERIFY(!FolderShareBundle::read(exchange.path(), signedId, &decoded, &error));
        QVERIFY(writeBytes(manifestPath, originalManifest));

        const QString heldPath = QDir(RuntimeProfile::rootDir()).filePath("artifacts/share-result-held");
        QVERIFY(!QFileInfo::exists(heldPath) || QFile::remove(heldPath));
        const bool holdWasSet = qEnvironmentVariableIsSet("MPASTE_SHARE_TEST_HOLD_RESULT");
        const QByteArray previousHold = qgetenv("MPASTE_SHARE_TEST_HOLD_RESULT");
        const auto releaseHold = qScopeGuard([&] {
            if (holdWasSet) qputenv("MPASTE_SHARE_TEST_HOLD_RESULT", previousHold);
            else qunsetenv("MPASTE_SHARE_TEST_HOLD_RESULT");
            QFile::remove(heldPath);
        });
        qputenv("MPASTE_SHARE_TEST_HOLD_RESULT", "1");
        QVERIFY(service->requestImportAndLink(signedId, "history"));
        QVERIFY(QTest::qWaitFor([&] { return QFileInfo::exists(heldPath); }, 10000));
        QVERIFY(service->revokePublisher(remote.value("publisherId").toString()));
        QVERIFY(idle(service));
        qunsetenv("MPASTE_SHARE_TEST_HOLD_RESULT");
        QFile::remove(heldPath);
        QCOMPARE(host.history.service()->totalItemCount(), 0);
        const QJsonObject pendingImport = sharingLedger().value("operations").toArray().last().toObject();
        QCOMPARE(pendingImport.value("state").toString(), QStringLiteral("pending"));
        QVERIFY(service->requestImportAndLink(signedId, "history"));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(service->pairPublisher(remote.value("publicIdentity").toString(), remote.value("fingerprint").toString(), "remote"));
        QVERIFY(service->requestImportAndLink(signedId, "history"));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        const QString imported = service->state().value("importedItemId").toString();
        QCOMPARE(imported, pendingImport.value("item").toString());
        QVERIFY(rawMimeMatches(host.history, imported, linkedMime(0)));
        const QString unsignedUpdate = makeLinkedSuccessor(exchange.path(), signedId, linkedMime(1));
        QVERIFY(!unsignedUpdate.isEmpty());
        QVERIFY(service->requestApplyUpdate(unsignedUpdate, "history", imported));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(rawMimeMatches(host.history, imported, linkedMime(0)));
        QVERIFY(service->requestImport(signedId, "target"));
        QVERIFY(sharingSucceeded(service));
        const QString independentCopy = service->state().value("importedItemId").toString();
        const QByteArray independentBytes = fileBytes(host.target.service()->filePathForName(independentCopy));
        QVERIFY(service->revokePublisher(remote.value("publisherId").toString()));
        QVERIFY(service->requestImportAndLink(signedId, "history"));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(service->requestImport(signedId, "target"));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(host.target.service()->totalItemCount(), 1);
        QCOMPARE(fileBytes(host.target.service()->filePathForName(independentCopy)), independentBytes);

        const QString pendingProfile = QDir(RuntimeProfile::rootDir()).filePath("artifacts/auth-pending-" + newId());
        const QJsonObject stopped = runPeer(pendingProfile, exchange.path(), "auth-pending-start");
        QVERIFY(!stopped.isEmpty());
        const QJsonObject recovered = runPeer(pendingProfile, exchange.path(), "auth-pending-recover",
            stopped.value("shareId").toString(), stopped.value("localItemId").toString());
        QVERIFY(!recovered.isEmpty());
        QCOMPARE(recovered.value("manifestJson"), stopped.value("manifestJson"));
        QCOMPARE(recovered.value("fingerprint"), stopped.value("fingerprint"));
        QCOMPARE(recovered.value("localItemId"), stopped.value("localItemId"));
        QVERIFY(recovered.value("rawMimeVerified").toBool());

        FolderShareDialog dialog(service, {{"history", "History"}, {"target", "Target"}});
        auto *pages = dialog.findChild<QTabWidget *>("sharePages");
        QVERIFY(pages && pages->count() == 3);
        auto *fingerprint = dialog.findChild<QLabel *>("shareIdentityFingerprint");
        QVERIFY(fingerprint && fingerprint->textFormat() == Qt::PlainText);
        QVERIFY(fingerprint->text().contains(localIdentity.value("fingerprint").toString()));
        auto *publicText = dialog.findChild<QPlainTextEdit *>("sharePublicIdentity");
        QVERIFY(publicText && publicText->isReadOnly());
        QCOMPARE(publicText->toPlainText(), localIdentity.value("publicIdentity").toString());
        auto *signedMode = dialog.findChild<QCheckBox *>("authenticatedSharePublication");
        QVERIFY(signedMode && !signedMode->isChecked());
        QVERIFY(dialog.findChild<QPushButton *>("pairSharePublisherButton"));
        QVERIFY(dialog.findChild<QPushButton *>("revokeSharePublisherButton"));

        const QString state = QDir(FolderShareIdentity::storageDirectory()).filePath("state.dat");
        const QString backup = state + ".contract-backup";
        QVERIFY(!QFileInfo::exists(backup));
        QVERIFY(QFile::rename(state, backup));
        const auto restoreState = qScopeGuard([&] {
            QDir().rmdir(state);
            QFile::remove(state);
            QFile::rename(backup, state);
        });
        QSignalSpy changed(service, &FolderShareService::identityChanged);
        QVERIFY(!service->createIdentity());
        QVERIFY(!service->localIdentity().value("error").toString().isEmpty());
        QVERIFY(QDir().mkdir(state));
        QVERIFY(!service->pairPublisher(remote.value("publicIdentity").toString(), remote.value("fingerprint").toString(), "remote"));
        QCOMPARE(changed.count(), 0);
        QVERIFY(!service->localIdentity().value("error").toString().isEmpty());
        QVERIFY(QDir().rmdir(state));
        QVERIFY(writeBytes(state, QByteArrayLiteral("corrupt protected sharing identity")));
        QVERIFY(!service->createIdentity());
        QVERIFY(!service->localIdentity().value("error").toString().isEmpty());
        QCOMPARE(changed.count(), 0);
        QVERIFY(!host.publisher->payload);
#else
        QSKIP("Authenticated sharing requires Windows CNG");
#endif
    }

    void linkedProfilesBidirectionalRoundtripAndRestart() {
        QVERIFY(isolated());
        const QString root = QDir(RuntimeProfile::rootDir()).filePath("artifacts/linked-profiles-" + newId());
        const QString a = QDir(root).filePath("A");
        const QString b = QDir(root).filePath("B");
        const QString exchange = QDir(root).filePath("exchange");
        QVERIFY(QDir().mkpath(exchange));
        const QJsonObject published = runPeer(a, exchange, "linked-root");
        QVERIFY2(!published.isEmpty(), "Linked root peer failed; inspect isolated artifacts");
        const QString source = published.value("sourceItemId").toString();
        const QJsonObject successor = runPeer(b, exchange, "linked-import-publish",
            published.value("shareId").toString(), {}, source);
        QVERIFY2(!successor.isEmpty(), "Linked importer/publisher peer failed; inspect isolated artifacts");
        QVERIFY(published.value("instanceId") != successor.value("instanceId"));
        QVERIFY(successor.value("localItemId").toString() != source);
        QCOMPARE(successor.value("lineage"), published.value("lineage"));
        QCOMPARE(successor.value("origin"), published.value("origin"));
        const QString update = successor.value("shareId").toString();
        const QJsonObject applied = runPeer(a, exchange, "linked-apply", update, source, source);
        QVERIFY2(!applied.isEmpty(), "Linked apply peer failed; inspect isolated artifacts");
        QCOMPARE(applied.value("localItemId").toString(), source);
        QCOMPARE(applied.value("instanceId"), published.value("instanceId"));
        const QJsonObject restartA = runPeer(a, exchange, "linked-restart", update, source, source);
        QVERIFY(!restartA.isEmpty());
        const QJsonObject restartB = runPeer(b, exchange, "linked-restart", update,
            successor.value("localItemId").toString(), source);
        QVERIFY(!restartB.isEmpty());
        QCOMPARE(restartA.value("localItemId"), published.value("localItemId"));
        QCOMPARE(restartB.value("localItemId"), successor.value("localItemId"));
        QCOMPARE(restartA.value("lineage"), restartB.value("lineage"));
        QVERIFY(restartA.value("rawMimeVerified").toBool());
        QVERIFY(restartB.value("rawMimeVerified").toBool());
    }

    void linkedConflictsRecoveryAndCancellation() {
        QVERIFY(isolated());
        QTemporaryDir exchange(QDir(RuntimeProfile::rootDir()).filePath("artifacts/linked-boundaries-XXXXXX"));
        QVERIFY(exchange.isValid());
        Host host;
        QVERIFY(host.ready());
        auto *service = host.application.folderShareService();
        QString error;
        QVERIFY(service->configureFolder(exchange.path(), &error));
        // Migrate a real v1 complete entry plus its preallocated pending import.
        const ClipboardItem legacy = fixtureItem(false);
        QVERIFY(seed(host.history, legacy));
        QVERIFY(service->requestPublish("history", legacy.getName()));
        QVERIFY(sharingSucceeded(service));
        const QString legacyVersion = service->state().value("shareId").toString();
        FolderShareBundle::Snapshot legacyBundle;
        QVERIFY(FolderShareBundle::read(exchange.path(), legacyVersion, &legacyBundle, &error));
        QCOMPARE(legacyBundle.version, 1);
        QVERIFY(service->requestImport(legacyVersion, "target"));
        QVERIFY(sharingSucceeded(service));
        QJsonArray oldEntries = sharingLedger().value("entries").toArray();
        QJsonObject pending = oldEntries.last().toObject();
        const QString legacyLocalId = newId();
        pending.insert("targetBoardId", "history");
        pending.insert("localItemId", legacyLocalId);
        pending.insert("state", "pending");
        oldEntries.append(pending);
        QVERIFY(saveSharingLedger(QJsonObject{{"version", 1}, {"entries", oldEntries}}));
        QVERIFY(service->requestImport(legacyVersion, "history"));
        QVERIFY(sharingSucceeded(service));
        QCOMPARE(service->state().value("importedItemId").toString(), legacyLocalId);
        QCOMPARE(sharingLedger().value("version").toInt(), 2);
        QCOMPARE(sharingLedger().value("entries").toArray().size(), oldEntries.size());
        QVERIFY(rawMatches(host.history, legacyLocalId, false));

        const ClipboardItem source = fixtureItem(true);
        const QString sourceId = source.getName();
        QVERIFY(seed(host.history, source));
        QString intendedRoot;
        QByteArray intendedManifest;
        {
            const QByteArray previousHook = qgetenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT");
            const auto restoreHook = qScopeGuard([&] {
                if (previousHook.isNull()) qunsetenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT");
                else qputenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT", previousHook);
            });
            qputenv("MPASTE_SHARE_TEST_STOP_AFTER_INTENT", "1");
            QVERIFY(service->requestPublishLinkedRoot("history", sourceId));
            QVERIFY(idle(service));
            QVERIFY(!service->state().value("error").toString().isEmpty());
            const QJsonArray intents = sharingLedger().value("operations").toArray();
            QVERIFY(!intents.isEmpty());
            const QJsonObject intent = intents.last().toObject();
            QCOMPARE(intent.value("state").toString(), QStringLiteral("pending"));
            QCOMPARE(intent.value("item").toString(), sourceId);
            intendedRoot = intent.value("version").toString();
            intendedManifest = intent.value("manifestJson").toString().toUtf8();
            QVERIFY(FolderShareBundle::isUuid(intendedRoot));
            QVERIFY(!QFileInfo::exists(QDir(exchange.path()).filePath(intendedRoot)));
            QVERIFY(rawMimeMatches(host.history, sourceId, linkedMime(0)));
        }
        QVERIFY(service->requestPublishLinkedRoot("history", sourceId));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        const QString root = service->state().value("shareId").toString();
        QCOMPARE(root, intendedRoot);
        const QString manifest = QDir(exchange.path()).filePath(root + "/manifest.json");
        const QByteArray immutableManifest = fileBytes(manifest);
        QCOMPARE(immutableManifest, intendedManifest);
        // Recover a staged payload before manifest commit, then an already committed bundle.
        QVERIFY(demoteLinkedIntent(root, "history", sourceId, {}));
        QVERIFY(QFile::remove(manifest));
        QVERIFY(service->requestPublishLinkedRoot("history", sourceId));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        QCOMPARE(service->state().value("shareId").toString(), root);
        QCOMPARE(fileBytes(manifest), immutableManifest);
        QVERIFY(demoteLinkedIntent(root, "history", sourceId, {}));
        QVERIFY(replaceLinkedContent(host.history, sourceId, linkedMime(9)));
        QVERIFY(service->requestPublishLinkedRoot("history", sourceId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(rawMimeMatches(host.history, sourceId, linkedMime(9)));
        QVERIFY(replaceLinkedContent(host.history, sourceId, linkedMime(0)));
        QVERIFY(service->requestPublishLinkedRoot("history", sourceId));
        QVERIFY(sharingSucceeded(service));
        QCOMPARE(service->state().value("shareId").toString(), root);

        QVERIFY(service->requestImportAndLink(root, "target"));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        const QString localId = service->state().value("importedItemId").toString();
        QVERIFY(localId != sourceId);
        const QString localPath = host.target.service()->filePathForName(localId);
        QVERIFY(setLinkedMetadata(host.target, localId));
        const QByteArray beforeNoChange = fileBytes(localPath);
        QVERIFY(service->requestPublishUpdate("history", sourceId));
        QVERIFY(sharingSucceeded(service));
        const QString noChange = service->state().value("shareId").toString();
        QVERIFY(noChange != root);
        QVERIFY(service->requestApplyUpdate(noChange, "target", localId));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        QCOMPARE(fileBytes(localPath), beforeNoChange);
        QCOMPARE(linkedRelation(service, "target", localId).value("version").toString(), noChange);
        const QJsonObject baseline = linkedRelation(service, "target", localId);
        const QString update = makeLinkedSuccessor(exchange.path(), noChange, linkedMime(1));
        QVERIFY(!update.isEmpty());
        // Cancel from the synchronous saved-item notification after data commit.
        bool cancelledAfterSave = false;
        const auto cancellation = connect(&host.target, &ClipboardBoardSession::itemEdited, this,
            [&](const QString &id) {
                if (id == localId) {
                    cancelledAfterSave = true;
                    service->cancel();
                    QVERIFY(service->state().value("busy").toBool());
                }
            });
        QVERIFY(service->requestApplyUpdate(update, "target", localId));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        disconnect(cancellation);
        QVERIFY(cancelledAfterSave);
        QVERIFY(rawMimeMatches(host.target, localId, linkedMime(1)));
        QVERIFY(linkedMetadataMatches(host.target, localId));
        const QByteArray committed = fileBytes(localPath);
        // Local-saved / ledger-pending recovery accepts exact new content without rewriting it.
        QVERIFY(demoteLinkedIntent(update, "target", localId, baseline));
        QVERIFY(service->requestApplyUpdate(update, "target", localId));
        QVERIFY(sharingSucceeded(service));
        QCOMPARE(fileBytes(localPath), committed);
        // Exact old content resumes the same intent and writes the recorded new version.
        QVERIFY(replaceLinkedContent(host.target, localId, linkedMime(0)));
        QVERIFY(demoteLinkedIntent(update, "target", localId, baseline));
        QVERIFY(service->requestApplyUpdate(update, "target", localId));
        QVERIFY(sharingSucceeded(service));
        QVERIFY(rawMimeMatches(host.target, localId, linkedMime(1)));
        // A third MIME revision cannot be mistaken for either recovery state.
        QVERIFY(replaceLinkedContent(host.target, localId, linkedMime(7)));
        QVERIFY(demoteLinkedIntent(update, "target", localId, baseline));
        const QByteArray thirdContent = fileBytes(localPath);
        QVERIFY(service->requestApplyUpdate(update, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(fileBytes(localPath), thirdContent);
        QVERIFY(replaceLinkedContent(host.target, localId, linkedMime(1)));
        QVERIFY(service->requestApplyUpdate(update, "target", localId));
        QVERIFY(sharingSucceeded(service));

        // Completed replay preserves later local edits, while a new direct child conflicts.
        QVERIFY(replaceLinkedContent(host.target, localId, linkedMime(8)));
        const QByteArray localEdit = fileBytes(localPath);
        QVERIFY(service->requestApplyUpdate(update, "target", localId));
        QVERIFY(sharingSucceeded(service));
        QCOMPARE(fileBytes(localPath), localEdit);
        const QString next = makeLinkedSuccessor(exchange.path(), update, linkedMime(2));
        QVERIFY(!next.isEmpty());
        const int operationsBeforeConflict = sharingLedger().value("operations").toArray().size();
        QVERIFY(service->requestApplyUpdate(next, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(fileBytes(localPath), localEdit);
        QCOMPARE(sharingLedger().value("operations").toArray().size(), operationsBeforeConflict);
        // A fresh local edit equal to the incoming content is still a conflict,
        // including on retry. No recoverable intent exists for that local edit.
        QVERIFY(replaceLinkedContent(host.target, localId, linkedMime(2)));
        const QByteArray coincidentContent = fileBytes(localPath);
        for (int retry = 0; retry < 2; ++retry) {
            QVERIFY(service->requestApplyUpdate(next, "target", localId));
            QVERIFY(idle(service));
            QVERIFY(!service->state().value("error").toString().isEmpty());
            QCOMPARE(fileBytes(localPath), coincidentContent);
            QCOMPARE(sharingLedger().value("operations").toArray().size(), operationsBeforeConflict);
        }
        // Restore the exact baseline, then reject a same-parent fork after applying.
        QVERIFY(replaceLinkedContent(host.target, localId, linkedMime(1)));
        QVERIFY(service->requestApplyUpdate(next, "target", localId));
        QVERIFY(sharingSucceeded(service));
        const QByteArray afterNext = fileBytes(localPath);
        const QString fork = makeLinkedSuccessor(exchange.path(), update, linkedMime(3));
        QVERIFY(service->requestApplyUpdate(fork, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(fileBytes(localPath), afterNext);
        QVERIFY(service->requestImport(fork, "target"));
        QVERIFY(sharingSucceeded(service));
        QVERIFY(service->state().value("importedItemId").toString() != localId);
        QVERIFY(rawMimeMatches(host.target, localId, linkedMime(2)));

        // Missing baseline and wrong lineage/parent are explicit, preserving local bytes.
        const QString child = makeLinkedSuccessor(exchange.path(), next, linkedMime(4));
        QVERIFY(!child.isEmpty());
        const QString baselineManifest = QDir(exchange.path()).filePath(next + "/manifest.json");
        const QByteArray baselineBytes = fileBytes(baselineManifest);
        QVERIFY(QFile::remove(baselineManifest));
        QVERIFY(service->requestApplyUpdate(child, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(service->state().value("error").toString().contains(next));
        QCOMPARE(fileBytes(localPath), afterNext);
        QVERIFY(writeBytes(baselineManifest, baselineBytes));
        const QString childManifest = QDir(exchange.path()).filePath(child + "/manifest.json");
        const QByteArray childBytes = fileBytes(childManifest);
        QJsonObject wrong = QJsonDocument::fromJson(childBytes).object();
        wrong.insert("parentVersionId", newId());
        QVERIFY(writeBytes(childManifest, QJsonDocument(wrong).toJson()));
        QVERIFY(service->requestApplyUpdate(child, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(fileBytes(localPath), afterNext);
        wrong = QJsonDocument::fromJson(childBytes).object();
        wrong.insert("lineageId", newId());
        QVERIFY(writeBytes(childManifest, QJsonDocument(wrong).toJson()));
        QVERIFY(service->requestApplyUpdate(child, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(writeBytes(childManifest, childBytes));

        // Strict v2 fields reject missing, malformed, extra and v1/v2 mixed schema.
        const QJsonObject good = QJsonDocument::fromJson(childBytes).object();
        QList<QJsonObject> malformed;
        QJsonObject changed = good; changed.remove("originPublisherId"); malformed.append(changed);
        changed = good; changed.insert("lineageId", "bad-uuid"); malformed.append(changed);
        changed = good; changed.insert("parentVersionId", child); malformed.append(changed);
        changed = good; changed.insert("unexpected", true); malformed.append(changed);
        changed = good; changed.insert("version", 1); malformed.append(changed);
        changed = good; changed.insert("parentVersionId", QJsonValue::Null); malformed.append(changed);
        for (const QJsonObject &bad : malformed) {
            QVERIFY(writeBytes(childManifest, QJsonDocument(bad).toJson()));
            FolderShareBundle::Snapshot rejected;
            QVERIFY(!FolderShareBundle::read(exchange.path(), child, &rejected, &error));
            QCOMPARE(fileBytes(localPath), afterNext);
        }
        QVERIFY(writeBytes(childManifest, childBytes));
        // Same ID with changed valid manifest or changed payload cannot replay completion.
        const QString completeManifest = QDir(exchange.path()).filePath(next + "/manifest.json");
        QJsonObject tampered = QJsonDocument::fromJson(baselineBytes).object();
        tampered.insert("label", "P18 changed same-id label");
        QVERIFY(writeBytes(completeManifest, QJsonDocument(tampered).toJson()));
        QVERIFY(service->requestApplyUpdate(next, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QCOMPARE(fileBytes(localPath), afterNext);
        QVERIFY(writeBytes(completeManifest, baselineBytes));
        const QString payloadPath = QDir(exchange.path()).filePath(next + "/payload.bin");
        const QByteArray payloadBytes = fileBytes(payloadPath);
        QByteArray damaged = payloadBytes;
        damaged[0] = char(damaged.at(0) ^ 1);
        QVERIFY(writeBytes(payloadPath, damaged));
        QVERIFY(service->requestApplyUpdate(next, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(writeBytes(payloadPath, payloadBytes));

        // Completed replay must not resurrect deletion.
        host.target.service()->deleteItemByPath(localPath);
        const int row = host.target.model()->rowForName(localId);
        if (row >= 0) host.target.model()->removeItemAt(row);
        QVERIFY(!QFileInfo::exists(localPath));
        QVERIFY(service->requestApplyUpdate(next, "target", localId));
        QVERIFY(sharingSucceeded(service));
        QVERIFY(!QFileInfo::exists(localPath));
        QVERIFY(service->requestApplyUpdate(child, "target", localId));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(!QFileInfo::exists(localPath));

        // Change source MIME before the queued publication completion can commit.
        const ClipboardItem staleSource = fixtureItem(true);
        QVERIFY(seed(host.history, staleSource));
        QVERIFY(service->requestPublishLinkedRoot("history", staleSource.getName()));
        QVERIFY(replaceLinkedContent(host.history, staleSource.getName(), linkedMime(6)));
        QVERIFY(idle(service));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(rawMimeMatches(host.history, staleSource.getName(), linkedMime(6)));
        QVERIFY(replaceLinkedContent(host.history, staleSource.getName(), linkedMime(0)));
        QVERIFY(service->requestPublishLinkedRoot("history", staleSource.getName()));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));

        // Cancelled workers retain busy until exit and never commit an unwanted manifest.
        const ClipboardItem cancelledSource = fixtureItem(true);
        QVERIFY(seed(host.history, cancelledSource));
        QVERIFY(service->requestPublishLinkedRoot("history", cancelledSource.getName()));
        service->cancel();
        QVERIFY(service->state().value("busy").toBool());
        QVERIFY(idle(service));
        QVERIFY(service->requestPublishLinkedRoot("history", cancelledSource.getName()));
        QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
        const QString resumed = service->state().value("shareId").toString();
        QVERIFY(QFileInfo::exists(QDir(exchange.path()).filePath(resumed + "/manifest.json")));
        QCOMPARE(sharingLedger().value("entries").toArray().size(), oldEntries.size() + 1);
        // A legacy snapshot import obeys the combined v2 ledger record limit.
        const QByteArray originalLedger = fileBytes(sharingLedgerPath());
        {
            const auto restoreLedger = qScopeGuard([&] { writeBytes(sharingLedgerPath(), originalLedger); });
            QJsonObject fullLedger = sharingLedger();
            QJsonArray entries = fullLedger.value("entries").toArray();
            const int linkedCount = fullLedger.value("links").toArray().size()
                + fullLedger.value("operations").toArray().size();
            const QString digest(64, QLatin1Char('0'));
            while (entries.size() + linkedCount < 10000) {
                entries.append(QJsonObject{{"shareId", newId()}, {"targetBoardId", "x"},
                    {"manifestSha256", digest}, {"payloadSha256", digest}, {"localItemId", newId()},
                    {"state", "complete"}, {"importTime", "2025-01-01T00:00:00.000Z"}});
            }
            fullLedger.insert("entries", entries);
            const QByteArray fullBytes = QJsonDocument(fullLedger).toJson(QJsonDocument::Compact);
            QVERIFY(fullBytes.size() < 4 * 1024 * 1024);
            QVERIFY(writeBytes(sharingLedgerPath(), fullBytes));
            QVERIFY(service->requestImport(child, "history"));
            QVERIFY(idle(service));
            QVERIFY(!service->state().value("error").toString().isEmpty());
            QCOMPARE(fileBytes(sharingLedgerPath()), fullBytes);
            QVERIFY(service->requestRefresh());
            QVERIFY2(sharingSucceeded(service), qPrintable(service->state().value("error").toString()));
            QCOMPARE(fileBytes(sharingLedgerPath()), fullBytes);
        }
        QCOMPARE(fileBytes(sharingLedgerPath()), originalLedger);
#ifdef Q_OS_WIN
        QVERIFY(!host.publisher->payload);
#endif
        FolderShareDialog dialog(service, {{"history", "History"}, {"target", "Target"}}, "history", sourceId);
        QVERIFY(dialog.findChild<QPushButton *>("publishLinkedRootButton"));
        QVERIFY(dialog.findChild<QPushButton *>("importAndLinkButton"));
        QVERIFY(dialog.findChild<QPushButton *>("publishLinkedUpdateButton"));
        QVERIFY(dialog.findChild<QPushButton *>("applyLinkedUpdateButton"));
        auto *relationNotice = dialog.findChild<QLabel *>("shareRelationNotice");
        QVERIFY(relationNotice && relationNotice->textFormat() == Qt::PlainText);
        // Open through the actual Widgets settings signal, then explicitly choose
        // an unlinked saved source and publish its first linked root.
        {
            MPasteWidget widgets;
            auto *controller = widgets.findChild<ClipboardAppController *>();
            QVERIFY(controller);
            controller->setCapturePaused(true);
            QVERIFY(QTest::qWaitFor([&] {
                for (const QString &id : controller->boardIds()) {
                    if (!controller->board(id)->service()->isIndexReady()) return false;
                }
                return true;
            }, 10000));
            auto *widgetBoard = controller->board(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
            QVERIFY(widgetBoard);
            ClipboardItem widgetSource = fixtureItem(true);
            widgetSource.setAlias(QStringLiteral("P18 Widgets first linked root"));
            // The Widgets persistence signal reloads its paged model synchronously.
            QVERIFY2(widgetBoard->service()->saveItemChecked(widgetSource, false, &error), qPrintable(error));
            QVERIFY(widgetBoard->model()->rowForName(widgetSource.getName()) >= 0);
            QVERIFY(rawMimeMatches(*widgetBoard, widgetSource.getName(), fixtureMime(true)));
            auto *widgetService = controller->folderShareService();
            QVERIFY(widgetService->configureFolder(exchange.path(), &error));
            widgets.showSettingsPage(2);
            auto *openSharing = widgets.findChild<QPushButton *>("openFolderSharing");
            QVERIFY(openSharing);
            openSharing->click();
            auto *widgetDialog = widgets.findChild<FolderShareDialog *>();
            QVERIFY(widgetDialog);
            auto *sourceBoards = widgetDialog->findChild<QComboBox *>("shareSourceBoard");
            auto *sourceItems = widgetDialog->findChild<QComboBox *>("shareSourceItem");
            auto *publishRoot = widgetDialog->findChild<QPushButton *>("publishLinkedRootButton");
            QVERIFY(sourceBoards && sourceItems && publishRoot);
            QVERIFY(!publishRoot->isEnabled());
            const int boardIndex = sourceBoards->findData(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
            QVERIFY(boardIndex >= 0);
            sourceBoards->setCurrentIndex(boardIndex);
            const int itemIndex = sourceItems->findData(widgetSource.getName());
            QVERIFY(itemIndex >= 0);
            sourceItems->setCurrentIndex(itemIndex);
            QVERIFY(publishRoot->isEnabled());
            publishRoot->click();
            QVERIFY2(sharingSucceeded(widgetService), qPrintable(widgetService->state().value("error").toString()));
            const QJsonObject relation = linkedRelation(widgetService,
                MPasteSettings::CLIPBOARD_CATEGORY_NAME, widgetSource.getName());
            QVERIFY(!relation.isEmpty());
            FolderShareBundle::Snapshot widgetVersion;
            QVERIFY(FolderShareBundle::read(exchange.path(), relation.value("version").toString(),
                                           &widgetVersion, &error));
            QCOMPARE(widgetVersion.version, 2);
            QVERIFY(widgetVersion.parentVersionId.isEmpty());
            QCOMPARE(widgetVersion.mime, fixtureMime(true));
            widgetDialog->close();
            widgets.hide();
        }
        QVERIFY(service->configureFolder({}));
    }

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
