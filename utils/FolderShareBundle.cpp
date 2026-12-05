// input: Local saved-source MIME offsets or bounded portable snapshot manifests.
// output: Strict schema/digest/content validation, staged payloads and atomic publication.
// pos: Sharing format boundary. Never deserializes external .mpaste files or creates pixmaps.
// update: Keep utils/README.md and sharing contract documentation in sync.
#include "FolderShareBundle.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStringDecoder>
#include <QStringView>
#include <QUrl>
#include <QUuid>
#include <cmath>
#include <limits>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace FolderShareBundle {
namespace {
QString message(const char *text)
{
    return QCoreApplication::translate("FolderShareBundle", text);
}

bool fail(QString *error, const char *text)
{
    if (error) *error = message(text);
    return false;
}

bool cancelled(const std::atomic_bool *flag)
{
    return flag && flag->load();
}

QString normalizedPath(const QString &path)
{
    QString result = QDir::cleanPath(QDir::fromNativeSeparators(path));
#ifdef Q_OS_WIN
    result = result.toCaseFolded();
#endif
    return result;
}

bool isRedirect(const QFileInfo &info)
{
    if (info.isSymLink()) return true;
#ifdef Q_OS_WIN
    const DWORD attributes = GetFileAttributesW(
        reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(info.absoluteFilePath()).utf16()));
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
        return true;
#endif
    return false;
}

bool exactKeys(const QJsonObject &object, const QStringList &keys)
{
    const QStringList actual = object.keys();
    return QSet<QString>(actual.begin(), actual.end())
        == QSet<QString>(keys.begin(), keys.end());
}

bool integer(const QJsonValue &value, qint64 minimum, qint64 maximum, qint64 *number)
{
    if (!value.isDouble()) return false;
    const double raw = value.toDouble();
    if (!std::isfinite(raw) || std::floor(raw) != raw || raw < minimum || raw > maximum)
        return false;
    *number = static_cast<qint64>(raw);
    return true;
}

bool boundedString(const QJsonValue &value, QString *result, int maximum = MaxMetadataCharacters)
{
    if (!value.isString() || value.toString().size() > maximum
        || value.toString().contains(QChar::Null)) return false;
    *result = value.toString();
    return true;
}

bool digestString(const QJsonValue &value, QByteArray *digest)
{
    static const QRegularExpression pattern(QStringLiteral("^[0-9a-f]{64}$"));
    if (!value.isString() || !pattern.match(value.toString()).hasMatch()) return false;
    *digest = QByteArray::fromHex(value.toString().toLatin1());
    return true;
}

bool readBoundedFile(const QString &path, qint64 maximum, QByteArray *bytes,
                     QString *error, const std::atomic_bool *flag)
{
    if (!safePath(path, false, error) || !QFileInfo(path).isFile())
        return fail(error, "A sharing path is missing or unsafe.");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() < 0 || file.size() > maximum)
        return fail(error, "A shared file exceeds its size limit or cannot be read.");
    const qint64 expected = file.size();
    bytes->clear();
    bytes->reserve(static_cast<int>(expected));
    while (bytes->size() < expected) {
        if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
        const QByteArray chunk = file.read(qMin<qint64>(64 * 1024, expected - bytes->size()));
        if (chunk.isEmpty()) return fail(error, "A shared file could not be read completely.");
        bytes->append(chunk);
    }
    if (file.size() != expected || !file.atEnd() || !safePath(path, false, error))
        return fail(error, "A shared file changed while it was being read.");
    return true;
}

bool atomicWrite(const QString &path, const QByteArray &bytes, bool requireAbsent, QString *error)
{
    if (!safePath(path, true, error) || (requireAbsent && QFileInfo::exists(path)))
        return fail(error, "A snapshot already exists or its path is unsafe.");
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return fail(error, "The shared snapshot could not be saved.");
    if (!safePath(path, true, error) || (requireAbsent && QFileInfo::exists(path))) {
        file.cancelWriting();
        return fail(error, "A snapshot already exists or its path is unsafe.");
    }
    if (!file.commit()) return fail(error, "The shared snapshot could not be committed.");
    return true;
}

