// input: Explicit UI requests, profile-local settings and bounded portable snapshot bundles.
// output: Publisher trust, separate recipient pairing and exact signed/unsigned intent recovery.
// pos: Application service. Workers handle bundle/ledger I/O, GUI owns items and model changes.
// update: Keep app/README.md and folder-sharing verification documentation in sync.
#include "FolderShareService.h"
#include "ClipboardApplication.h"
#include "ClipboardBoardSession.h"
#include "utils/FolderShareBundle.h"
#include "utils/FolderShareIdentity.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QPointer>
#include <QSaveFile>
#include <QSet>
#include <QThread>
#include <QTemporaryFile>
#include <QUuid>
#include <atomic>
#include <cmath>
#include <functional>

namespace {
using Snapshot = FolderShareBundle::Snapshot;
constexpr qint64 MaxLedgerBytes = 4 * 1024 * 1024;
constexpr int MaxLedgerEntries = 10000;

QString newUuid()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString ledgerDirectory()
{
    const QString settingsFile = RuntimeProfile::settingsFile();
    const QString base = settingsFile.isEmpty()
        ? QDir::home().filePath(QStringLiteral(".MPaste")) : QFileInfo(settingsFile).absolutePath();
    return QDir(base).filePath(QStringLiteral("folder-sharing"));
}

bool ledgerError(QString *error, const char *text)
{
    *error = FolderShareService::tr(text);
    return false;
}

bool exactKeys(const QJsonObject &object, const QStringList &keys)
{
    const QStringList actual = object.keys();
    return QSet<QString>(actual.begin(), actual.end()) == QSet<QString>(keys.begin(), keys.end());
}

bool validDigest(const QJsonValue &value)
{
    if (!value.isString()) return false;
    const QByteArray text = value.toString().toLatin1();
    return text.size() == 64 && QByteArray::fromHex(text).size() == 32
        && QByteArray::fromHex(text).toHex() == text;
}

bool validLedgerEntry(const QJsonValue &value)
{
    if (!value.isObject()) return false;
    const QJsonObject entry = value.toObject();
    if (!exactKeys(entry, {QStringLiteral("shareId"), QStringLiteral("targetBoardId"),
            QStringLiteral("manifestSha256"), QStringLiteral("payloadSha256"), QStringLiteral("localItemId"),
            QStringLiteral("state"), QStringLiteral("importTime")})) return false;
    for (const QString &key : {QStringLiteral("shareId"), QStringLiteral("targetBoardId"),
            QStringLiteral("localItemId"), QStringLiteral("state"), QStringLiteral("importTime")}) {
        if (!entry.value(key).isString() || entry.value(key).toString().size() > 4096
            || entry.value(key).toString().contains(QChar::Null)) return false;
    }
    const QString target = entry.value(QStringLiteral("targetBoardId")).toString();
    const QString status = entry.value(QStringLiteral("state")).toString();
    return FolderShareBundle::isUuid(entry.value(QStringLiteral("shareId")).toString())
        && FolderShareBundle::isUuid(entry.value(QStringLiteral("localItemId")).toString())
        && !target.isEmpty() && !target.contains(QLatin1Char('/')) && !target.contains(QLatin1Char('\\'))
        && validDigest(entry.value(QStringLiteral("manifestSha256")))
        && validDigest(entry.value(QStringLiteral("payloadSha256")))
        && (status == QStringLiteral("pending") || status == QStringLiteral("complete"))
        && QDateTime::fromString(entry.value(QStringLiteral("importTime")).toString(), Qt::ISODateWithMs).isValid();
}

bool validLocalTarget(const QJsonObject &object)
{
    const QString board = object.value(QStringLiteral("board")).toString();
    return object.value(QStringLiteral("exchange")).isString()
        && QDir::isAbsolutePath(object.value(QStringLiteral("exchange")).toString())
        && !board.isEmpty() && !board.contains(QLatin1Char('/')) && !board.contains(QLatin1Char('\\'))
        && FolderShareBundle::isUuid(object.value(QStringLiteral("item")).toString())
        && FolderShareBundle::isUuid(object.value(QStringLiteral("origin")).toString())
        && FolderShareBundle::isUuid(object.value(QStringLiteral("lineage")).toString())
        && FolderShareBundle::isUuid(object.value(QStringLiteral("version")).toString())
        && validDigest(object.value(QStringLiteral("manifest")))
        && validDigest(object.value(QStringLiteral("payload")));
}

bool validAuthentication(const QJsonObject &object, QStringList *expected)
{
    if (!object.contains("authenticated")) return true;
    expected->append({"authenticated", "signerPublisherId", "signerPublicKey"});
    const QByteArray text = object.value("signerPublicKey").toString().toLatin1();
    const QByteArray key = QByteArray::fromBase64(text, QByteArray::AbortOnBase64DecodingErrors);
    return object.value("authenticated").isBool() && object.value("authenticated").toBool()
        && FolderShareBundle::isUuid(object.value("signerPublisherId").toString())
        && object.value("signerPublicKey").isString() && key.size() == FolderShareIdentity::PublicKeyBytes
        && key.toBase64() == text;
}

bool acceptedSnapshot(const Snapshot &snapshot, QString *error)
{
    return !snapshot.authenticated
        || FolderShareIdentity::accepts(snapshot.publisherId, snapshot.signerPublicKey, error);
}

void insertAuthentication(QJsonObject *object, const Snapshot &snapshot)
{
    if (!snapshot.authenticated) return;
    object->insert("authenticated", true);
    object->insert("signerPublisherId", snapshot.publisherId);
    object->insert("signerPublicKey", QString::fromLatin1(snapshot.signerPublicKey.toBase64()));
}

bool validLinkedLedger(const QJsonObject &ledger)
{
    if (!ledger.value(QStringLiteral("links")).isArray()
        || !ledger.value(QStringLiteral("operations")).isArray()) return false;
    const QJsonArray links = ledger.value(QStringLiteral("links")).toArray();
    const QJsonArray operations = ledger.value(QStringLiteral("operations")).toArray();
    if (links.size() + operations.size() + ledger.value(QStringLiteral("entries")).toArray().size()
        > MaxLedgerEntries) return false;
    QSet<QString> targets;
    for (const QJsonValue &value : links) {
        const QJsonObject link = value.toObject();
        QStringList expected{"exchange", "board", "item", "origin", "lineage", "version", "manifest", "payload", "mime"};
        if (!validAuthentication(link, &expected) || !exactKeys(link, expected) || !validLocalTarget(link)
            || !validDigest(link.value("mime"))) return false;
        const QString key = link.value("board").toString() + QLatin1Char('\n') + link.value("item").toString();
        if (targets.contains(key)) return false;
        targets.insert(key);
    }
    QSet<QString> completed;
    QSet<QString> pending;
    for (const QJsonValue &value : operations) {
        const QJsonObject op = value.toObject();
        QStringList expected{"exchange", "board", "item", "origin", "lineage", "version",
                "manifest", "payload", "parent", "oldMime", "newMime", "action", "state",
                "time", "manifestJson"};
        if (!validAuthentication(op, &expected) || !exactKeys(op, expected) || !validLocalTarget(op)
            || !validDigest(op.value("newMime"))) return false;
        const QString action = op.value("action").toString();
        if (action != "publishRoot" && action != "publishUpdate"
            && action != "importLink" && action != "applyUpdate" && action != "publishSnapshot") return false;
        if (!validDigest(op.value("oldMime"))
            && !(action == "importLink" && op.value("oldMime").isString()
                && op.value("oldMime").toString().isEmpty())) return false;
        if (!op.value("parent").isString() || (!op.value("parent").toString().isEmpty()
            && !FolderShareBundle::isUuid(op.value("parent").toString()))) return false;
        if (op.value("parent").toString() == op.value("version").toString()) return false;
        if (!QDateTime::fromString(op.value("time").toString(), Qt::ISODateWithMs).isValid()
            || !op.value("manifestJson").isString()
            || op.value("manifestJson").toString().toUtf8().size() > FolderShareBundle::MaxManifestBytes)
            return false;
        const QString status = op.value("state").toString();
        if (status != "pending" && status != "complete") return false;
        const QString target = op.value("board").toString() + QLatin1Char('\n') + op.value("item").toString();
        const QString key = target + QLatin1Char('\n') + op.value("version").toString();
        if (completed.contains(key) || (status == "pending" && pending.contains(target))) return false;
        completed.insert(key);
        if (status == "pending") pending.insert(target);
        for (const auto &entry : op) {
            if (entry.isString() && (entry.toString().contains(QChar::Null)
                || entry.toString().size() > FolderShareBundle::MaxManifestBytes)) return false;
        }
    }
    return true;
}

bool validateLedger(const QJsonObject &ledger, QString *error,
                    const std::atomic_bool *cancelled = nullptr)
{
    if (!exactKeys(ledger, {QStringLiteral("version"), QStringLiteral("entries"),
            QStringLiteral("links"), QStringLiteral("operations")})
        || !ledger.value(QStringLiteral("version")).isDouble()
        || ledger.value(QStringLiteral("version")).toDouble() != 2.0
        || !ledger.value(QStringLiteral("entries")).isArray())
        return ledgerError(error, "The local import ledger is invalid. Its existing contents were kept.");
    const QJsonArray entries = ledger.value(QStringLiteral("entries")).toArray();
    if (entries.size() > MaxLedgerEntries)
        return ledgerError(error, "The local import ledger has reached its size limit.");
    QSet<QString> keys;
    QSet<QString> localIds;
    for (const QJsonValue &value : entries) {
        if (cancelled && cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
        if (!validLedgerEntry(value))
            return ledgerError(error, "The local import ledger is invalid. Its existing contents were kept.");
        const QJsonObject entry = value.toObject();
        const QString key = entry.value(QStringLiteral("shareId")).toString() + QLatin1Char('\n')
            + entry.value(QStringLiteral("targetBoardId")).toString();
        const QString local = entry.value(QStringLiteral("localItemId")).toString();
        if (keys.contains(key) || localIds.contains(local))
            return ledgerError(error, "The local import ledger contains conflicting entries.");
        keys.insert(key);
        localIds.insert(local);
    }
    if (!validLinkedLedger(ledger))
        return ledgerError(error, "The linked sharing ledger is invalid. Its existing contents were kept.");
    return true;
}

bool readLedger(const QString &path, QJsonObject *ledger, QString *error,
                const std::atomic_bool *cancelled)
{
    if (!FolderShareBundle::safePath(path, true, error)) return false;
    if (!QFileInfo::exists(path)) {
        *ledger = QJsonObject{{QStringLiteral("version"), 2}, {QStringLiteral("entries"), QJsonArray()},
            {QStringLiteral("links"), QJsonArray()}, {QStringLiteral("operations"), QJsonArray()}};
        return true;
    }
    QFile file(path);
    if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly)
        || file.size() <= 0 || file.size() > MaxLedgerBytes)
        return ledgerError(error, "The local import ledger cannot be read safely.");
    QByteArray bytes;
    const qint64 expected = file.size();
    while (bytes.size() < expected) {
        if (cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
        const QByteArray chunk = file.read(qMin<qint64>(64 * 1024, expected - bytes.size()));
        if (chunk.isEmpty()) return ledgerError(error, "The local import ledger cannot be read safely.");
        bytes.append(chunk);
    }
    if (file.size() != expected || !file.atEnd() || !FolderShareBundle::safePath(path, false, error))
        return ledgerError(error, "The local import ledger changed while being read.");
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parse);
    const QJsonObject object = document.object();
    if (parse.error != QJsonParseError::NoError || !document.isObject()
        || !object.value(QStringLiteral("version")).isDouble()
        || (object.value(QStringLiteral("version")).toDouble() != 1.0
            && object.value(QStringLiteral("version")).toDouble() != 2.0)
        || !exactKeys(object, object.value(QStringLiteral("version")).toInt() == 1
            ? QStringList{QStringLiteral("version"), QStringLiteral("entries")}
            : QStringList{QStringLiteral("version"), QStringLiteral("entries"),
                QStringLiteral("links"), QStringLiteral("operations")})
        || !object.value(QStringLiteral("entries")).isArray())
        return ledgerError(error, "The local import ledger is invalid. Its existing contents were kept.");
    *ledger = object;
    ledger->insert(QStringLiteral("version"), 2);
    if (object.value(QStringLiteral("version")).toInt() == 1) {
        ledger->insert(QStringLiteral("links"), QJsonArray());
        ledger->insert(QStringLiteral("operations"), QJsonArray());
    }
    return validateLedger(*ledger, error, cancelled);
}

