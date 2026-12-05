// input: Explicit UI requests, profile-local settings and bounded portable snapshot bundles.
// output: Immutable publication and durable intent-based imports into independent local boards.
// pos: Application service. Workers handle bundle/ledger I/O, GUI owns items and model changes.
// update: Keep app/README.md and folder-sharing verification documentation in sync.
#include "FolderShareService.h"
#include "ClipboardApplication.h"
#include "ClipboardBoardSession.h"
#include "utils/FolderShareBundle.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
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

bool readLedger(const QString &path, QJsonObject *ledger, QString *error,
                const std::atomic_bool *cancelled)
{
    if (!FolderShareBundle::safePath(path, true, error)) return false;
    if (!QFileInfo::exists(path)) {
        *ledger = QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("entries"), QJsonArray()}};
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
        || !exactKeys(object, {QStringLiteral("version"), QStringLiteral("entries")})
        || !object.value(QStringLiteral("version")).isDouble()
        || object.value(QStringLiteral("version")).toDouble() != 1.0
        || !object.value(QStringLiteral("entries")).isArray())
        return ledgerError(error, "The local import ledger is invalid. Its existing contents were kept.");
    const QJsonArray entries = object.value(QStringLiteral("entries")).toArray();
    if (entries.size() > MaxLedgerEntries)
        return ledgerError(error, "The local import ledger has reached its size limit.");
    QSet<QString> keys;
    QSet<QString> localIds;
    for (const QJsonValue &value : entries) {
        if (cancelled->load()) return ledgerError(error, "Folder sharing was cancelled.");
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
    *ledger = object;
    return true;
}

bool writeLedger(const QString &path, const QJsonObject &ledger, QString *error)
{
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
    if (entries.size() >= MaxLedgerEntries)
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
    d->begin(QStringLiteral("refresh"));
    d->run([exchange, saveRoot, listing](const std::atomic_bool *cancelled) {
        QString error;
        if (!FolderShareBundle::validateFolder(exchange, saveRoot, ledgerDirectory(), &error)
            || !FolderShareBundle::list(exchange, listing.get(), &error, cancelled)) return error;
        return QString();
    }, [this, listing](const QString &error) {
        if (!error.isEmpty()) { d->finish(error); return; }
        d->available.clear();
        for (const Snapshot &snapshot : listing->snapshots) {
            d->available.append(QVariantMap{{QStringLiteral("id"), snapshot.id}, {QStringLiteral("label"), snapshot.label},
                {QStringLiteral("sourceTime"), snapshot.sourceTime}, {QStringLiteral("publisherId"), snapshot.publisherId},
                {QStringLiteral("type"), int(snapshot.type)}, {QStringLiteral("payloadBytes"), snapshot.payloadBytes}});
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
        if (!session->importSharedSnapshot(item, &importError)) { d->finish(importError); return; }
        if (token != d->generation) return;
        d->run([work](const std::atomic_bool *cancelled) {
            QString error;
            if (cancelled->load()) return tr("Folder sharing was cancelled.");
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
    ++d->generation;
    if (d->cancelled) d->cancelled->store(true);
    d->error.clear();
    d->message = tr("Folder sharing was cancelled.");
    d->busy = d->worker != nullptr;
    emit stateChanged();
}