bool textReferencesFile(QString text, bool html, const std::atomic_bool *flag)
{
    static const QRegularExpression localUrl(
        QStringLiteral("(?<![a-z0-9+.-])file\\s*:"), QRegularExpression::CaseInsensitiveOption);
    if (html) {
        // URLs in HTML attributes can spell ASCII characters with numeric entities.
        static const QRegularExpression entity(QStringLiteral("&#(x[0-9a-f]{1,6}|[0-9]{1,7});?"),
                                               QRegularExpression::CaseInsensitiveOption);
        QString decoded;
        qsizetype copied = 0;
        auto matches = entity.globalMatch(text);
        while (matches.hasNext()) {
            if (cancelled(flag)) return true;
            const auto match = matches.next();
            const QString digits = match.captured(1);
            bool ok = false;
            const uint code = digits.startsWith(QLatin1Char('x'), Qt::CaseInsensitive)
                ? digits.mid(1).toUInt(&ok, 16) : digits.toUInt(&ok, 10);
            decoded += QStringView(text).mid(copied, match.capturedStart() - copied);
            if (ok && code <= 0x7f) decoded += QChar(static_cast<ushort>(code));
            else decoded += match.captured(0);
            copied = match.capturedEnd();
        }
        decoded += QStringView(text).mid(copied);
        text = std::move(decoded);
        text.replace(QStringLiteral("&colon;"), QStringLiteral(":"), Qt::CaseInsensitive);
        text.replace(QStringLiteral("&sol;"), QStringLiteral("/"), Qt::CaseInsensitive);
    }
    return localUrl.match(text).hasMatch()
        || text.trimmed().startsWith(QStringLiteral("x-special/nautilus-clipboard"));
}

bool fileReference(const QString &name, const QByteArray &bytes,
                   bool *textEncodingSafe, const std::atomic_bool *flag)
{
    *textEncodingSafe = true;
    const QString lower = name.toLower();
    if (lower.contains(QStringLiteral("filename")) || lower.contains(QStringLiteral("filedrop"))
        || lower.contains(QStringLiteral("filedescriptor")) || lower.contains(QStringLiteral("filecontents"))
        || lower.contains(QStringLiteral("hdrop")) || lower.contains(QStringLiteral("copied-files"))
        || lower.contains(QStringLiteral("nautilus-clipboard"))
        || lower.contains(QStringLiteral("application/x-kde-cutselection"))) return true;
    const QString mimeType = lower.section(QLatin1Char(';'), 0, 0).trimmed();
    const bool urlList = mimeType == QStringLiteral("text/uri-list")
        || lower.contains(QStringLiteral("uniformresourcelocator"));
    const bool html = lower.contains(QStringLiteral("html"));
    if (!urlList && !mimeType.startsWith(QStringLiteral("text/")) && !html) return false;

    QString charset;
    for (const QString &parameter : name.split(QLatin1Char(';')).mid(1)) {
        const qsizetype equals = parameter.indexOf(QLatin1Char('='));
        const QString key = parameter.left(equals < 0 ? parameter.size() : equals).trimmed();
        if (key.compare(QStringLiteral("charset"), Qt::CaseInsensitive) != 0) continue;
        if (!charset.isEmpty() || equals < 0) {
            *textEncodingSafe = false;
            return false;
        }
        charset = parameter.mid(equals + 1).trimmed();
        if (charset.startsWith(QLatin1Char('"')) || charset.startsWith(QLatin1Char('\''))) {
            if (charset.size() < 2 || charset.back() != charset.front()) {
                *textEncodingSafe = false;
                return false;
            }
            charset = charset.mid(1, charset.size() - 2).trimmed();
        }
        if (charset.isEmpty() || charset.contains(QLatin1Char('"')) || charset.contains(QLatin1Char('\''))) {
            *textEncodingSafe = false;
            return false;
        }
    }
    QStringList encodings;
    if (!charset.isEmpty()) encodings.append(charset);
    if (html) {
        const QStringDecoder decoder = QStringDecoder::decoderForHtml(bytes);
        if (!decoder.isValid()) {
            *textEncodingSafe = false;
            return false;
        }
        // QMimeData uses this same BOM/meta-charset selection for HTML.
        encodings.append(QString::fromLatin1(decoder.name()));
    } else if (lower.contains(QStringLiteral("locatorw"))) {
        encodings.append(QStringLiteral("UTF-16LE"));
    } else if (encodings.isEmpty()) {
        const auto encoding = QStringConverter::encodingForData(bytes).value_or(QStringConverter::Utf8);
        encodings.append(QString::fromLatin1(QStringConverter::nameForEncoding(encoding)));
    }

    encodings.removeDuplicates();
    for (const QString &encoding : encodings) {
        if (cancelled(flag)) return true;
        // Stateless decoding rejects incomplete final code units as well as invalid input.
        QStringDecoder decoder(encoding, QStringConverter::Flag::Stateless);
        if (!decoder.isValid()) {
            *textEncodingSafe = false;
            return false;
        }
        const QString text = decoder(bytes);
        if (decoder.hasError()) {
            *textEncodingSafe = false;
            return false;
        }
        if (textReferencesFile(text, html, flag)) return true;
        if (text.contains(QChar::Null)) {
            *textEncodingSafe = false;
            return false;
        }
        if (urlList) {
            for (const QString &line : text.split(QLatin1Char('\n'))) {
                if (cancelled(flag)) return true;
                const QString trimmed = line.trimmed();
                if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) continue;
                const QUrl url(trimmed, QUrl::StrictMode);
                if (!url.isValid() || url.isRelative() || url.isLocalFile()
                    || (url.scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) != 0
                        && url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0)) return true;
            }
        }
    }
    // Also retain the UTF-8 view used by non-HTML QMimeData consumers.
    if (!html && !encodings.contains(QStringLiteral("UTF-8"), Qt::CaseInsensitive))
        return textReferencesFile(QString::fromUtf8(bytes), false, flag);
    return false;
}