bool writeLedger(const QString &path, const QJsonObject &ledger, QString *error)
{
    if (!validateLedger(ledger, error)) return false;
    const QByteArray bytes = QJsonDocument(ledger).toJson(QJsonDocument::Compact);
    if (bytes.size() > MaxLedgerBytes)
        return ledgerError(error, "The local import ledger has reached its size limit.");
    if (!FolderShareBundle::safePath(path, true, error)) return false;
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return ledgerError(error, "The local import ledger could not be saved. Retry the import.");
    if (!FolderShareBundle::safePath(path, true, error)) {
        file.cancelWriting();
        return false;
    }
    if (!file.commit())
        return ledgerError(error, "The local import ledger could not be committed. Retry the import.");
    return true;
}

bool decodeCheckedImages(const Snapshot &snapshot, QImage *preview, QString *error)
{
    for (auto it = snapshot.mime.cbegin(); it != snapshot.mime.cend(); ++it) {
        if (it.value().isEmpty()) continue;
        QBuffer buffer;
        buffer.setData(it.value());
        buffer.open(QIODevice::ReadOnly);
        QImageReader reader(&buffer);
        reader.setDecideFormatFromContent(true);
        if (!reader.canRead()) continue;
        const QSize size = reader.size();
        const QString mimeType = it.key().section(QLatin1Char(';'), 0, 0).trimmed().toLower();
        const bool declaredImage = mimeType.startsWith(QStringLiteral("image/"))
            || mimeType == QStringLiteral("application/x-qt-image");
        if (!declaredImage && (size.width() <= 0 || size.height() <= 0)) continue;
        if (size.width() <= 0 || size.height() <= 0 || size.width() > 16384 || size.height() > 16384
            || qint64(size.width()) * size.height() > 16000000)
            return ledgerError(error, "The shared image exceeds the allowed dimensions.");
        const QImage image = reader.read();
        if (image.isNull() || image.width() != size.width() || image.height() != size.height())
            return ledgerError(error, "The shared image could not be decoded completely.");
        if (preview->isNull() && snapshot.type == Image) *preview = image;
    }
    return snapshot.type != Image || !preview->isNull()
        || ledgerError(error, "The shared image could not be decoded completely.");
}

struct ImportWork {
    Snapshot snapshot;
    QString targetBoard;
    QString targetDirectory;
    QString ledgerPath;
    QString localItemId;
    QDateTime importTime;
    QJsonObject ledger;
    int entryIndex = -1;
    bool alreadyComplete = false;
    std::shared_ptr<QLockFile> lock;
};