bool imageSizeAllowed(const QSize &size)
{
    return size.width() > 0 && size.height() > 0 && size.width() <= 16384
        && size.height() <= 16384 && qint64(size.width()) * size.height() <= 16000000;
}

bool metadataAllowed(const Snapshot &snapshot)
{
    for (const QString &value : {snapshot.label, snapshot.alias, snapshot.title, snapshot.sourceApp}) {
        if (value.size() > MaxMetadataCharacters || value.contains(QChar::Null)) return false;
    }
    return snapshot.sourceTime.isValid();
}
}

bool isUuid(const QString &value)
{
    const QUuid uuid(value);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces) == value;
}

bool containsPath(const QString &parent, const QString &path)
{
    const QString base = normalizedPath(parent);
    const QString candidate = normalizedPath(path);
    return candidate == base || candidate.startsWith(base.endsWith(QLatin1Char('/'))
        ? base : base + QLatin1Char('/'));
}

bool safePath(const QString &path, bool allowMissing, QString *error)
{
    if (path.isEmpty() || !QDir::isAbsolutePath(path) || path.contains(QChar::Null))
        return fail(error, "Choose an absolute folder path without links or redirected parents.");
    QString current = QDir::cleanPath(QDir::fromNativeSeparators(path));
    bool leaf = true;
    while (true) {
        const QFileInfo info(current);
        if (isRedirect(info))
            return fail(error, "Sharing paths cannot contain symbolic links, junctions or reparse points.");
        if (info.exists()) {
            if (!leaf && !info.isDir()) return fail(error, "A sharing parent path is not a directory.");
            const QString canonical = info.canonicalFilePath();
            if (canonical.isEmpty() || normalizedPath(canonical) != normalizedPath(info.absoluteFilePath()))
                return fail(error, "A sharing path does not resolve to its expected location.");
        } else if (!allowMissing) {
            return fail(error, "A sharing path is missing or unsafe.");
        }
        const QString parent = QFileInfo(current).absolutePath();
        if (normalizedPath(parent) == normalizedPath(current)) break;
        current = parent;
        leaf = false;
    }
    return true;
}

bool validateFolder(const QString &folder, const QString &saveRoot,
                    const QString &ledgerDirectory, QString *error)
{
    if (!safePath(folder, false, error) || !safePath(saveRoot, true, error)
        || !safePath(ledgerDirectory, true, error)) return false;
    const QFileInfo info(folder);
    if (!info.isDir() || !info.isWritable())
        return fail(error, "Choose an existing writable exchange folder.");
    if (containsPath(folder, saveRoot) || containsPath(saveRoot, folder)
        || containsPath(folder, ledgerDirectory) || containsPath(ledgerDirectory, folder))
        return fail(error, "The exchange folder must be separate from local history and the import ledger.");
    return true;
}

bool validateContent(const Snapshot &snapshot, QString *error, const std::atomic_bool *flag)
{
    if ((snapshot.type != Text && snapshot.type != RichText && snapshot.type != Image)
        || !metadataAllowed(snapshot) || snapshot.mime.isEmpty() || snapshot.mime.size() > MaxFormats)
        return fail(error, "Only saved text, rich text and supported images can be shared.");
    qint64 total = 0;
    bool hasText = false;
    bool hasHtml = false;
    bool hasImage = false;
    const QList<QByteArray> rasterFormats{"png", "jpeg", "jpg", "bmp", "gif", "webp", "tif", "tiff", "ico", "pbm", "pgm", "ppm", "xbm", "xpm"};
    for (auto it = snapshot.mime.cbegin(); it != snapshot.mime.cend(); ++it) {
        if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
        if (it.key().isEmpty() || it.key().size() > 512 || it.key().contains(QChar::Null)
            || it.value().size() > MaxPayloadBytes - total)
            return fail(error, "The snapshot exceeds the 16 MiB or MIME format limits.");
        total += it.value().size();
        bool textEncodingSafe = true;
        const bool referencesFile = fileReference(it.key(), it.value(), &textEncodingSafe, flag);
        if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
        if (!textEncodingSafe)
            return fail(error, "The shared text encoding cannot be decoded safely.");
        if (referencesFile)
            return fail(error, "Local file references cannot be shared as snapshots.");
        const QString mimeType = it.key().section(QLatin1Char(';'), 0, 0).trimmed().toLower();
        const bool declaredImage = mimeType.startsWith(QStringLiteral("image/"))
            || mimeType == QStringLiteral("application/x-qt-image");
        hasText |= mimeType == QStringLiteral("text/plain") && !it.value().isEmpty();
        hasHtml |= mimeType == QStringLiteral("text/html") && !it.value().isEmpty();
        if (it.value().isEmpty()) continue;
        QBuffer buffer;
        buffer.setData(it.value());
        buffer.open(QIODevice::ReadOnly);
        QImageReader reader(&buffer);
        reader.setDecideFormatFromContent(true);
        if (reader.canRead()) {
            const QSize size = reader.size();
            // A short signature alone can mistake ordinary text (for example P18) for PBM.
            if (!declaredImage && (size.width() <= 0 || size.height() <= 0)) continue;
            if (!rasterFormats.contains(reader.format().toLower()) || !imageSizeAllowed(size))
                return fail(error, "Shared images must use a supported raster format and contain at most 16 million pixels.");
            hasImage = true;
        } else if (declaredImage) {
            return fail(error, "The shared image cannot be decoded safely.");
        }
    }
    if (!total || (snapshot.type == Text && !hasText) || (snapshot.type == RichText && !hasHtml)
        || (snapshot.type == Image && !hasImage))
        return fail(error, "The snapshot does not contain usable content of its declared type.");
    return true;
}