bool prepareImport(const QString &exchange, const QString &shareId, const QString &boardId,
                   const QString &targetDirectory, const QString &saveRoot,
                   ImportWork *work, QString *error, const std::atomic_bool *cancelled)
{
    const QString directory = ledgerDirectory();
    if (!FolderShareBundle::validateFolder(exchange, saveRoot, directory, error)
        || !FolderShareBundle::safePath(targetDirectory, true, error)) return false;
    if (!FolderShareBundle::containsPath(saveRoot, targetDirectory))
        return ledgerError(error, "The target board is outside local history.");
    if (!FolderShareBundle::read(exchange, shareId, &work->snapshot, error, cancelled)) return false;
    if (!acceptedSnapshot(work->snapshot, error)) return false;
    if (cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
    if (!FolderShareBundle::safePath(directory, true, error) || !QDir().mkpath(directory)
        || !FolderShareBundle::safePath(directory, false, error))
        return ledgerError(error, "The local import ledger directory could not be created safely.");
    work->ledgerPath = QDir(directory).filePath(QStringLiteral("imports.json"));
    const QString lockPath = QDir(directory).filePath(QStringLiteral("imports.lock"));
    if (!FolderShareBundle::safePath(lockPath, true, error)) return false;
    work->lock = std::make_shared<QLockFile>(lockPath);
    work->lock->setStaleLockTime(30000);
    if (!work->lock->tryLock(0))
        return ledgerError(error, "Another folder-sharing operation is using this profile. Retry shortly.");
    if (!FolderShareBundle::safePath(lockPath, false, error)
        || !readLedger(work->ledgerPath, &work->ledger, error, cancelled)) return false;
    for (const QJsonValue &value : work->ledger.value(QStringLiteral("operations")).toArray()) {
        const QJsonObject op = value.toObject();
        if (op.value("version").toString() == shareId
            && (op.value("manifest").toString() != QString::fromLatin1(work->snapshot.manifestSha256.toHex())
                || op.value("payload").toString() != QString::fromLatin1(work->snapshot.payloadSha256.toHex())))
            return ledgerError(error, "This version ID has different manifest or payload bytes. The local item was kept.");
    }
    QJsonArray entries = work->ledger.value(QStringLiteral("entries")).toArray();
    for (int index = 0; index < entries.size(); ++index) {
        if (cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
        const QJsonObject entry = entries.at(index).toObject();
        if (entry.value(QStringLiteral("shareId")).toString() != shareId
            || entry.value(QStringLiteral("targetBoardId")).toString() != boardId) continue;
        if (entry.value(QStringLiteral("manifestSha256")).toString()
                != QString::fromLatin1(work->snapshot.manifestSha256.toHex())
            || entry.value(QStringLiteral("payloadSha256")).toString()
                != QString::fromLatin1(work->snapshot.payloadSha256.toHex()))
            return ledgerError(error, "This snapshot changed after an earlier import attempt. Its local copy was kept.");
        work->entryIndex = index;
        work->localItemId = entry.value(QStringLiteral("localItemId")).toString();
        work->importTime = QDateTime::fromString(entry.value(QStringLiteral("importTime")).toString(), Qt::ISODateWithMs);
        work->alreadyComplete = entry.value(QStringLiteral("state")).toString() == QStringLiteral("complete");
        work->targetBoard = boardId;
        work->targetDirectory = targetDirectory;
        return true;
    }
    if (entries.size() + work->ledger.value("links").toArray().size()
            + work->ledger.value("operations").toArray().size() >= MaxLedgerEntries)
        return ledgerError(error, "The local import ledger has reached its size limit.");
    work->localItemId = newUuid();
    work->importTime = QDateTime::currentDateTimeUtc();
    const QJsonObject entry{{QStringLiteral("shareId"), shareId}, {QStringLiteral("targetBoardId"), boardId},
        {QStringLiteral("manifestSha256"), QString::fromLatin1(work->snapshot.manifestSha256.toHex())},
        {QStringLiteral("payloadSha256"), QString::fromLatin1(work->snapshot.payloadSha256.toHex())},
        {QStringLiteral("localItemId"), work->localItemId}, {QStringLiteral("state"), QStringLiteral("pending")},
        {QStringLiteral("importTime"), work->importTime.toString(Qt::ISODateWithMs)}};
    work->entryIndex = entries.size();
    entries.append(entry);
    work->ledger.insert(QStringLiteral("entries"), entries);
    work->targetBoard = boardId;
    work->targetDirectory = targetDirectory;
    if (cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
    return writeLedger(work->ledgerPath, work->ledger, error);
}

QString digestText(const QByteArray &digest) { return QString::fromLatin1(digest.toHex()); }

bool sameBundle(const QJsonObject &identity, const Snapshot &snapshot)
{
    return identity.value("manifest").toString() == digestText(snapshot.manifestSha256)
        && identity.value("payload").toString() == digestText(snapshot.payloadSha256)
        && identity.value("origin").toString() == (snapshot.version == 1 ? snapshot.publisherId : snapshot.originPublisherId)
        && identity.value("lineage").toString() == (snapshot.version == 1 ? snapshot.id : snapshot.lineageId)
        && identity.value("authenticated").toBool() == snapshot.authenticated
        && (!snapshot.authenticated || (identity.value("signerPublisherId").toString() == snapshot.publisherId
            && identity.value("signerPublicKey").toString() == QString::fromLatin1(snapshot.signerPublicKey.toBase64())));
}

int linkIndex(const QJsonObject &ledger, const QString &board, const QString &item)
{
    const QJsonArray links = ledger.value("links").toArray();
    for (int index = 0; index < links.size(); ++index) {
        const QJsonObject link = links.at(index).toObject();
        if (link.value("board").toString() == board && link.value("item").toString() == item) return index;
    }
    return -1;
}

struct LinkedWork {
    QJsonObject ledger;
    QJsonObject intent;
    QString ledgerPath;
    QString targetDirectory;
    Snapshot snapshot;
    FolderShareBundle::Prepared prepared;
    int operationIndex = -1;
    bool complete = false;
    bool publish = false;
    bool bundleCommitted = false;
    bool recovering = false;
    std::shared_ptr<QLockFile> lock;
};

bool lockLinkedLedger(LinkedWork *work, QString *error, const std::atomic_bool *cancelled)
{
    const QString directory = ledgerDirectory();
    if (!FolderShareBundle::safePath(directory, true, error) || !QDir().mkpath(directory)
        || !FolderShareBundle::safePath(directory, false, error))
        return ledgerError(error, "The local import ledger directory could not be created safely.");
    const QString lockPath = QDir(directory).filePath(QStringLiteral("imports.lock"));
    if (!FolderShareBundle::safePath(lockPath, true, error)) return false;
    work->lock = std::make_shared<QLockFile>(lockPath);
    work->lock->setStaleLockTime(30000);
    if (!work->lock->tryLock(0))
        return ledgerError(error, "Another folder-sharing operation is using this profile. Retry shortly.");
    work->ledgerPath = QDir(directory).filePath(QStringLiteral("imports.json"));
    return FolderShareBundle::safePath(lockPath, false, error)
        && readLedger(work->ledgerPath, &work->ledger, error, cancelled);
}

bool prepareLinked(const QString &exchange, const QString &saveRoot, const QString &action,
                   const QString &board, const QString &item, const QString &share,
                   Snapshot source, const ClipboardBoardService::IndexedSourceSnapshot &localSource,
                   LinkedWork *work, QString *error,
                   const std::atomic_bool *cancelled, bool authenticated)
{
    if (!FolderShareBundle::validateFolder(exchange, saveRoot, ledgerDirectory(), error)
        || !FolderShareBundle::safePath(work->targetDirectory, true, error)
        || !FolderShareBundle::containsPath(saveRoot, work->targetDirectory)
        || !lockLinkedLedger(work, error, cancelled)) return false;
    work->publish = action == "publishRoot" || action == "publishUpdate" || action == "publishSnapshot";
    if (!work->publish) {
        if (!FolderShareBundle::read(exchange, share, &work->snapshot, error, cancelled)) return false;
        if (!acceptedSnapshot(work->snapshot, error)) return false;
        if (work->snapshot.version != 2)
            return ledgerError(error, "This is a snapshot without a link. Import an independent copy or select a linked version.");
    }
    QJsonArray operations = work->ledger.value("operations").toArray();
    for (int index = 0; index < operations.size(); ++index) {
        const QJsonObject op = operations.at(index).toObject();
        if (!work->publish && op.value("version").toString() == share && !sameBundle(op, work->snapshot))
            return ledgerError(error, "This version ID has different manifest or payload bytes. The local item was kept.");
        const bool sameTarget = op.value("board").toString() == board
            && (action == "importLink" || op.value("item").toString() == item);
        const bool resume = work->publish ? op.value("state").toString() == "pending"
            : op.value("version").toString() == share;
        if (!sameTarget || !resume
            || (op.value("action").toString() != action
                && !(action == "applyUpdate" && op.value("state").toString() == "complete"))
            || op.value("exchange").toString() != exchange) continue;
        work->operationIndex = index;
        work->intent = op;
        work->complete = op.value("state").toString() == "complete";
        work->recovering = !work->complete;
        if (work->publish && action != "publishUpdate" && op.value("authenticated").toBool() != authenticated)
            return ledgerError(error, "Retry the pending publication using its original authentication mode.");
        if (work->complete) return acceptedSnapshot(work->snapshot, error);
        if (action == "publishUpdate" || action == "applyUpdate") {
            const int index = linkIndex(work->ledger, board, item);
            const QJsonObject baselineLink = index < 0 ? QJsonObject()
                : work->ledger.value("links").toArray().at(index).toObject();
            Snapshot baseline;
            if (baselineLink.value("exchange").toString() != exchange
                || baselineLink.value("version").toString() != op.value("parent").toString()
                || baselineLink.value("origin") != op.value("origin")
                || baselineLink.value("lineage") != op.value("lineage")
                || !FolderShareBundle::read(exchange, op.value("parent").toString(), &baseline, error, cancelled)
                || !sameBundle(baselineLink, baseline) || !acceptedSnapshot(baseline, error)) {
                *error = FolderShareService::tr("The linked baseline %1 is missing or changed. Restore that exact version before retrying.")
                    .arg(op.value("parent").toString());
                return false;
            }
        }
        if (work->publish) {
            const QByteArray manifest = op.value("manifestJson").toString().toUtf8();
            if (QCryptographicHash::hash(manifest, QCryptographicHash::Sha256).toHex()
                != op.value("manifest").toString().toLatin1())
                return ledgerError(error, "The pending publication identity is invalid. Its files were kept.");
            const QString path = QDir(exchange).filePath(op.value("version").toString()
                + QStringLiteral("/manifest.json"));
            work->bundleCommitted = QFileInfo::exists(path);
            if (work->bundleCommitted) {
                if (!FolderShareBundle::read(exchange, op.value("version").toString(),
                        &work->snapshot, error, cancelled) || !sameBundle(op, work->snapshot))
                    return ledgerError(error, "This version ID has different manifest or payload bytes. The local item was kept.");
            } else {
                if (!FolderShareBundle::restorePrepared(exchange, manifest, source.mime,
                        &work->prepared, error, cancelled)
                    || work->prepared.snapshot.id != op.value("version").toString()
                    || !sameBundle(op, work->prepared.snapshot)
                    || digestText(FolderShareBundle::mimeRevision(source.mime)) != op.value("newMime").toString())
                    return ledgerError(error, "The pending publication identity is invalid. Its files were kept.");
                work->snapshot = work->prepared.snapshot;
            }
            QVariantMap localIdentity;
            if (work->snapshot.authenticated
                && (!FolderShareIdentity::localIdentity(&localIdentity, error)
                    || localIdentity.value("publisherId").toString() != work->snapshot.publisherId
                    || localIdentity.value("publicKey").toByteArray() != work->snapshot.signerPublicKey))
                return ledgerError(error, "The pending signed publication belongs to a different local identity. Restore its original profile identity.");
        }
        return acceptedSnapshot(work->snapshot, error);
    }
    // One outstanding transaction per target must converge before a different action can start.
    for (const QJsonValue &value : operations) {
        const QJsonObject op = value.toObject();
        if (op.value("state").toString() == "pending" && op.value("board").toString() == board
            && op.value("item").toString() == item)
            return ledgerError(error, "A linked operation is pending for this item. Retry that operation first.");
    }
    if (!work->publish) {
        // Earlier independent imports also bind immutable version identities.
        for (const QJsonValue &value : work->ledger.value("entries").toArray()) {
            const QJsonObject entry = value.toObject();
            if (entry.value("shareId").toString() == share
                && (entry.value("manifestSha256").toString() != digestText(work->snapshot.manifestSha256)
                    || entry.value("payloadSha256").toString() != digestText(work->snapshot.payloadSha256)))
                return ledgerError(error, "This version ID has different manifest or payload bytes. The local item was kept.");
        }
    }
    const int existing = linkIndex(work->ledger, board, item);
    QJsonObject link;
    if (existing >= 0) link = work->ledger.value("links").toArray().at(existing).toObject();
    if (action == "publishRoot" && !link.isEmpty())
        return ledgerError(error, "This item is already linked. Publish an update using its existing relation.");
    if (action == "publishUpdate" || action == "applyUpdate") {
        if (link.isEmpty() || link.value("exchange").toString() != exchange)
            return ledgerError(error, "Select an item linked to this exchange folder.");
        Snapshot baseline;
        if (!FolderShareBundle::read(exchange, link.value("version").toString(), &baseline, error, cancelled)
            || !sameBundle(link, baseline) || !acceptedSnapshot(baseline, error)) {
            *error = FolderShareService::tr("The linked baseline %1 is missing or changed. Restore that exact version before retrying.")
                .arg(link.value("version").toString());
            return false;
        }
        if (action == "applyUpdate" && link.value("authenticated").toBool() != work->snapshot.authenticated)
            return ledgerError(error, "The linked authentication mode changed. Keep this relation and import a separate copy.");
        if (action == "publishUpdate") authenticated = link.value("authenticated").toBool();
        if (action == "applyUpdate" && (work->snapshot.originPublisherId != link.value("origin").toString()
            || work->snapshot.lineageId != link.value("lineage").toString()
            || work->snapshot.parentVersionId != link.value("version").toString()))
            return ledgerError(error, "This version is not the direct successor of the linked baseline. Keep both versions or import a separate copy.");
    }
    if (action == "importLink") {
        // A lineage has one local linked target per board. Never silently replace that relation.
        for (const QJsonValue &value : work->ledger.value("links").toArray()) {
            const QJsonObject other = value.toObject();
            if (other.value("board").toString() == board && other.value("lineage").toString() == work->snapshot.lineageId
                && other.value("origin").toString() == work->snapshot.originPublisherId)
                return ledgerError(error, "This board already has a linked item for this lineage. Apply the version to that item or import a separate copy.");
        }
        for (const QJsonValue &value : operations) {
            const QJsonObject other = value.toObject();
            if (other.value("state").toString() == "pending"
                && other.value("board").toString() == board
                && other.value("lineage").toString() == work->snapshot.lineageId
                && other.value("origin").toString() == work->snapshot.originPublisherId)
                return ledgerError(error, "A linked operation is pending for this item. Retry that operation first.");
        }
    }
    if (action == "applyUpdate") {
        // Reject local conflicts before recording an intent that could later be
        // mistaken for a previously committed update with exact new content.
        QMap<QString, QByteArray> current;
        const QFileInfo before(localSource.meta.filePath);
        if (localSource.meta.name != item || before.size() != localSource.fileSize
            || before.lastModified() != localSource.lastModified
            || !FolderShareBundle::containsPath(saveRoot, localSource.meta.filePath)
            || !FolderShareBundle::readSourceMime(localSource.meta.filePath,
                localSource.meta.mimeDataOffset, &current, error, cancelled))
            return ledgerError(error, "The linked item changed, was deleted or is still saving. Keep local content and retry after resolving the conflict.");
        const QFileInfo after(localSource.meta.filePath);
        if (after.size() != localSource.fileSize || after.lastModified() != localSource.lastModified
            || digestText(FolderShareBundle::mimeRevision(current)) != link.value("mime").toString())
            return ledgerError(error, "The linked item has local content changes. Import this version as a separate copy to keep both.");
    }
    if (operations.size() + work->ledger.value("entries").toArray().size()
            + work->ledger.value("links").toArray().size() + 2 > MaxLedgerEntries)
        return ledgerError(error, "The local import ledger has reached its size limit.");
    if (work->publish) {
        source.version = action == "publishSnapshot" ? 1 : 2;
        source.id = newUuid();
        source.originPublisherId = action == "publishSnapshot" ? QString()
            : action == "publishRoot" ? source.publisherId : link.value("origin").toString();
        source.lineageId = action == "publishSnapshot" ? QString()
            : action == "publishRoot" ? newUuid() : link.value("lineage").toString();
        source.parentVersionId = action == "publishUpdate" ? link.value("version").toString() : QString();
        if (!FolderShareBundle::serialize(exchange, source, &work->prepared, error, cancelled)) return false;
        if (authenticated && !FolderShareBundle::authenticate(&work->prepared, error)) return false;
        work->snapshot = work->prepared.snapshot;
        if (!acceptedSnapshot(work->snapshot, error)) return false;
    }
    const Snapshot &version = work->snapshot;
    const QString oldMime = action == "importLink" ? QString()
        : work->publish ? digestText(FolderShareBundle::mimeRevision(source.mime)) : link.value("mime").toString();
    work->intent = QJsonObject{{"exchange", exchange}, {"board", board},
        {"item", action == "importLink" ? newUuid() : item}, {"origin", version.version == 1 ? version.publisherId : version.originPublisherId},
        {"lineage", version.version == 1 ? version.id : version.lineageId}, {"version", version.id}, {"parent", version.parentVersionId},
        {"manifest", digestText(version.manifestSha256)}, {"payload", digestText(version.payloadSha256)},
        {"oldMime", oldMime}, {"newMime", digestText(FolderShareBundle::mimeRevision(version.mime))},
        {"action", action}, {"state", "pending"},
        {"time", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
        {"manifestJson", work->publish ? QString::fromUtf8(work->prepared.manifest) : QString()}};
    insertAuthentication(&work->intent, version);
    work->operationIndex = operations.size();
    operations.append(work->intent);
    work->ledger.insert(QStringLiteral("operations"), operations);
    if (cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
    return writeLedger(work->ledgerPath, work->ledger, error);
}

bool completeLinked(LinkedWork *work, QString *error)
{
    QJsonArray operations = work->ledger.value("operations").toArray();
    QJsonObject op = work->intent;
    op.insert(QStringLiteral("state"), QStringLiteral("complete"));
    operations.replace(work->operationIndex, op);
    if (op.value("action").toString() == "publishSnapshot") {
        work->ledger.insert(QStringLiteral("operations"), operations);
        return writeLedger(work->ledgerPath, work->ledger, error);
    }
    QJsonArray links = work->ledger.value("links").toArray();
    QJsonObject link;
    for (const QString &key : {QStringLiteral("exchange"), QStringLiteral("board"), QStringLiteral("item"),
            QStringLiteral("origin"), QStringLiteral("lineage"), QStringLiteral("version"),
            QStringLiteral("manifest"), QStringLiteral("payload")}) link.insert(key, op.value(key));
    link.insert(QStringLiteral("mime"), op.value("newMime"));
    if (op.value("authenticated").toBool()) {
        for (const QString &key : {QStringLiteral("authenticated"), QStringLiteral("signerPublisherId"),
                QStringLiteral("signerPublicKey")}) link.insert(key, op.value(key));
    }
    const int index = linkIndex(work->ledger, op.value("board").toString(), op.value("item").toString());
    if (index < 0) links.append(link);
    else links.replace(index, link);
    work->ledger.insert(QStringLiteral("operations"), operations);
    work->ledger.insert(QStringLiteral("links"), links);
    return writeLedger(work->ledgerPath, work->ledger, error);
}

}

class FolderShareService::Private {
public:
    Private(FolderShareService *service, ClipboardApplication *application)
        : owner(service), application(application), folder(MPasteSettings::getInst()->getFolderShareFolder()) {}

    ~Private()
    {
        if (cancelled) cancelled->store(true);
        if (worker) {
            worker->wait();
            delete worker;
        }
    }

    bool reject(const QString &reason)
    {
        error = reason;
        message.clear();
        emit owner->stateChanged();
        return false;
    }

    bool ready()
    {
        if (busy) return reject(FolderShareService::tr("A folder-sharing operation is already running."));
        if (!application) return reject(FolderShareService::tr("The clipboard application is no longer available."));
        if (folder.isEmpty()) return reject(FolderShareService::tr("Choose and apply an exchange folder first."));
        QString reason;
        if (!FolderShareBundle::validateFolder(folder, MPasteSettings::getInst()->getSaveDir(),
                                               ledgerDirectory(), &reason)) return reject(reason);
        return true;
    }

    void begin(const QString &kind, const QString &id = {})
    {
        ++generation;
        operation = kind;
        shareId = id;
        importedItemId.clear();
        error.clear();
        message.clear();
        busy = true;
        durable = false;
    }

    void finish(const QString &reason = {})
    {
        busy = false;
        error = reason;
        if (!reason.isEmpty()) message.clear();
        emit owner->stateChanged();
    }

    void run(std::function<QString(const std::atomic_bool *)> action,
             std::function<void(const QString &)> completion)
    {
        const quint64 token = generation;
        cancelled = std::make_shared<std::atomic_bool>(false);
        const auto flag = cancelled;
        worker = QThread::create([this, token, flag, action = std::move(action), completion = std::move(completion)] {
            const QString result = action(flag.get());
#ifdef MPASTE_BUILD_TESTS
            // Hold a genuinely prepared result before GUI acceptance to exercise trust revocation.
            if (RuntimeProfile::isTest() && !RuntimeProfile::isInteractive()
                && qEnvironmentVariableIntValue("MPASTE_SHARE_TEST_HOLD_RESULT") == 1) {
                const QString marker = QDir(RuntimeProfile::rootDir()).filePath("artifacts/share-result-held");
                QSaveFile held(marker);
                held.setDirectWriteFallback(false);
                if (held.open(QIODevice::WriteOnly) && held.write("held", 4) == 4) held.commit();
                QElapsedTimer deadline;
                deadline.start();
                while (!flag->load() && QFileInfo::exists(marker) && deadline.elapsed() < 10000)
                    QThread::msleep(5);
            }
#endif
            QMetaObject::invokeMethod(owner, [this, token, result, completion] {
                worker->wait();
                delete worker;
                worker = nullptr;
                if (token != generation) {
                    busy = false;
                    emit owner->stateChanged();
                    return;
                }
                completion(result);
            }, Qt::QueuedConnection);
        });
        worker->start();
        emit owner->stateChanged();
    }

    bool sourceCurrent(ClipboardBoardSession *session, ClipboardBoardService *service,
                       const QString &boardId, const ClipboardBoardService::IndexedSourceSnapshot &source) const
    {
        if (!application || !session || !service || application->board(boardId) != session
            || session->service() != service || !service->isIndexedSourceCurrent(source)) return false;
        const ClipboardBoardModel *model = session->model();
        const ClipboardItem *visible = model->itemPtrAt(model->rowForName(source.meta.name));
        return !visible || (visible->getName() == source.meta.name && visible->fingerprint() == source.meta.fingerprint
            && visible->getTitle() == source.meta.title && visible->getAlias() == source.meta.alias
            && visible->getTime() == source.meta.time && visible->getContentType() == source.meta.contentType);
    }

    FolderShareService *owner;
    QPointer<ClipboardApplication> application;
    QString folder;
    QVariantList available;
    QVariantList relations;
    bool durable = false;
    bool busy = false;
    QString error;
    QString message;
    QString operation;
    QString shareId;
    QString importedItemId;
    quint64 generation = 0;
    QThread *worker = nullptr;
    std::shared_ptr<std::atomic_bool> cancelled;
};

FolderShareService::FolderShareService(ClipboardApplication *application, QObject *parent)
    : QObject(parent), d(std::make_unique<Private>(this, application)) {}

FolderShareService::~FolderShareService() = default;

QString FolderShareService::folder() const { return d->folder; }

bool FolderShareService::configureFolder(const QString &path, QString *error)
{
    if (error) error->clear();
    QString reason;
    const QString configured = path.trimmed().isEmpty() ? QString() : QDir::cleanPath(path);
    if (d->busy) reason = tr("Wait for the current folder-sharing operation to finish.");
    else if (!configured.isEmpty())
        FolderShareBundle::validateFolder(configured, MPasteSettings::getInst()->getSaveDir(),
                                          ledgerDirectory(), &reason);
    if (reason.isEmpty() && !configured.isEmpty()) {
        QTemporaryFile probe(QDir(configured).filePath(QStringLiteral(".mpaste-share-write-XXXXXX")));
        if (!probe.open()) reason = tr("The exchange folder cannot be written to.");
    }
    if (!reason.isEmpty()) {
        if (error) *error = reason;
        return d->reject(reason);
    }
    ++d->generation;
    d->folder = configured;
    d->available.clear();
    d->relations.clear();
    d->error.clear();
    d->operation.clear();
    d->shareId.clear();
    d->importedItemId.clear();
    d->message = configured.isEmpty() ? tr("Folder sharing is disabled.") : tr("Exchange folder saved.");
    auto *settings = MPasteSettings::getInst();
    settings->setFolderShareFolder(configured);
    settings->saveSettings();
    emit configurationChanged();
    emit availableChanged();
    emit stateChanged();
    return true;
}

QVariantMap FolderShareService::state() const
{
    return {{QStringLiteral("busy"), d->busy}, {QStringLiteral("error"), d->error},
        {QStringLiteral("message"), d->message}, {QStringLiteral("operation"), d->operation},
        {QStringLiteral("shareId"), d->shareId}, {QStringLiteral("importedItemId"), d->importedItemId}};
}

QVariantList FolderShareService::available() const { return d->available; }
QVariantList FolderShareService::relations() const { return d->relations; }

QVariantMap FolderShareService::localIdentity() const
{
    QVariantMap identity;
    QString error;
    if (!FolderShareIdentity::localIdentity(&identity, &error)) identity.insert("error", error);
    return identity;
}

QVariantList FolderShareService::trustedPublishers() const
{
    QVariantList publishers;
    QString error;
    FolderShareIdentity::trustedPublishers(&publishers, &error);
    return publishers;
}

bool FolderShareService::createIdentity()
{
    if (d->busy) return d->reject(tr("Wait for the current folder-sharing operation to finish."));
    auto *settings = MPasteSettings::getInst();
    QString publisher = settings->getFolderSharePublisherId();
    if (!FolderShareBundle::isUuid(publisher)) {
        publisher = newUuid();
        settings->setFolderSharePublisherId(publisher);
        settings->saveSettings();
    }
    QString error;
    if (!FolderShareIdentity::createLocalIdentity(publisher, &error)) return d->reject(error);
    d->error.clear();
    d->message = tr("Local sharing identity saved. Confirm its complete fingerprint through a separately trusted channel.");
    emit identityChanged();
    emit stateChanged();
    return true;
}

bool FolderShareService::pairPublisher(const QString &text, const QString &fingerprint, const QString &label)
{
    if (d->busy) return d->reject(tr("Wait for the current folder-sharing operation to finish."));
    QString error;
    if (!FolderShareIdentity::pairPublisher(text, fingerprint, label, &error)) return d->reject(error);
    ++d->generation;
    d->available.clear();
    d->error.clear();
    d->message = tr("Publisher paired on this receiving profile. Refresh the exchange folder to inspect its packages.");
    emit identityChanged();
    emit availableChanged();
    emit stateChanged();
    return true;
}

bool FolderShareService::revokePublisher(const QString &publisher)
{
    if (d->durable && d->busy)
        return d->reject(tr("Content is committed. Wait for its sharing ledger before changing trust."));
    QString error;
    if (!FolderShareIdentity::revokePublisher(publisher, &error)) return d->reject(error);
    ++d->generation;
    if (d->cancelled) d->cancelled->store(true);
    d->available.clear();
    d->error.clear();
    d->message = tr("Trust revoked on this receiving profile. Future acceptance is blocked here. Existing copies and other profiles' access remain available.");
    emit identityChanged();
    emit availableChanged();
    emit stateChanged();
    return true;
}

QVariantMap FolderShareService::localRecipientIdentity() const
{
    QVariantMap identity;
    QString error;
    if (!FolderShareIdentity::localRecipientIdentity(&identity, &error)) identity.insert("error", error);
    return identity;
}

QVariantList FolderShareService::pairedRecipients(QString *error) const
{
    QVariantList recipients;
    if (error) error->clear();
    FolderShareIdentity::pairedRecipients(&recipients, error);
    return recipients;
}

bool FolderShareService::createRecipientIdentity()
{
    if (d->busy) return d->reject(tr("Wait for the current folder-sharing operation to finish."));
    auto *settings = MPasteSettings::getInst();
    QString profile = settings->getFolderSharePublisherId();
    QString error;
    if (!FolderShareBundle::isUuid(profile)) {
        QVariantMap signing;
        if (!FolderShareIdentity::localIdentity(&signing, &error)) return d->reject(error);
        profile = signing.value("publisherId").toString();
        if (!FolderShareBundle::isUuid(profile)) profile = newUuid();
    }
    if (!FolderShareIdentity::createRecipientIdentity(profile, &error)) return d->reject(error);
    if (settings->getFolderSharePublisherId() != profile) {
        settings->setFolderSharePublisherId(profile);
        settings->saveSettings();
    }
    ++d->generation;
    d->error.clear();
    d->message = tr("Recipient key saved. Exchange this public card and confirm its full fingerprint before pairing.");
    emit identityChanged();
    emit recipientIdentityChanged();
    emit stateChanged();
    return true;
}

bool FolderShareService::pairRecipient(const QString &text, const QString &fingerprint, const QString &label)
{
    if (d->busy) return d->reject(tr("Wait for the current folder-sharing operation to finish."));
    QString error;
    if (!FolderShareIdentity::pairRecipient(text, fingerprint, label, &error)) return d->reject(error);
    ++d->generation;
    d->error.clear();
    d->message = tr("Recipient paired in this profile's directory.");
    emit recipientIdentityChanged();
    emit stateChanged();
    return true;
}

bool FolderShareService::removeRecipient(const QString &profile)
{
    if (d->busy) return d->reject(tr("Wait for the current folder-sharing operation to finish."));
    QString error;
    if (!FolderShareIdentity::removeRecipient(profile, &error)) return d->reject(error);
    ++d->generation;
    d->error.clear();
    d->message = tr("Recipient pairing removed from this directory. Encrypted delivery and content revocation will be added in later sharing updates.");
    emit recipientIdentityChanged();
    emit stateChanged();
    return true;
}

bool FolderShareService::requestPublishAuthenticated(const QString &board, const QString &item)
{
    return requestLinked(QStringLiteral("publishSnapshot"), board, item, {}, true);
}

bool FolderShareService::requestPublishLinkedRootAuthenticated(const QString &board, const QString &item)
{
    return requestLinked(QStringLiteral("publishRoot"), board, item, {}, true);
}

bool FolderShareService::requestPublishLinkedRoot(const QString &boardId, const QString &itemId)
{
    return requestLinked(QStringLiteral("publishRoot"), boardId, itemId);
}

bool FolderShareService::requestImportAndLink(const QString &shareId, const QString &targetBoardId)
{
    return requestLinked(QStringLiteral("importLink"), targetBoardId, {}, shareId);
}

bool FolderShareService::requestPublishUpdate(const QString &boardId, const QString &itemId)
{
    return requestLinked(QStringLiteral("publishUpdate"), boardId, itemId);
}

bool FolderShareService::requestApplyUpdate(const QString &shareId, const QString &boardId, const QString &itemId)
{
    return requestLinked(QStringLiteral("applyUpdate"), boardId, itemId, shareId);
}

bool FolderShareService::requestLinked(const QString &action, const QString &boardId,
                                     const QString &itemId, const QString &shareId, bool authenticated)
{
    if (!d->ready()) return false;
    const bool publish = action == "publishRoot" || action == "publishUpdate" || action == "publishSnapshot";
    if ((!publish && !FolderShareBundle::isUuid(shareId))
        || (action != "importLink" && !FolderShareBundle::isUuid(itemId)))
        return d->reject(tr("Select a valid linked version and local item."));
    const QPointer<ClipboardBoardSession> session = d->application->board(boardId);
    const QPointer<ClipboardBoardService> service = session ? session->service() : nullptr;
    if (!session || !service) return d->reject(tr("Choose an existing target board."));
    if (!service->isIndexReady()) return d->reject(tr("History is still loading. Retry shortly."));
    ClipboardBoardService::IndexedSourceSnapshot source;
    Snapshot snapshot;
    if (publish) {
        if (service->snapshotIndexedItem(itemId, &source) != ClipboardBoardService::ExternalAccessStatus::Ok)
            return d->reject(tr("The selected saved item is no longer available."));
        if (source.meta.contentType != Text && source.meta.contentType != RichText && source.meta.contentType != Image)
            return d->reject(tr("Select saved text, rich text or an image to share."));
        auto *settings = MPasteSettings::getInst();
        QString publisher = settings->getFolderSharePublisherId();
        if (!FolderShareBundle::isUuid(publisher)) {
            publisher = newUuid();
            settings->setFolderSharePublisherId(publisher);
            settings->saveSettings();
        }
        snapshot.publisherId = publisher;
        snapshot.alias = source.meta.alias;
        snapshot.title = source.meta.title;
        snapshot.label = snapshot.alias.isEmpty() ? snapshot.title : snapshot.alias;
        if (snapshot.label.isEmpty()) snapshot.label = tr("Shared snapshot");
        snapshot.sourceTime = source.meta.time;
        snapshot.type = source.meta.contentType;
        const ClipboardItem local = service->loadItemLight(source.meta.filePath);
        snapshot.sourceApp = local.getSourceApp();
    } else if (action == "applyUpdate") {
        // Missing targets still reach completed-version replay. A fresh apply
        // rejects them in prepareLinked before writing any transaction intent.
        if (service->snapshotIndexedItem(itemId, &source) != ClipboardBoardService::ExternalAccessStatus::Ok)
            source = {};
    }
    const QString exchange = d->folder;
    const QString saveRoot = MPasteSettings::getInst()->getSaveDir();
    const auto work = std::make_shared<LinkedWork>();
    work->targetDirectory = service->saveDir();
    d->begin(action, shareId);
    d->run([exchange, saveRoot, action, boardId, itemId, shareId, source, snapshot, work, publish, authenticated]
            (const std::atomic_bool *cancelled) mutable {
        QString error;
        if (publish) {
            const QFileInfo before(source.meta.filePath);
            if (before.size() != source.fileSize || before.lastModified() != source.lastModified
                || !FolderShareBundle::containsPath(saveRoot, source.meta.filePath))
                return tr("The selected item changed. Select it again to share.");
            if (!FolderShareBundle::readSourceMime(source.meta.filePath, source.meta.mimeDataOffset,
                    &snapshot.mime, &error, cancelled)) return error;
        }
        if (!prepareLinked(exchange, saveRoot, action, boardId, itemId, shareId,
                           snapshot, source, work.get(), &error, cancelled, authenticated)) return error;
        if (publish) {
#ifdef MPASTE_BUILD_TESTS
            // Exercise the durable-intent boundary before any exchange files exist.
            if (RuntimeProfile::isTest()
                && qEnvironmentVariableIntValue("MPASTE_SHARE_TEST_STOP_AFTER_INTENT") == 1)
                return QStringLiteral("P18 test stopped after the durable publication intent.");
#endif
            if (!work->bundleCommitted
                && !FolderShareBundle::stage(exchange, work->prepared, &error, cancelled)) return error;
            QMap<QString, QByteArray> verified;
            if (!FolderShareBundle::readSourceMime(source.meta.filePath, source.meta.mimeDataOffset,
                    &verified, &error, cancelled)) return error;
            const QFileInfo after(source.meta.filePath);
            if (verified != snapshot.mime || after.size() != source.fileSize || after.lastModified() != source.lastModified)
                return tr("The selected item changed. Select it again to share.");
        }
        return QString();
    }, [this, session, service, boardId, source, saveRoot, exchange, work, publish, action](const QString &error) {
        if (!error.isEmpty()) { d->finish(error); return; }
        if (!d->application || !session || !service || d->application->board(boardId) != session
            || session->service() != service || service->saveDir() != work->targetDirectory
            || MPasteSettings::getInst()->getSaveDir() != saveRoot || !service->isIndexReady()) {
            d->finish(tr("The target board changed or is still loading. Retry the import."));
            return;
        }
        const QString localId = work->intent.value("item").toString();
        QString trustError;
        if (!acceptedSnapshot(work->snapshot, &trustError)) { d->finish(trustError); return; }
        d->shareId = work->intent.value("version").toString();
        d->importedItemId = localId;
        if (work->complete) {
            d->relations = work->ledger.value("links").toArray().toVariantList();
            d->message = tr("This linked version was already completed. Later local edits or deletion were kept.");
            d->finish();
            return;
        }
        QString failure;
        if (publish) {
            QMap<QString, QByteArray> current;
            if (!d->sourceCurrent(session, service, boardId, source)
                || !session->sharedItemMime(localId, &current, &failure)
                || digestText(FolderShareBundle::mimeRevision(current)) != work->intent.value("newMime").toString()) {
                d->finish(failure.isEmpty() ? tr("The pending publication has different local content. Restore its exact content before retrying.") : failure);
                return;
            }
            d->durable = true;
            if (!work->bundleCommitted && !FolderShareBundle::commit(exchange, work->prepared, &failure)) {
                d->finish(failure); return;
            }
            d->durable = true;
            // Revalidate immutable payload and manifest before advancing the durable baseline.
            if (!FolderShareBundle::read(exchange, d->shareId, &work->snapshot, &failure)
                || !sameBundle(work->intent, work->snapshot)
                || !acceptedSnapshot(work->snapshot, &failure)
                || digestText(FolderShareBundle::mimeRevision(work->snapshot.mime)) != work->intent.value("newMime").toString()) {
                d->finish(failure.isEmpty() ? tr("This version ID has different manifest or payload bytes. The local item was kept.") : failure);
                return;
            }
        } else {
            if (action == "applyUpdate" && !work->recovering
                && !d->sourceCurrent(session, service, boardId, source)) {
                d->finish(tr("The linked item changed, was deleted or is still saving. Keep local content and retry after resolving the conflict."));
                return;
            }
            QImage preview;
            if (!decodeCheckedImages(work->snapshot, &preview, &failure)) { d->finish(failure); return; }
            const QString path = service->filePathForName(localId);
            if (action == "importLink" && !QFileInfo::exists(path)) {
                ClipboardItem item;
                for (auto it = work->snapshot.mime.cbegin(); it != work->snapshot.mime.cend(); ++it)
                    item.setMimeFormat(it.key(), it.value());
                item.setName(localId);
                item.setTime(QDateTime::fromString(work->intent.value("time").toString(), Qt::ISODateWithMs).toLocalTime());
                item.setAlias(work->snapshot.alias);
                item.setTitle(work->snapshot.title);
                item.setSourceApp(work->snapshot.sourceApp);
                item.setPinned(false);
                if (!preview.isNull()) item.setThumbnail(QPixmap::fromImage(
                    preview.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                if (item.getContentType() != work->snapshot.type) {
                    d->finish(tr("The snapshot content does not match its declared type.")); return;
                }
                d->durable = true;
                if (!session->importSharedSnapshot(item, &failure)) { d->finish(failure); return; }
            } else {
                if (action == "importLink" && !work->recovering) {
                    d->finish(tr("The predetermined local item ID is already in use. Retry after resolving the conflict.")); return;
                }
                QMap<QString, QByteArray> current;
                if (!session->sharedItemMime(localId, &current, &failure)) { d->finish(failure); return; }
                const QString revision = digestText(FolderShareBundle::mimeRevision(current));
                const QString oldRevision = work->intent.value("oldMime").toString();
                const QString newRevision = work->intent.value("newMime").toString();
                if ((revision != oldRevision && revision != newRevision)
                    || (action == "applyUpdate" && !work->recovering && revision != oldRevision)) {
                    d->finish(tr("The linked item has local content changes. Import this version as a separate copy to keep both.")); return;
                }
                d->durable = true;
                if (revision != newRevision && !session->applySharedUpdate(localId,
                        QByteArray::fromHex(oldRevision.toLatin1()), work->snapshot.mime, &failure)) {
                    d->finish(failure); return;
                }
                d->durable = true;
            }
        }
        // Once content has committed, cancellation must finish the recorded transaction.
        d->run([work](const std::atomic_bool *) {
            QString failure;
            if (!completeLinked(work.get(), &failure)) return failure;
            return QString();
        }, [this, work](const QString &failure) {
            if (!failure.isEmpty()) {
                d->finish(tr("Content is committed, but its linked baseline is pending. Retry the same operation. %1").arg(failure));
                return;
            }
            d->relations = work->ledger.value("links").toArray().toVariantList();
            d->message = work->intent.value("action").toString() == "publishSnapshot"
                ? tr("Authenticated snapshot published. It has no local linked relation.")
                : tr("Linked version completed. The local item identity and metadata were preserved.");
            d->finish();
        });
    });
    return true;
}

bool FolderShareService::requestPublish(const QString &boardId, const QString &itemId)
{
    if (!d->ready()) return false;
    const QPointer<ClipboardBoardSession> session = d->application->board(boardId);
    const QPointer<ClipboardBoardService> service = session ? session->service() : nullptr;
    ClipboardBoardService::IndexedSourceSnapshot source;
    if (!session || !service)
        return d->reject(tr("Select an existing board and a saved item to share."));
    const auto status = service->snapshotIndexedItem(itemId, &source);
    if (status != ClipboardBoardService::ExternalAccessStatus::Ok) {
        if (status == ClipboardBoardService::ExternalAccessStatus::IndexNotReady)
            return d->reject(tr("History is still loading. Retry shortly."));
        if (status == ClipboardBoardService::ExternalAccessStatus::ItemSaving)
            return d->reject(tr("The selected item is still being saved. Retry shortly."));
        return d->reject(tr("The selected saved item is no longer available."));
    }
    if (source.meta.contentType != Text && source.meta.contentType != RichText && source.meta.contentType != Image)
        return d->reject(tr("Select saved text, rich text or an image to share."));
    QString sourcePathError;
    if (!FolderShareBundle::safePath(source.meta.filePath, false, &sourcePathError))
        return d->reject(sourcePathError);
    if (!d->sourceCurrent(session, service, boardId, source))
        return d->reject(tr("The selected item changed. Select it again to share."));
    auto *settings = MPasteSettings::getInst();
    QString publisherId = settings->getFolderSharePublisherId();
    if (!FolderShareBundle::isUuid(publisherId)) {
        publisherId = newUuid();
        settings->setFolderSharePublisherId(publisherId);
        settings->saveSettings();
    }
    Snapshot snapshot;
    snapshot.id = newUuid();
    snapshot.publisherId = publisherId;
    snapshot.alias = source.meta.alias;
    snapshot.title = source.meta.title;
    const ClipboardItem *visible = session->model()->itemPtrAt(session->model()->rowForName(itemId));
    if (visible && visible->getName() == itemId) snapshot.sourceApp = visible->getSourceApp();
    snapshot.sourceTime = source.meta.time;
    snapshot.type = source.meta.contentType;
    snapshot.label = !snapshot.alias.isEmpty() ? snapshot.alias : snapshot.title;
    if (snapshot.label.isEmpty()) {
        if (snapshot.type == Image) snapshot.label = tr("Shared image");
        else if (snapshot.type == RichText) snapshot.label = tr("Shared rich text");
        else snapshot.label = tr("Shared text");
    }
    const QString exchange = d->folder;
    const QString saveRoot = settings->getSaveDir();
    const auto prepared = std::make_shared<FolderShareBundle::Prepared>();
    d->begin(QStringLiteral("publish"), snapshot.id);
    d->run([exchange, saveRoot, snapshot, source, prepared](const std::atomic_bool *cancelled) mutable {
        QString error;
        if (!FolderShareBundle::validateFolder(exchange, saveRoot, ledgerDirectory(), &error)
            || !FolderShareBundle::containsPath(saveRoot, source.meta.filePath))
            return error.isEmpty() ? tr("The saved source path is outside local history.") : error;
        const QFileInfo before(source.meta.filePath);
        if (before.size() != source.fileSize || before.lastModified() != source.lastModified)
            return tr("The selected item changed. Select it again to share.");
        if (!FolderShareBundle::readSourceMime(source.meta.filePath, source.meta.mimeDataOffset,
                &snapshot.mime, &error, cancelled)
            || !FolderShareBundle::prepare(exchange, snapshot, prepared.get(), &error, cancelled)) return error;
        QMap<QString, QByteArray> verified;
        if (!FolderShareBundle::readSourceMime(source.meta.filePath, source.meta.mimeDataOffset,
                                               &verified, &error, cancelled)) return error;
        const QFileInfo after(source.meta.filePath);
        if (verified != snapshot.mime || after.size() != source.fileSize || after.lastModified() != source.lastModified)
            return tr("The selected item changed. Select it again to share.");
        return QString();
    }, [this, boardId, session, service, source, prepared, exchange](const QString &error) {
        if (!error.isEmpty()) { d->finish(error); return; }
        if (!d->sourceCurrent(session, service, boardId, source)) {
            d->finish(tr("The selected item changed. Select it again to share."));
            return;
        }
        QString commitError;
        // Only the <=64 KiB final manifest is committed on GUI, after the last source/generation check.
        if (!FolderShareBundle::commit(exchange, *prepared, &commitError)) { d->finish(commitError); return; }
        d->message = tr("Snapshot published. Other profiles can import an independent copy.");
        d->finish();
    });
    return true;
}

bool FolderShareService::requestRefresh()
{
    if (!d->ready()) return false;
    const QString exchange = d->folder;
    const QString saveRoot = MPasteSettings::getInst()->getSaveDir();
    const auto listing = std::make_shared<FolderShareBundle::Listing>();
    const auto ledger = std::make_shared<QJsonObject>();
    d->begin(QStringLiteral("refresh"));
    d->run([exchange, saveRoot, listing, ledger](const std::atomic_bool *cancelled) {
        QString error;
        if (!FolderShareBundle::validateFolder(exchange, saveRoot, ledgerDirectory(), &error)
            || !FolderShareBundle::list(exchange, listing.get(), &error, cancelled)
            || !readLedger(QDir(ledgerDirectory()).filePath(QStringLiteral("imports.json")), ledger.get(), &error, cancelled)) return error;
        return QString();
    }, [this, listing, ledger](const QString &error) {
        if (!error.isEmpty()) { d->finish(error); return; }
        d->available.clear();
        d->relations = ledger->value("links").toArray().toVariantList();
        for (const Snapshot &snapshot : listing->snapshots) {
            QString trustError;
            const bool trusted = acceptedSnapshot(snapshot, &trustError);
            d->available.append(QVariantMap{{QStringLiteral("id"), snapshot.id}, {QStringLiteral("label"), snapshot.label},
                {QStringLiteral("sourceTime"), snapshot.sourceTime}, {QStringLiteral("publisherId"), snapshot.publisherId},
                {QStringLiteral("type"), int(snapshot.type)}, {QStringLiteral("payloadBytes"), snapshot.payloadBytes},
                {QStringLiteral("version"), snapshot.version}, {QStringLiteral("originPublisherId"), snapshot.originPublisherId},
                {QStringLiteral("lineageId"), snapshot.lineageId}, {QStringLiteral("parentVersionId"), snapshot.parentVersionId},
                {QStringLiteral("authenticated"), snapshot.authenticated}, {QStringLiteral("fingerprint"), snapshot.signerFingerprint},
                {QStringLiteral("trusted"), trusted}, {QStringLiteral("trustError"), trustError},
                {QStringLiteral("publicIdentity"), snapshot.authenticated
                    ? FolderShareIdentity::publicText(snapshot.publisherId, snapshot.signerPublicKey) : QString()}});
        }
        d->message = tr("Found %1 snapshots. Skipped %2 invalid or incomplete packages.")
            .arg(listing->snapshots.size()).arg(listing->rejected);
        if (listing->limited) d->message += QLatin1Char(' ') + tr("The scan limit was reached.");
        emit availableChanged();
        d->finish();
    });
    return true;
}

bool FolderShareService::requestImport(const QString &shareId, const QString &targetBoardId)
{
    if (!d->ready()) return false;
    if (!FolderShareBundle::isUuid(shareId)) return d->reject(tr("Select a valid shared snapshot to import."));
    const QPointer<ClipboardBoardSession> session = d->application->board(targetBoardId);
    const QPointer<ClipboardBoardService> service = session ? session->service() : nullptr;
    if (!session || !service) return d->reject(tr("Choose an existing target board."));
    if (!service->isIndexReady()) return d->reject(tr("History is still loading. Retry shortly."));
    const QString exchange = d->folder;
    const QString saveRoot = MPasteSettings::getInst()->getSaveDir();
    const QString targetDirectory = service->saveDir();
    const auto work = std::make_shared<ImportWork>();
    d->begin(QStringLiteral("import"), shareId);
    d->run([exchange, shareId, targetBoardId, targetDirectory, saveRoot, work](const std::atomic_bool *cancelled) {
        QString error;
        if (!prepareImport(exchange, shareId, targetBoardId, targetDirectory, saveRoot,
                           work.get(), &error, cancelled)) return error;
        return QString();
    }, [this, work, session, service, targetBoardId, saveRoot](const QString &error) {
        if (!error.isEmpty()) { d->finish(error); return; }
        if (!d->application || !session || !service || d->application->board(targetBoardId) != session
            || session->service() != service || service->saveDir() != work->targetDirectory
            || MPasteSettings::getInst()->getSaveDir() != saveRoot || !service->isIndexReady()) {
            d->finish(tr("The target board changed or is still loading. Retry the import."));
            return;
        }
        d->importedItemId = work->localItemId;
        QString trustError;
        if (!acceptedSnapshot(work->snapshot, &trustError)) { d->finish(trustError); return; }
        if (work->alreadyComplete) {
            d->message = tr("This snapshot was already imported. Edited or deleted copies are kept as they are.");
            d->finish();
            return;
        }
        QString importError;
        QImage preview;
        if (!decodeCheckedImages(work->snapshot, &preview, &importError)) { d->finish(importError); return; }
        ClipboardItem item;
        for (auto it = work->snapshot.mime.cbegin(); it != work->snapshot.mime.cend(); ++it)
            item.setMimeFormat(it.key(), it.value());
        item.setName(work->localItemId);
        item.setTime(work->importTime.toLocalTime());
        item.setAlias(work->snapshot.alias);
        item.setTitle(work->snapshot.title);
        item.setSourceApp(work->snapshot.sourceApp);
        item.setPinned(false);
        if (!preview.isNull())
            item.setThumbnail(QPixmap::fromImage(preview.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        if (item.getContentType() != work->snapshot.type) {
            d->finish(tr("The snapshot content does not match its declared type."));
            return;
        }
        const quint64 token = d->generation;
        d->durable = true;
        if (!session->importSharedSnapshot(item, &importError)) { d->finish(importError); return; }
        d->durable = true;
        if (token != d->generation) return;
        d->run([work](const std::atomic_bool *cancelled) {
            QString error;
            Q_UNUSED(cancelled);
            QJsonArray entries = work->ledger.value(QStringLiteral("entries")).toArray();
            QJsonObject entry = entries.at(work->entryIndex).toObject();
            entry.insert(QStringLiteral("state"), QStringLiteral("complete"));
            entries.replace(work->entryIndex, entry);
            work->ledger.insert(QStringLiteral("entries"), entries);
            if (!writeLedger(work->ledgerPath, work->ledger, &error)) return error;
            return QString();
        }, [this, work](const QString &ledgerFailure) {
            if (!ledgerFailure.isEmpty()) { d->finish(ledgerFailure); return; }
            d->message = tr("Snapshot imported as an independent local copy.");
            d->finish();
        });
    });
    return true;
}

void FolderShareService::cancel()
{
    if (!d->busy) return;
    if (!d->durable) ++d->generation;
    if (d->cancelled && !d->durable) d->cancelled->store(true);
    d->error.clear();
    d->message = d->durable ? tr("Content is committed. Finishing its sharing ledger before closing the operation.")
                            : tr("Folder sharing was cancelled.");
    d->busy = d->durable || d->worker != nullptr;
    emit stateChanged();
}