bool readSourceMime(const QString &path, quint64 mimeOffset,
                    QMap<QString, QByteArray> *mime, QString *error,
                    const std::atomic_bool *flag)
{
    mime->clear();
    if (!safePath(path, false, error)) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || mimeOffset > quint64(file.size())
        || mimeOffset > quint64(std::numeric_limits<qint64>::max())
        || !file.seek(static_cast<qint64>(mimeOffset)))
        return fail(error, "The original saved MIME data could not be read.");
    QDataStream stream(&file);
    quint32 count = 0;
    stream >> count;
    if (stream.status() != QDataStream::Ok || !count || count > MaxFormats)
        return fail(error, "The snapshot exceeds the 16 MiB or MIME format limits.");
    QList<QByteArray> blobs;
    qint64 total = 0;
    for (quint32 index = 0; index < count; ++index) {
        if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
        const qint64 start = file.pos();
        quint32 nameBytes = 0;
        stream >> nameBytes;
        if (stream.status() != QDataStream::Ok || !nameBytes || nameBytes > 1024
            || nameBytes % 2 || nameBytes + 8 > quint64(file.size() - file.pos())
            || !file.seek(start)) return fail(error, "The original saved MIME data is malformed.");
        QString name;
        quint32 blobIndex = 0;
        quint32 size = 0;
        stream >> name >> blobIndex >> size;
        if (stream.status() != QDataStream::Ok || name.isEmpty() || name.contains(QChar::Null)
            || mime->contains(name) || blobIndex > index)
            return fail(error, "The original saved MIME data is malformed.");
        QByteArray payload;
        if (size && size != 0xffffffff) {
            if (size > quint64(file.size() - file.pos()) || size > MaxPayloadBytes - total
                || blobIndex != quint32(blobs.size()))
                return fail(error, "The snapshot exceeds the 16 MiB or MIME format limits.");
            payload = file.read(size);
            if (payload.size() != size) return fail(error, "The original saved MIME data could not be read.");
            blobs.append(payload);
        } else if (blobIndex < quint32(blobs.size())) {
            payload = blobs.at(blobIndex);
        } else if (blobIndex == quint32(blobs.size())) {
            blobs.append(QByteArray());
        } else {
            return fail(error, "The original saved MIME data is malformed.");
        }
        if (payload.size() > MaxPayloadBytes - total)
            return fail(error, "The snapshot exceeds the 16 MiB or MIME format limits.");
        total += payload.size();
        mime->insert(name, payload);
    }
    if (stream.status() != QDataStream::Ok)
        return fail(error, "The original saved MIME data is malformed.");
    if (!safePath(path, false, error)) return false;
    return true;
}

bool prepare(const QString &folder, Snapshot snapshot, Prepared *prepared,
             QString *error, const std::atomic_bool *flag)
{
    if (!isUuid(snapshot.id) || !isUuid(snapshot.publisherId))
        return fail(error, "The snapshot identifier is invalid.");
    if (!safePath(folder, false, error) || !validateContent(snapshot, error, flag)) return false;
    QByteArray payload;
    QJsonArray formats;
    for (auto it = snapshot.mime.cbegin(); it != snapshot.mime.cend(); ++it) {
        formats.append(QJsonObject{{QStringLiteral("name"), it.key()},
            {QStringLiteral("offset"), payload.size()}, {QStringLiteral("length"), it.value().size()}});
        payload.append(it.value());
    }
    snapshot.payloadBytes = payload.size();
    snapshot.payloadSha256 = QCryptographicHash::hash(payload, QCryptographicHash::Sha256);
    const QJsonObject manifest{{QStringLiteral("schema"), QStringLiteral("mpaste.folder-share")},
        {QStringLiteral("version"), 1}, {QStringLiteral("id"), snapshot.id},
        {QStringLiteral("publisherId"), snapshot.publisherId}, {QStringLiteral("label"), snapshot.label},
        {QStringLiteral("alias"), snapshot.alias},
        {QStringLiteral("title"), snapshot.title}, {QStringLiteral("sourceApp"), snapshot.sourceApp},
        {QStringLiteral("sourceTime"), snapshot.sourceTime.toUTC().toString(Qt::ISODateWithMs)},
        {QStringLiteral("type"), int(snapshot.type)}, {QStringLiteral("payloadBytes"), payload.size()},
        {QStringLiteral("payloadSha256"), QString::fromLatin1(snapshot.payloadSha256.toHex())},
        {QStringLiteral("formats"), formats}};
    const QByteArray json = QJsonDocument(manifest).toJson(QJsonDocument::Compact);
    if (json.size() > MaxManifestBytes)
        return fail(error, "The snapshot metadata exceeds the 64 KiB limit.");
    const QString directory = QDir(folder).filePath(snapshot.id);
    if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
    if (!safePath(directory, true, error) || QFileInfo::exists(directory)
        || !QDir(folder).mkdir(snapshot.id) || !safePath(directory, false, error))
        return fail(error, "A new snapshot directory could not be created.");
    if (!atomicWrite(QDir(directory).filePath(QStringLiteral("payload.bin")), payload, true, error))
        return false;
    if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
    snapshot.manifestSha256 = QCryptographicHash::hash(json, QCryptographicHash::Sha256);
    *prepared = Prepared{snapshot, directory, json};
    return true;
}

bool commit(const QString &folder, const Prepared &prepared, QString *error)
{
    if (!isUuid(prepared.snapshot.id)
        || normalizedPath(prepared.directory) != normalizedPath(QDir(folder).filePath(prepared.snapshot.id))
        || !safePath(prepared.directory, false, error)
        || prepared.manifest.size() > MaxManifestBytes)
        return fail(error, "The staged snapshot path is unsafe.");
    return atomicWrite(QDir(prepared.directory).filePath(QStringLiteral("manifest.json")),
                       prepared.manifest, true, error);
}

bool read(const QString &folder, const QString &id, Snapshot *snapshot,
          QString *error, const std::atomic_bool *flag)
{
    if (!isUuid(id)) return fail(error, "The snapshot identifier is invalid.");
    const QString directory = QDir(folder).filePath(id);
    if (!safePath(directory, false, error)) return false;
    if (!QFileInfo(directory).isDir()) return fail(error, "The snapshot directory is invalid.");
    QByteArray json;
    if (!readBoundedFile(QDir(directory).filePath(QStringLiteral("manifest.json")),
                         MaxManifestBytes, &json, error, flag)) return false;
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parse);
    if (parse.error != QJsonParseError::NoError || !document.isObject())
        return fail(error, "The snapshot manifest is invalid.");
    const QJsonObject object = document.object();
    if (!exactKeys(object, {QStringLiteral("schema"), QStringLiteral("version"), QStringLiteral("id"),
            QStringLiteral("publisherId"), QStringLiteral("label"), QStringLiteral("title"),
            QStringLiteral("alias"),
            QStringLiteral("sourceApp"), QStringLiteral("sourceTime"), QStringLiteral("type"),
            QStringLiteral("payloadBytes"), QStringLiteral("payloadSha256"), QStringLiteral("formats")}))
        return fail(error, "The snapshot manifest schema is not supported.");
    qint64 version = 0;
    qint64 type = 0;
    qint64 payloadBytes = 0;
    Snapshot result;
    QString time;
    if (!object.value(QStringLiteral("schema")).isString()
        || object.value(QStringLiteral("schema")).toString() != QStringLiteral("mpaste.folder-share")
        || !integer(object.value(QStringLiteral("version")), 1, 1, &version)
        || !boundedString(object.value(QStringLiteral("id")), &result.id, 36) || result.id != id
        || !boundedString(object.value(QStringLiteral("publisherId")), &result.publisherId, 36)
        || !isUuid(result.publisherId)
        || !boundedString(object.value(QStringLiteral("label")), &result.label)
        || !boundedString(object.value(QStringLiteral("alias")), &result.alias)
        || !boundedString(object.value(QStringLiteral("title")), &result.title)
        || !boundedString(object.value(QStringLiteral("sourceApp")), &result.sourceApp)
        || !boundedString(object.value(QStringLiteral("sourceTime")), &time, 64)
        || !integer(object.value(QStringLiteral("type")), 1, RichText, &type)
        || (type != Text && type != RichText && type != Image)
        || !integer(object.value(QStringLiteral("payloadBytes")), 1, MaxPayloadBytes, &payloadBytes)
        || !digestString(object.value(QStringLiteral("payloadSha256")), &result.payloadSha256)
        || !object.value(QStringLiteral("formats")).isArray())
        return fail(error, "The snapshot manifest contains invalid values.");
    result.sourceTime = QDateTime::fromString(time, Qt::ISODateWithMs);
    result.type = static_cast<ContentType>(type);
    result.payloadBytes = payloadBytes;
    if (!result.sourceTime.isValid()) return fail(error, "The snapshot source time is invalid.");
    const QJsonArray formats = object.value(QStringLiteral("formats")).toArray();
    if (formats.isEmpty() || formats.size() > MaxFormats)
        return fail(error, "The snapshot exceeds the 16 MiB or MIME format limits.");
    struct Descriptor { QString name; qint64 offset; qint64 length; };
    QList<Descriptor> descriptors;
    QSet<QString> names;
    qint64 expectedOffset = 0;
    for (const QJsonValue &value : formats) {
        if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
        if (!value.isObject()) return fail(error, "A snapshot MIME descriptor is invalid.");
        const QJsonObject entry = value.toObject();
        Descriptor descriptor;
        if (!exactKeys(entry, {QStringLiteral("name"), QStringLiteral("offset"), QStringLiteral("length")})
            || !boundedString(entry.value(QStringLiteral("name")), &descriptor.name, 512)
            || descriptor.name.isEmpty() || names.contains(descriptor.name)
            || !integer(entry.value(QStringLiteral("offset")), 0, payloadBytes, &descriptor.offset)
            || !integer(entry.value(QStringLiteral("length")), 0, payloadBytes, &descriptor.length)
            || descriptor.offset != expectedOffset || descriptor.length > payloadBytes - expectedOffset)
            return fail(error, "A snapshot MIME descriptor is invalid.");
        expectedOffset += descriptor.length;
        names.insert(descriptor.name);
        descriptors.append(descriptor);
    }
    if (expectedOffset != payloadBytes) return fail(error, "The snapshot payload length is inconsistent.");
    QByteArray payload;
    if (!readBoundedFile(QDir(directory).filePath(QStringLiteral("payload.bin")),
                         MaxPayloadBytes, &payload, error, flag)) return false;
    if (payload.size() != payloadBytes
        || QCryptographicHash::hash(payload, QCryptographicHash::Sha256) != result.payloadSha256)
        return fail(error, "The snapshot payload digest does not match its manifest.");
    for (const Descriptor &descriptor : descriptors)
        result.mime.insert(descriptor.name, payload.mid(descriptor.offset, descriptor.length));
    result.manifestSha256 = QCryptographicHash::hash(json, QCryptographicHash::Sha256);
    if (!validateContent(result, error, flag)) return false;
    *snapshot = std::move(result);
    return true;
}

bool list(const QString &folder, Listing *listing, QString *error, const std::atomic_bool *flag)
{
    *listing = Listing{};
    if (!safePath(folder, false, error)) return false;
    if (!QFileInfo(folder).isDir()) return fail(error, "The exchange folder is no longer a directory.");
    QDirIterator iterator(folder, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                          QDirIterator::NoIteratorFlags);
    int inspected = 0;
    while (iterator.hasNext() && inspected < 2000 && listing->snapshots.size() < 200) {
        if (cancelled(flag)) return fail(error, "Folder sharing was cancelled.");
        iterator.next();
        ++inspected;
        const QFileInfo info = iterator.fileInfo();
        if (!isUuid(info.fileName())) continue;
        Snapshot snapshot;
        QString ignored;
        if (!info.isDir() || !read(folder, info.fileName(), &snapshot, &ignored, flag)) {
            ++listing->rejected;
            continue;
        }
        // Listing retains metadata only. Import always reads and revalidates the bundle.
        snapshot.mime.clear();
        listing->snapshots.append(std::move(snapshot));
    }
    listing->limited = iterator.hasNext();
    return !cancelled(flag) || fail(error, "Folder sharing was cancelled.");
}
}
