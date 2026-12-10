// input: Depends on LocalSaver.h, Qt serialization primitives, and clipboard item metadata/MIME payloads.
// output: Persistence, exact MIME, bounded source-icon/photo-card sizes, related privacy reads and external search.
// pos: Data-layer persistence implementation responsible for durable item storage and current-format reload.
// update: If I change, update this header block and my folder README.md.
// note: Preserve alias/pin metadata, avoid empty MIME payloads when rehydrating, and use shared card preview metrics.
//
// Created by ragdoll on 2021/5/24.
//

#include "LocalSaver.h"

#include "CardPreviewMetrics.h"
#include "ClipboardItemImageDecoder.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QScopedPointer>
#include <QScreen>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

#include "utils/MPasteSettings.h"
#include "utils/ThemeManager.h"
#include "utils/OcrService.h"

namespace {
constexpr quint32 kLocalSaverVersionV4 = 4;
const QString kLocalSaverMagicV4 = QStringLiteral("MPASTE_CLIP_V4");
constexpr quint32 kLocalSaverFlagsV4 = 0;
constexpr quint32 kLocalSaverVersionV5 = 5;
const QString kLocalSaverMagicV5 = QStringLiteral("MPASTE_CLIP_V5");
constexpr quint32 kLocalSaverFlagsV5 = 0;
constexpr quint32 kLocalSaverVersionV6 = 6;
const QString kLocalSaverMagicV6 = QStringLiteral("MPASTE_CLIP_V6");
constexpr quint32 kLocalSaverFlagsV6 = 0;
// V7 adds the source application's display name after `pinned`.
constexpr quint32 kLocalSaverVersionV7 = 7;
const QString kLocalSaverMagicV7 = QStringLiteral("MPASTE_CLIP_V7");
constexpr quint32 kLocalSaverFlagsV7 = 0;
// Header flag: a rich-text thumbnail drawn with its inline colours adapted to
// the card (ThumbnailBuilder). Without it the thumbnail predates that (dark
// page text could vanish on a dark card) and is drawn again from the HTML.
constexpr quint32 kFlagAdaptedRichTextThumbnail = 0x1;
// Header flag: the rich-text thumbnail is that HTML render. A save without one
// used to take a picture from another format instead (on Windows the source
// app's PNG of the selection), which then stood in for the text after a reload.
constexpr quint32 kFlagHtmlRichTextThumbnail = 0x2;
// Header flag: the rich-text thumbnail is at its full size. Reshaping one read
// back on a high-DPI screen (at a card scale other than 100%) used to draw it at
// half size into a corner, and a later save kept that.
constexpr quint32 kFlagFullSizeRichTextThumbnail = 0x4;
// Header flag: the rich-text thumbnail was drawn from cleaned HTML (no CF_HTML
// header, nothing after </html>; WPS on Linux sends both), with a bare <img src>
// read and its picture fitted whole rather than cut to a close-up.
constexpr quint32 kFlagCleanHtmlRichTextThumbnail = 0x8;
// Header flag: the rich-text thumbnail was drawn without the page's <style>
// contents (CSS written after a <!-- --> inside it, as Tencent Docs does, used
// to be drawn as text) and with tables fitted to the card.
constexpr quint32 kFlagNoStyleTextRichTextThumbnail = 0x40;
constexpr quint32 kRichTextThumbnailFlags =
    kFlagAdaptedRichTextThumbnail | kFlagHtmlRichTextThumbnail | kFlagFullSizeRichTextThumbnail
    | kFlagCleanHtmlRichTextThumbnail | kFlagNoStyleTextRichTextThumbnail;

// A link's thumbnail is its page's picture. Saving a link used to draw one from
// its address (a browser window with the site's initials), the same size as a
// page's picture; one without this flag is that drawing, and is left out.
constexpr quint32 kFlagLinkPagePicture = 0x10;

// Header flag: the rich-text thumbnail was drawn for the dark theme. Its text
// takes the theme's colour, so one drawn for the other theme (copied before
// the theme changed, as "Follow system" does each evening) is white on white
// or dark on dark: it is left out and drawn again.
constexpr quint32 kFlagDarkRichTextThumbnail = 0x20;

quint32 richTextThemeFlag() {
    return ThemeManager::instance()->isDark() ? kFlagDarkRichTextThumbnail : 0;
}

bool isCurrentRichTextThumbnail(quint32 flags) {
    return (flags & kRichTextThumbnailFlags) == kRichTextThumbnailFlags
        && (flags & kFlagDarkRichTextThumbnail) == richTextThemeFlag();
}

// Text saved from HTML that still had its CF_HTML header (WPS on Linux, before
// capture removed it) starts with "Version:0.9", "StartHTML:..." lines: the card
// counted them as its text and a search for "Version" found it.
QString withoutCfHtmlHeaderLines(const QString &text) {
    if (!text.startsWith(QStringLiteral("Version:")) || !text.left(400).contains(QStringLiteral("StartHTML:"))) {
        return text;
    }
    static const QRegularExpression headerLine(
        QStringLiteral(R"(^(?:(?:Version|StartHTML|EndHTML|StartFragment|EndFragment|StartSelection|EndSelection|SourceURL):[^\n]*\n?)+)"));
    QString rest = text;
    rest.remove(headerLine);
    return rest.trimmed();
}

bool isKnownFormat(const QString &magic, quint32 version) {
    return (magic == kLocalSaverMagicV7 && version == kLocalSaverVersionV7)
        || (magic == kLocalSaverMagicV6 && version == kLocalSaverVersionV6)
        || (magic == kLocalSaverMagicV5 && version == kLocalSaverVersionV5)
        || (magic == kLocalSaverMagicV4 && version == kLocalSaverVersionV4);
}

// Forward declaration — defined below the anonymous namespace.
qreal maxThumbnailDevicePixelRatio();

bool hasMeaningfulMimeData(const QMimeData *mimeData) {
    if (!mimeData) {
        return false;
    }

    if (mimeData->hasText() && !mimeData->text().isEmpty()) {
        return true;
    }
    if (mimeData->hasHtml() && !mimeData->html().isEmpty()) {
        return true;
    }
    if (mimeData->hasUrls() && !mimeData->urls().isEmpty()) {
        return true;
    }
    if (mimeData->hasColor()) {
        return true;
    }
    if (mimeData->hasImage()) {
        const QVariant imageData = mimeData->imageData();
        if (imageData.isValid() && !imageData.isNull()) {
            return true;
        }
    }
    for (const QString &format : mimeData->formats()) {
        if (!mimeData->data(format).isEmpty()) {
            return true;
        }
    }
    return false;
}

ClipboardItem finalizeLoadedItem(const QPixmap &icon,
                                 const QDateTime &time,
                                 const QString &name,
                                 const QPixmap &favicon,
                                 const QString &title,
                                 const QString &url,
                                 const QString &alias,
                                 bool pinned,
                                 QMimeData *mimeData) {
    if (!hasMeaningfulMimeData(mimeData) || name.isEmpty()) {
        delete mimeData;
        return ClipboardItem();
    }

    ClipboardItem item(icon, mimeData);
    delete mimeData;
    item.setName(name);
    item.setFavicon(favicon);
    item.setTime(time);
    item.setTitle(title);
    item.setUrl(url);
    item.setAlias(alias);
    item.setPinned(pinned);
    return item;
}

bool readCurrentFormatPrefix(QDataStream &in, quint32 &flags, quint32 &version) {
    QString magic;
    in >> magic >> version >> flags;
    return in.status() == QDataStream::Ok && isKnownFormat(magic, version);
}

struct CurrentFormatHeader {
    QDateTime time;
    QString name;
    QPixmap icon;
    QPixmap favicon;
    QString title;
    QString url;
    QString alias;
    bool pinned = false;
    QString sourceApp;
    quint32 contentType = 0;
    QString normalizedText;
    QList<QUrl> normalizedUrls;
    QByteArray fingerprint;
    QPixmap thumbnail;
    quint64 mimeDataOffset = 0;
    quint32 flags = kLocalSaverFlagsV7;
};

bool readCurrentFormatHeader(QDataStream &in, quint32 version, CurrentFormatHeader &header) {
    in >> header.time >> header.name >> header.icon >> header.favicon >> header.title >> header.url;
    if (version >= kLocalSaverVersionV5) {
        in >> header.alias;
        if (version >= kLocalSaverVersionV6) {
            in >> header.pinned;
            if (version >= kLocalSaverVersionV7) {
                in >> header.sourceApp;
            }
        }
    }
    quint32 normalizedUrlCount = 0;
    in >> header.contentType >> header.normalizedText >> normalizedUrlCount;
    header.normalizedUrls.clear();
    // The count is untrusted: no reserve, and stop at the first failed read
    // so a corrupt one cannot spin through billions of empty entries.
    for (quint32 i = 0; i < normalizedUrlCount && in.status() == QDataStream::Ok; ++i) {
        QString urlStr;
        in >> urlStr;
        if (in.status() != QDataStream::Ok) {
            break;
        }
        header.normalizedUrls << QUrl(urlStr);
    }
    in >> header.fingerprint >> header.thumbnail >> header.mimeDataOffset;
    header.normalizedText = withoutCfHtmlHeaderLines(header.normalizedText);
    // QDataStream does not preserve QPixmap devicePixelRatio.
    // Restore it so thumbnails render crisply on high-DPI screens.
    if (!header.thumbnail.isNull() && header.thumbnail.devicePixelRatio() == 1.0) {
        const qreal dpr = maxThumbnailDevicePixelRatio();
        if (dpr > 1.0) {
            header.thumbnail.setDevicePixelRatio(dpr);
        }
    }
    return in.status() == QDataStream::Ok && !header.name.isEmpty();
}

qint64 writeCurrentFormatHeader(QDataStream &out, const CurrentFormatHeader &header, quint64 mimeDataOffsetPlaceholder = 0) {
    out << kLocalSaverMagicV7 << kLocalSaverVersionV7 << header.flags;
    out << header.time << header.name << header.icon << header.favicon << header.title << header.url;
    out << header.alias << header.pinned << header.sourceApp;
    out << header.contentType << header.normalizedText;
    out << quint32(header.normalizedUrls.size());
    for (const QUrl &url : header.normalizedUrls) {
        out << url.toString(QUrl::FullyEncoded);
    }
    out << header.fingerprint;
    out << header.thumbnail;
    const qint64 mimeOffsetPos = out.device() ? out.device()->pos() : -1;
    out << mimeDataOffsetPlaceholder;
    return mimeOffsetPos;
}

bool isCurrentFormatDevice(QIODevice *device) {
    if (!device || !device->isOpen()) {
        return false;
    }

    const qint64 originalPos = device->pos();
    QDataStream in(device);
    QString magic;
    quint32 version = 0;
    in >> magic >> version;
    const bool isCurrent = in.status() == QDataStream::Ok && isKnownFormat(magic, version);
    device->seek(originalPos);
    return isCurrent;
}

qreal maxThumbnailDevicePixelRatio() {
    qreal maxDpr = 1.0;
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        if (screen) {
            maxDpr = qMax(maxDpr, screen->devicePixelRatio());
        }
    }
    return maxDpr;
}

// The preview area at the current card scale, in pixels: what ThumbnailBuilder
// renders, so a thumbnail read back is not shrunk to 100% and blurred on a larger card.
QSize currentPreviewPixelSize(qreal dpr) {
    return cardPreviewSize(MPasteSettings::getInst()->getItemScale()) * dpr;
}

QPixmap buildCardThumbnailPixmap(const QPixmap &fullImage) {
    if (fullImage.isNull()) {
        return QPixmap();
    }

    const qreal thumbnailDpr = maxThumbnailDevicePixelRatio();
    const QSize pixelTargetSize = currentPreviewPixelSize(thumbnailDpr);
    if (!pixelTargetSize.isValid()) {
        return fullImage;
    }

    QPixmap thumbnail = QPixmap::fromImage(cardPictureThumbnail(fullImage.toImage(), pixelTargetSize));
    if (thumbnail.isNull()) {
        return QPixmap();
    }
    thumbnail.setDevicePixelRatio(thumbnailDpr);
    return thumbnail;
}

bool shouldSkipImageSizeProbeFormat(const QString &format) {
    const QString lower = format.toLower();
    return lower.startsWith(QStringLiteral("text/"))
        || lower.contains(QStringLiteral("html"))
        || lower.contains(QStringLiteral("plain"))
        || lower.contains(QStringLiteral("xml"))
        || lower.contains(QStringLiteral("json"))
        || lower.contains(QStringLiteral("url"))
        || lower.contains(QStringLiteral("uri"))
        || lower.contains(QStringLiteral("descriptor"))
        || lower.contains(QStringLiteral("gvml"))
        || lower.contains(QStringLiteral("rtf"))
        || lower.contains(QStringLiteral("rich text"));
}

QSize probeImageSizeFromBytes(const QByteArray &data) {
    if (data.isEmpty()) {
        return {};
    }

    QBuffer buffer;
    buffer.setData(data);
    if (!buffer.open(QIODevice::ReadOnly)) {
        return {};
    }

    QImageReader reader(&buffer);
    reader.setDecideFormatFromContent(true);
    return reader.size();
}

QSize probeImageSizeFromMimeData(const QMimeData *mimeData) {
    if (!mimeData) {
        return {};
    }

    const QStringList formats = mimeData->formats();
    for (const QString &format : formats) {
        if (format.startsWith(QStringLiteral("application/x-qt-windows-mime;value=\""))) {
            const QSize size = probeImageSizeFromBytes(mimeData->data(format));
            if (size.isValid()) {
                return size;
            }
        }
    }

    for (const QString &format : ContentClassifier::commonImageFormats()) {
        if (mimeData->hasFormat(format)) {
            const QSize size = probeImageSizeFromBytes(mimeData->data(format));
            if (size.isValid()) {
                return size;
            }
        }
    }

    for (const QString &format : formats) {
        if (shouldSkipImageSizeProbeFormat(format)) {
            continue;
        }

        const QSize size = probeImageSizeFromBytes(mimeData->data(format));
        if (size.isValid()) {
            return size;
        }
    }

    const QVariant imageData = mimeData->imageData();
    if (imageData.canConvert<QPixmap>()) {
        const QPixmap pixmap = qvariant_cast<QPixmap>(imageData);
        if (!pixmap.isNull()) {
            return pixmap.size();
        }
    }
    if (imageData.canConvert<QImage>()) {
        const QImage image = qvariant_cast<QImage>(imageData);
        if (!image.isNull()) {
            return image.size();
        }
    }

    return {};
}

// The MIME offset is the header's last field, so the 8 bytes before the
// section hold the section's own position. An item read before its header was
// written again (its thumbnail drawn again, an alias set) holds the old
// position, which now points into the header: the header is then read again
// for the current one. Seeks the file there; false if neither checks out.
bool seekToMimeSection(QFile &file, quint64 offset, quint64 *resolved = nullptr,
                       bool allowHeaderFallback = true) {
    auto holdsOwnPosition = [&file](quint64 candidate) {
        if (candidate < sizeof(quint64) || candidate > static_cast<quint64>(file.size())
            || !file.seek(static_cast<qint64>(candidate - sizeof(quint64)))) {
            return false;
        }
        QDataStream in(&file);
        quint64 stored = 0;
        in >> stored;
        return in.status() == QDataStream::Ok && stored == candidate;
    };
    quint64 actual = offset;
    if (!holdsOwnPosition(actual)) {
        if (!allowHeaderFallback) return false;
        if (!file.seek(0)) {
            return false;
        }
        QDataStream in(&file);
        quint32 flags = 0;
        quint32 version = 0;
        CurrentFormatHeader header;
        if (!readCurrentFormatPrefix(in, flags, version) || !readCurrentFormatHeader(in, version, header)
            || !holdsOwnPosition(header.mimeDataOffset)) {
            return false;
        }
        actual = header.mimeDataOffset;
    }
    if (resolved) {
        *resolved = actual;
    }
    return file.seek(static_cast<qint64>(actual));
}

QSize probeImageSizeFromMimeSection(const QString &filePath, quint64 offset) {
    if (filePath.isEmpty()) {
        return {};
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    if (!seekToMimeSection(file, offset)) {
        file.close();
        return {};
    }

    QDataStream in(&file);
    quint32 formatCount = 0;
    in >> formatCount;
    if (in.status() != QDataStream::Ok) {
        file.close();
        return {};
    }

    QList<QByteArray> uniqueBlobs;
    for (quint32 i = 0; i < formatCount; ++i) {
        QString format;
        quint32 dataIndex = 0;
        QByteArray data;
        in >> format >> dataIndex >> data;
        // The writer hands out indexes densely, so entry i never points past i.
        // A larger one is corruption, and would otherwise size the blob list.
        if (dataIndex > i) {
            in.setStatus(QDataStream::ReadCorruptData);
        }
        if (in.status() != QDataStream::Ok) {
            file.close();
            return {};
        }

        QByteArray payload = data;
        if (!data.isEmpty()) {
            while (uniqueBlobs.size() <= static_cast<int>(dataIndex)) {
                uniqueBlobs.append(QByteArray());
            }
            uniqueBlobs[dataIndex] = data;
        } else if (static_cast<int>(dataIndex) < uniqueBlobs.size()) {
            payload = uniqueBlobs[dataIndex];
        }

        if (shouldSkipImageSizeProbeFormat(format)) {
            continue;
        }

        const QSize size = probeImageSizeFromBytes(payload);
        if (size.isValid()) {
            file.close();
            return size;
        }
    }

    file.close();
    return {};
}

bool formatMayContainSearchText(const QString &format) {
    const QString lower = format.toLower();
    return lower.startsWith(QStringLiteral("text/"))
        || lower.contains(QStringLiteral("html"))
        || lower.contains(QStringLiteral("plain"))
        || lower.contains(QStringLiteral("xml"))
        || lower.contains(QStringLiteral("json"))
        || lower.contains(QStringLiteral("url"))
        || lower.contains(QStringLiteral("uri"))
        || lower.contains(QStringLiteral("descriptor"))
        || lower.contains(QStringLiteral("ksdocclipboard"))
        || lower.contains(QStringLiteral("rich text"));
}

bool formatContainsHtml(const QString &format) {
    return format.toLower().contains(QStringLiteral("html"));
}

enum class StoredPlainEncoding { Utf8, Utf16Le, Utf16Be, Utf16Bom, Unsupported };

StoredPlainEncoding storedPlainEncoding(const QString &format);
bool payloadContainsKeyword(const QByteArray &data, const QString &lowerKeyword,
                            StoredPlainEncoding encoding = StoredPlainEncoding::Unsupported);

bool scanMimeBlob(QFile &file, quint64 offset, quint32 size, const QString &keyword,
                  bool stripHtml, bool *readSucceeded,
                  const std::atomic_bool *cancelled = nullptr,
                  const QString *externalFormat = nullptr) {
    const qint64 restorePosition = file.pos();
    if (!file.seek(static_cast<qint64>(offset))) {
        *readSucceeded = false;
        return false;
    }

    constexpr qint64 kChunkSize = 64 * 1024;
    QByteArray bytes;
    bytes.reserve(kChunkSize);
    qint64 remaining = size;
    QByteArray searchableTail;
    const qint64 overlap = qMax<qint64>(8, keyword.toUtf8().size() + keyword.size() * 2LL + 8);
    bool insideTag = false;
    bool insideComment = false;
    bool commentOpenCandidate = false;
    int commentOpenIndex = 0;
    int commentClosingDashes = 0;
    bool utf16 = false;
    bool utf16BigEndian = false;
    StoredPlainEncoding searchEncoding = StoredPlainEncoding::Unsupported;
    ushort quoteCharacter = 0;
    bool encodingChecked = false;

    while (remaining > 0) {
        if (cancelled && cancelled->load()) {
            *readSucceeded = false;
            file.seek(restorePosition);
            return false;
        }
        const qint64 requested = qMin(kChunkSize, remaining);
        bytes = file.read(requested);
        if (bytes.size() != requested) {
            *readSucceeded = false;
            file.seek(restorePosition);
            return false;
        }
        remaining -= bytes.size();

        if (!encodingChecked) {
            const StoredPlainEncoding declared = externalFormat
                ? storedPlainEncoding(*externalFormat) : StoredPlainEncoding::Unsupported;
            const bool littleEndianBom = externalFormat
                && bytes.startsWith(QByteArray::fromHex("fffe"));
            const bool bigEndianBom = externalFormat
                && bytes.startsWith(QByteArray::fromHex("feff"));
            if ((littleEndianBom && declared == StoredPlainEncoding::Utf16Be)
                || (bigEndianBom && declared == StoredPlainEncoding::Utf16Le)
                || (declared == StoredPlainEncoding::Utf16Bom && !littleEndianBom && !bigEndianBom)) {
                *readSucceeded = false;
                file.seek(restorePosition);
                return false;
            }
            if (littleEndianBom || bigEndianBom
                || declared == StoredPlainEncoding::Utf16Le
                || declared == StoredPlainEncoding::Utf16Be) {
                utf16 = true;
                utf16BigEndian = bigEndianBom || declared == StoredPlainEncoding::Utf16Be;
                if (littleEndianBom || bigEndianBom) bytes.remove(0, 2);
            } else {
                const int probeLength = qMin(bytes.size(), 8);
                int oddNullBytes = 0;
                for (int index = 1; index < probeLength; index += 2)
                    if (bytes.at(index) == '\0') ++oddNullBytes;
                const int probedPairs = probeLength / 2;
                utf16 = probedPairs >= 2 && oddNullBytes * 2 >= probedPairs;
            }
            if (externalFormat && utf16) {
                searchEncoding = utf16BigEndian ? StoredPlainEncoding::Utf16Be
                                               : StoredPlainEncoding::Utf16Le;
            }
            encodingChecked = true;
        }
        // Fixed even-sized reads and a two-byte BOM keep UTF-16 code units
        // aligned. An odd final byte is an incomplete stored code unit.
        if (externalFormat && utf16 && bytes.size() % 2 != 0) {
            *readSucceeded = false;
            file.seek(restorePosition);
            return false;
        }

        if (!stripHtml) {
            searchableTail.append(bytes);
            if (payloadContainsKeyword(searchableTail, keyword, searchEncoding)) {
                file.seek(restorePosition);
                return true;
            }
            qint64 bytesToKeep = qMin<qint64>(overlap, searchableTail.size());
            if (utf16) bytesToKeep -= bytesToKeep % 2;
            if (searchableTail.size() > bytesToKeep)
                searchableTail.remove(0, searchableTail.size() - static_cast<int>(bytesToKeep));
            continue;
        }

        QByteArray visibleText;
        const auto processHtmlCodeUnit = [&](ushort codeUnit, const char *encodedUnit, int encodedSize) {
            if (insideTag) {
                if (insideComment) {
                    if (codeUnit == '-') {
                        if (commentClosingDashes < 2) ++commentClosingDashes;
                    } else if (codeUnit == '>' && commentClosingDashes == 2) {
                        insideComment = false;
                        insideTag = false;
                        commentClosingDashes = 0;
                    } else {
                        commentClosingDashes = 0;
                    }
                    return;
                }

                static constexpr ushort commentOpening[] = {'!', '-', '-'};
                if (commentOpenCandidate) {
                    if (codeUnit == commentOpening[commentOpenIndex]) {
                        ++commentOpenIndex;
                        if (commentOpenIndex == 3) {
                            insideComment = true;
                            commentOpenCandidate = false;
                            commentOpenIndex = 0;
                        }
                        return;
                    }
                    commentOpenCandidate = false;
                }

                if (quoteCharacter != 0) {
                    if (codeUnit == quoteCharacter) quoteCharacter = 0;
                } else if (codeUnit == '"' || codeUnit == '\'') {
                    quoteCharacter = codeUnit;
                } else if (codeUnit == '>') {
                    insideTag = false;
                }
                return;
            }

            if (codeUnit == '<') {
                insideTag = true;
                quoteCharacter = 0;
                commentOpenCandidate = true;
                commentOpenIndex = 0;
                return;
            }

            visibleText.append(encodedUnit, encodedSize);
        };
        if (utf16) {
            const int evenLength = bytes.size() - (bytes.size() % 2);
            for (int index = 0; index + 1 < evenLength; index += 2) {
                const ushort first = static_cast<unsigned char>(bytes.at(index));
                const ushort second = static_cast<unsigned char>(bytes.at(index + 1));
                const ushort codeUnit = utf16BigEndian ? (first << 8) | second : first | (second << 8);
                processHtmlCodeUnit(codeUnit, bytes.constData() + index, 2);
            }
        } else {
            for (int index = 0; index < bytes.size(); ++index) {
                processHtmlCodeUnit(static_cast<unsigned char>(bytes.at(index)), bytes.constData() + index, 1);
            }
        }

        searchableTail.append(visibleText);
        if (payloadContainsKeyword(searchableTail, keyword, searchEncoding)) {
            file.seek(restorePosition);
            return true;
        }
        qint64 bytesToKeep = qMin<qint64>(overlap, searchableTail.size());
        if (utf16) bytesToKeep -= bytesToKeep % 2;
        if (searchableTail.size() > bytesToKeep)
            searchableTail.remove(0, searchableTail.size() - static_cast<int>(bytesToKeep));
    }

    if (!file.seek(restorePosition)) *readSucceeded = false;
    return false;
}

bool payloadContainsKeyword(const QByteArray &data, const QString &lowerKeyword,
                            StoredPlainEncoding encoding) {
    if (data.isEmpty() || lowerKeyword.isEmpty()) {
        return false;
    }

    if (encoding == StoredPlainEncoding::Utf16Le || encoding == StoredPlainEncoding::Utf16Be) {
        QString text;
        text.reserve(data.size() / 2);
        for (int index = 0; index + 1 < data.size(); index += 2) {
            const ushort first = static_cast<unsigned char>(data.at(index));
            const ushort second = static_cast<unsigned char>(data.at(index + 1));
            const ushort codeUnit = encoding == StoredPlainEncoding::Utf16Be
                ? (first << 8) | second : first | (second << 8);
            text.append(QChar(codeUnit));
        }
        return text.toLower().contains(lowerKeyword);
    }

    const QByteArray keywordUtf8 = lowerKeyword.toUtf8();
    if (!keywordUtf8.isEmpty() && data.toLower().contains(keywordUtf8)) {
        return true;
    }

    const QString utf8Text = QString::fromUtf8(data);
    if (!utf8Text.isEmpty() && utf8Text.toLower().contains(lowerKeyword)) {
        return true;
    }

    if (data.size() % 2 == 0) {
        const QString utf16Text = QString::fromUtf16(
            reinterpret_cast<const char16_t *>(data.constData()), data.size() / 2);
        if (!utf16Text.isEmpty() && utf16Text.toLower().contains(lowerKeyword)) {
            return true;
        }
    }

    return false;
}

bool skipBytes(QIODevice *device, qint64 bytes) {
    if (!device || bytes <= 0) {
        return true;
    }

    if (!device->isSequential()) {
        return device->seek(device->pos() + bytes);
    }

    constexpr qint64 kChunkSize = 64 * 1024;
    QByteArray buffer;
    buffer.resize(static_cast<int>(kChunkSize));
    qint64 remaining = bytes;
    while (remaining > 0) {
        const qint64 toRead = qMin(remaining, kChunkSize);
        const qint64 read = device->read(buffer.data(), toRead);
        if (read <= 0) {
            return false;
        }
        remaining -= read;
    }
    return true;
}

bool readByteArrayWithLimit(QDataStream &in, quint32 maxBytes, QByteArray *out) {
    quint32 size = 0;
    in >> size;
    if (in.status() != QDataStream::Ok) {
        return false;
    }

    QIODevice *device = in.device();
    if (!device) {
        in.setStatus(QDataStream::ReadCorruptData);
        return false;
    }

    // QDataStream encodes a null QByteArray as 0xFFFFFFFF and an empty
    // one as size 0.  Both mean "no data for this entry".
    if (size == 0 || size == 0xFFFFFFFF) {
        if (out) {
            out->clear();
        }
        return true;
    }

    if (!out || maxBytes == 0) {
        if (!skipBytes(device, size)) {
            in.setStatus(QDataStream::ReadCorruptData);
            return false;
        }
        return true;
    }

    if (maxBytes > 0 && size > maxBytes) {
        if (out) {
            out->clear();
        }
        if (!skipBytes(device, size)) {
            in.setStatus(QDataStream::ReadCorruptData);
            return false;
        }
        return true;
    }

    out->resize(static_cast<int>(size));
    if (in.readRawData(out->data(), static_cast<int>(size)) != static_cast<int>(size)) {
        in.setStatus(QDataStream::ReadCorruptData);
        return false;
    }
    return true;
}

// Validate the QString allocation before letting QDataStream materialize a
// format name. MIME payload bytes remain on disk, including deduplicated blobs.
bool readBoundedMimeHeader(QDataStream &in, QIODevice &file, QString &format,
                           quint32 &dataIndex, quint32 &dataSize) {
    const qint64 entryPosition = file.pos();
    quint32 stringBytes = 0;
    in >> stringBytes;
    constexpr quint32 kMaxFormatBytes = 8192;
    if (in.status() != QDataStream::Ok || stringBytes == 0
        || stringBytes > kMaxFormatBytes || stringBytes % 2 != 0
        || static_cast<qint64>(stringBytes) + 8 > file.size() - file.pos()
        || !file.seek(entryPosition)) return false;
    in >> format >> dataIndex >> dataSize;
    return in.status() == QDataStream::Ok && !format.isEmpty();
}

StoredPlainEncoding storedPlainEncoding(const QString &format) {
    const QStringList parts = format.split(QLatin1Char(';'));
    for (int index = 1; index < parts.size(); ++index) {
        const QString parameter = parts.at(index).trimmed();
        const int equals = parameter.indexOf(QLatin1Char('='));
        if (equals < 0 || parameter.left(equals).trimmed().compare(
                QStringLiteral("charset"), Qt::CaseInsensitive) != 0) continue;
        QString charset = parameter.mid(equals + 1).trimmed().toLower();
        if (charset.startsWith(QLatin1Char('"')) && charset.endsWith(QLatin1Char('"')))
            charset = charset.mid(1, charset.size() - 2);
        if (charset == QStringLiteral("utf-8") || charset == QStringLiteral("utf8"))
            return StoredPlainEncoding::Utf8;
        if (charset == QStringLiteral("utf-16le")) return StoredPlainEncoding::Utf16Le;
        if (charset == QStringLiteral("utf-16be")) return StoredPlainEncoding::Utf16Be;
        if (charset == QStringLiteral("utf-16")) return StoredPlainEncoding::Utf16Bom;
        return StoredPlainEncoding::Unsupported;
    }
    return StoredPlainEncoding::Utf8;
}

LocalSaver::PlainTextReadResult decodeBoundedPlain(
    QFile &file, quint64 offset, quint32 size, StoredPlainEncoding encoding,
    qint64 maxUtf8Bytes, const std::atomic_bool *cancelled) {
    LocalSaver::PlainTextReadResult result;
    result.sourcePayloadBytes = size;
    if (!file.seek(static_cast<qint64>(offset))) return result;
    // Two input bytes per output byte cover UTF-16 ASCII, plus one scalar/BOM.
    const qint64 wanted = qMin<qint64>(size, maxUtf8Bytes * 2 + 8);
    QByteArray bytes;
    bytes.reserve(static_cast<int>(wanted));
    while (bytes.size() < wanted) {
        if (cancelled && cancelled->load()) {
            result.status = LocalSaver::PlainTextReadStatus::Cancelled;
            return result;
        }
        const qint64 count = qMin<qint64>(16384, wanted - bytes.size());
        const QByteArray chunk = file.read(count);
        if (chunk.size() != count) return result;
        bytes.append(chunk);
    }

    int position = 0;
    if (bytes.startsWith(QByteArray::fromHex("fffe"))) {
        if (encoding == StoredPlainEncoding::Utf16Be) return result;
        encoding = StoredPlainEncoding::Utf16Le;
        position = 2;
    } else if (bytes.startsWith(QByteArray::fromHex("feff"))) {
        if (encoding == StoredPlainEncoding::Utf16Le) return result;
        encoding = StoredPlainEncoding::Utf16Be;
        position = 2;
    } else if (encoding == StoredPlainEncoding::Utf16Bom && size > 0) {
        result.status = LocalSaver::PlainTextReadStatus::UnsupportedEncoding;
        return result;
    } else if (encoding == StoredPlainEncoding::Utf8
               && bytes.startsWith(QByteArray::fromHex("efbbbf"))) {
        position = 3;
    }

    QString text;
    qint64 outputBytes = 0;
    while (position < bytes.size()) {
        if (cancelled && cancelled->load()) {
            result.status = LocalSaver::PlainTextReadStatus::Cancelled;
            return result;
        }
        if (outputBytes == maxUtf8Bytes) break;
        uint scalar = 0;
        int inputBytes = 0;
        if (encoding == StoredPlainEncoding::Utf8) {
            const auto lead = static_cast<unsigned char>(bytes.at(position));
            if (lead < 0x80) { scalar = lead; inputBytes = 1; }
            else if (lead >= 0xc2 && lead <= 0xdf) { scalar = lead & 0x1f; inputBytes = 2; }
            else if (lead >= 0xe0 && lead <= 0xef) { scalar = lead & 0x0f; inputBytes = 3; }
            else if (lead >= 0xf0 && lead <= 0xf4) { scalar = lead & 0x07; inputBytes = 4; }
            else return result;
            if (position + inputBytes > bytes.size()) return result;
            for (int index = 1; index < inputBytes; ++index) {
                const auto next = static_cast<unsigned char>(bytes.at(position + index));
                if ((next & 0xc0) != 0x80) return result;
                scalar = (scalar << 6) | (next & 0x3f);
            }
            const uint minimum[] = {0, 0, 0x80, 0x800, 0x10000};
            if (scalar < minimum[inputBytes] || scalar > 0x10ffff
                || (scalar >= 0xd800 && scalar <= 0xdfff)) return result;
        } else {
            if (position + 2 > bytes.size()) return result;
            const auto codeUnitAt = [&bytes, encoding](int at) -> uint {
                const uint first = static_cast<unsigned char>(bytes.at(at));
                const uint second = static_cast<unsigned char>(bytes.at(at + 1));
                return encoding == StoredPlainEncoding::Utf16Be
                    ? (first << 8) | second : first | (second << 8);
            };
            scalar = codeUnitAt(position);
            inputBytes = 2;
            if (scalar >= 0xd800 && scalar <= 0xdbff) {
                if (position + 4 > bytes.size()) return result;
                const uint low = codeUnitAt(position + 2);
                if (low < 0xdc00 || low > 0xdfff) return result;
                scalar = 0x10000 + ((scalar - 0xd800) << 10) + low - 0xdc00;
                inputBytes = 4;
            } else if (scalar >= 0xdc00 && scalar <= 0xdfff) return result;
        }
        const int encodedBytes = scalar < 0x80 ? 1
            : scalar < 0x800 ? 2 : scalar < 0x10000 ? 3 : 4;
        if (outputBytes + encodedBytes > maxUtf8Bytes) break;
        if (scalar < 0x10000) text.append(QChar(static_cast<ushort>(scalar)));
        else {
            scalar -= 0x10000;
            text.append(QChar(static_cast<ushort>(0xd800 + (scalar >> 10))));
            text.append(QChar(static_cast<ushort>(0xdc00 + (scalar & 0x3ff))));
        }
        outputBytes += encodedBytes;
        position += inputBytes;
    }
    result.status = LocalSaver::PlainTextReadStatus::Ok;
    result.text = text;
    result.truncated = static_cast<quint64>(position) < size;
    return result;
}

} // namespace

bool LocalSaver::mimeFormatNames(const QString &filePath, quint64 offset, QStringList *formats) {
    if (!formats) {
        return false;
    }
    formats->clear();
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly) || !seekToMimeSection(file, offset)) {
        return false;
    }

    QDataStream in(&file);
    quint32 count = 0;
    in >> count;
    QStringList names;
    for (quint32 index = 0; index < count && in.status() == QDataStream::Ok; ++index) {
        QString format;
        quint32 dataIndex = 0;
        in >> format >> dataIndex;
        if (format.isEmpty() || dataIndex > index
            || !readByteArrayWithLimit(in, 0, nullptr)) {
            return false;
        }
        if (file.pos() > file.size()) {
            return false;
        }
        names.append(format);
    }
    if (in.status() != QDataStream::Ok) {
        return false;
    }
    *formats = names;
    return true;
}

LocalSaver::PlainTextReadResult LocalSaver::readPlainTextBounded(
    const QString &filePath, quint64 mimeOffset, qint64 maxUtf8Bytes,
    const std::atomic_bool *cancelled) {
    PlainTextReadResult failure;
    if (cancelled && cancelled->load()) {
        failure.status = PlainTextReadStatus::Cancelled;
        return failure;
    }
    if (filePath.isEmpty() || maxUtf8Bytes < 1 || maxUtf8Bytes > 65536) return failure;
    QFile file(filePath);
    // External readers reject a stale offset. Header fallback creates GUI fields.
    if (!file.open(QIODevice::ReadOnly)
        || !seekToMimeSection(file, mimeOffset, nullptr, false)) return failure;
    QDataStream in(&file);
    quint32 count = 0;
    in >> count;
    constexpr quint32 kMaxMimeFormats = 4096;
    if (in.status() != QDataStream::Ok || count > kMaxMimeFormats
        || static_cast<qint64>(count) > (file.size() - file.pos()) / 12) return failure;
    struct BlobLocation { quint64 offset = 0; quint32 size = 0; };
    QList<BlobLocation> blobs;
    bool unsupportedPlain = false;
    for (quint32 index = 0; index < count; ++index) {
        if (cancelled && cancelled->load()) {
            failure.status = PlainTextReadStatus::Cancelled;
            return failure;
        }
        QString format;
        quint32 dataIndex = 0, dataSize = 0;
        if (!readBoundedMimeHeader(in, file, format, dataIndex, dataSize)
            || dataIndex > index) return failure;
        while (blobs.size() <= static_cast<int>(dataIndex)) blobs.append(BlobLocation{});
        if (dataSize != 0 && dataSize != 0xffffffff) {
            if (static_cast<qint64>(dataSize) > file.size() - file.pos()) return failure;
            blobs[static_cast<int>(dataIndex)] = {static_cast<quint64>(file.pos()), dataSize};
            if (!skipBytes(&file, dataSize)) return failure;
        }
        if (format.section(QLatin1Char(';'), 0, 0).trimmed().compare(
                QStringLiteral("text/plain"), Qt::CaseInsensitive) != 0) continue;
        const StoredPlainEncoding encoding = storedPlainEncoding(format);
        if (encoding == StoredPlainEncoding::Unsupported) {
            unsupportedPlain = true;
            continue;
        }
        const BlobLocation blob = blobs.at(static_cast<int>(dataIndex));
        if (blob.size == 0) {
            PlainTextReadResult empty;
            empty.status = PlainTextReadStatus::Ok;
            return empty;
        }
        return decodeBoundedPlain(file, blob.offset, blob.size, encoding,
                                  maxUtf8Bytes, cancelled);
    }
    failure.status = unsupportedPlain ? PlainTextReadStatus::UnsupportedEncoding
                                     : PlainTextReadStatus::NoPlainText;
    return failure;
}

LocalSaver::PlainTextReadResult LocalSaver::readRelatedPlainTextBounded(
    const QString &filePath, quint64 mimeOffset, qint64 maxUtf8Bytes,
    const std::atomic_bool *cancelled) {
    PlainTextReadResult failure;
    const auto stopped = [&] { return cancelled && cancelled->load(); };
    if (stopped()) {
        failure.status = PlainTextReadStatus::Cancelled;
        return failure;
    }
    if (filePath.isEmpty() || maxUtf8Bytes < 1 || maxUtf8Bytes > 2048) return failure;
    const QFileInfo before(filePath);
    QFile file(filePath);
    if (!before.isFile() || !file.open(QIODevice::ReadOnly)
        || !seekToMimeSection(file, mimeOffset, nullptr, false)) return failure;
    QDataStream in(&file);
    quint32 count = 0;
    in >> count;
    constexpr quint32 MaxFormats = 4096;
    constexpr qint64 MaxDirectoryBytes = 1024 * 1024;
    if (in.status() != QDataStream::Ok || count > MaxFormats
        || static_cast<qint64>(count) > (file.size() - file.pos()) / 12) return failure;
    struct BlobLocation { quint64 offset = 0; quint32 size = 0; };
    struct PlainLocation { BlobLocation blob; StoredPlainEncoding encoding; };
    QList<BlobLocation> blobs;
    QList<PlainLocation> plainLocations;
    QSet<QString> formats;
    qint64 directoryBytes = 0;
    bool unsupportedPlain = false;
    for (quint32 index = 0; index < count; ++index) {
        if (stopped()) {
            failure.status = PlainTextReadStatus::Cancelled;
            return failure;
        }
        QString format;
        quint32 dataIndex = 0, dataSize = 0;
        const qint64 start = file.pos();
        if (!readBoundedMimeHeader(in, file, format, dataIndex, dataSize)) return failure;
        directoryBytes += file.pos() - start;
        const QString normalized = format.trimmed().toLower();
        if (directoryBytes > MaxDirectoryBytes || formats.contains(normalized)
            || dataIndex > static_cast<quint32>(blobs.size())) return failure;
        formats.insert(normalized);
        const bool hasPayload = dataSize != 0 && dataSize != 0xffffffff;
        if (hasPayload && (dataIndex < static_cast<quint32>(blobs.size())
            || static_cast<qint64>(dataSize) > file.size() - file.pos())) return failure;
        if (dataIndex == static_cast<quint32>(blobs.size()))
            blobs.append({static_cast<quint64>(file.pos()), hasPayload ? dataSize : 0});
        const BlobLocation blob = blobs.at(static_cast<int>(dataIndex));
        if (hasPayload && !skipBytes(&file, dataSize)) return failure;
        const qint64 nextEntry = file.pos();

        QString marker = format.section(QLatin1Char(';'), 0, 0).trimmed();
        if (marker.compare(QStringLiteral("application/x-qt-windows-mime"), Qt::CaseInsensitive) == 0) {
            marker.clear();
            const QStringList parameters = format.split(QLatin1Char(';'));
            for (int parameter = 1; parameter < parameters.size(); ++parameter) {
                const QString part = parameters.at(parameter).trimmed();
                const int equals = part.indexOf(QLatin1Char('='));
                if (equals < 0 || part.left(equals).trimmed().compare(
                        QStringLiteral("value"), Qt::CaseInsensitive) != 0) continue;
                if (!marker.isEmpty()) return failure;
                marker = part.mid(equals + 1).trimmed();
                if (marker.startsWith(QLatin1Char('"')) && marker.endsWith(QLatin1Char('"')))
                    marker = marker.mid(1, marker.size() - 2);
            }
            if (marker.isEmpty()) return failure;
        }
        const bool exclude = marker.compare(QStringLiteral("ExcludeClipboardContentFromMonitorProcessing"),
                                             Qt::CaseInsensitive) == 0
            || marker.compare(QStringLiteral("Clipboard Viewer Ignore"), Qt::CaseInsensitive) == 0;
        const bool history = marker.compare(QStringLiteral("CanIncludeInClipboardHistory"),
                                             Qt::CaseInsensitive) == 0;
        const bool kde = marker.compare(QStringLiteral("x-kde-passwordManagerHint"),
                                         Qt::CaseInsensitive) == 0;
        if (exclude) {
            failure.status = PlainTextReadStatus::SensitiveContent;
            return failure;
        }
        if (history || kde) {
            // Only a known affirmative DWORD is unambiguous. KDE defines the
            // secret value, so unknown/empty hints are conservatively excluded.
            if (blob.size > 64 || (history && blob.size != 4)
                || !file.seek(static_cast<qint64>(blob.offset))) {
                failure.status = PlainTextReadStatus::SensitiveContent;
                return failure;
            }
            const QByteArray value = file.read(blob.size);
            if (value.size() != blob.size || !file.seek(nextEntry)) return failure;
            const bool canInclude = history && value == QByteArray::fromHex("01000000");
            if (!canInclude || (kde && value.trimmed() == QByteArrayLiteral("secret"))) {
                failure.status = PlainTextReadStatus::SensitiveContent;
                return failure;
            }
        }
        if (normalized.section(QLatin1Char(';'), 0, 0).trimmed() != QStringLiteral("text/plain"))
            continue;
        const StoredPlainEncoding encoding = storedPlainEncoding(format);
        if (encoding == StoredPlainEncoding::Unsupported) unsupportedPlain = true;
        else plainLocations.append({blob, encoding});
    }
    // No text escapes until every MIME name, payload location and marker passed.
    if (in.status() != QDataStream::Ok || stopped()) {
        if (stopped()) failure.status = PlainTextReadStatus::Cancelled;
        return failure;
    }
    if (plainLocations.isEmpty()) {
        failure.status = unsupportedPlain ? PlainTextReadStatus::UnsupportedEncoding
                                         : PlainTextReadStatus::NoPlainText;
        return failure;
    }
    const PlainLocation &plain = plainLocations.first();
    PlainTextReadResult result = decodeBoundedPlain(file, plain.blob.offset, plain.blob.size,
                                                   plain.encoding, maxUtf8Bytes, cancelled);
    const QFileInfo after(filePath);
    if (!after.isFile() || before.size() != after.size()
        || before.lastModified() != after.lastModified()) return failure;
    return result;
}

bool LocalSaver::mimeSectionContainsKeyword(const QString &filePath, quint64 offset,
                                            const QString &keyword, bool *readSucceeded,
                                            const std::atomic_bool *cancelled) {
    if (readSucceeded) *readSucceeded = false;
    if (filePath.isEmpty() || keyword.isEmpty()) return false;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)
        || !seekToMimeSection(file, offset, nullptr, cancelled == nullptr)) return false;
    const QString lowerKeyword = keyword.toLower();
    QDataStream in(&file);
    quint32 formatCount = 0;
    in >> formatCount;
    constexpr quint32 kMaxMimeFormats = 4096;
    const bool boundedExternalRead = readSucceeded || cancelled;
    if (in.status() != QDataStream::Ok || (boundedExternalRead && formatCount > kMaxMimeFormats)
        || static_cast<qint64>(formatCount) > (file.size() - file.pos()) / 12) return false;
    struct BlobLocation { quint64 offset = 0; quint32 size = 0; };
    QList<BlobLocation> uniqueBlobs;
    for (quint32 index = 0; index < formatCount; ++index) {
        if (cancelled && cancelled->load()) return false;
        QString format;
        quint32 dataIndex = 0, dataSize = 0;
        if (boundedExternalRead) {
            if (!readBoundedMimeHeader(in, file, format, dataIndex, dataSize)) return false;
        } else in >> format >> dataIndex >> dataSize;
        if (in.status() != QDataStream::Ok || dataIndex > index) return false;
        while (uniqueBlobs.size() <= static_cast<int>(dataIndex))
            uniqueBlobs.append(BlobLocation{});
        if (dataSize != 0 && dataSize != 0xffffffff) {
            if (static_cast<qint64>(dataSize) > file.size() - file.pos()) return false;
            uniqueBlobs[static_cast<int>(dataIndex)] = {
                static_cast<quint64>(file.pos()), dataSize};
            if (!skipBytes(&file, dataSize)) return false;
        }
        const BlobLocation blob = uniqueBlobs.at(static_cast<int>(dataIndex));
        if (!formatMayContainSearchText(format) || blob.size == 0) continue;
        bool scanned = true;
        const bool matched = scanMimeBlob(file, blob.offset, blob.size, lowerKeyword,
                                          formatContainsHtml(format), &scanned, cancelled,
                                          boundedExternalRead ? &format : nullptr);
        if (!scanned) return false;
        if (matched) {
            if (readSucceeded) *readSucceeded = true;
            return true;
        }
    }
    if (readSucceeded) *readSucceeded = true;
    return false;
}

namespace {

ClipboardItem loadCurrentFormat(const QByteArray &rawData) {
    if (rawData.isEmpty()) {
        return ClipboardItem();
    }

    QBuffer buffer;
    buffer.setData(rawData);
    if (!buffer.open(QIODevice::ReadOnly)) {
        return ClipboardItem();
    }

    QDataStream in(&buffer);
    quint32 flags = 0;
    quint32 version = 0;
    CurrentFormatHeader header;
    quint32 formatCount = 0;

    if (!readCurrentFormatPrefix(in, flags, version)) {
        return ClipboardItem();
    }

    if (!readCurrentFormatHeader(in, version, header)) {
        return ClipboardItem();
    }
    if (header.contentType == quint32(RichText) && !isCurrentRichTextThumbnail(flags)) {
        header.thumbnail = QPixmap();
    }
    // As the light load: a link's picture is kept only when it is the
    // page's, else a later save would mark the old drawing as one.
    if (header.contentType == quint32(Link) && !(flags & kFlagLinkPagePicture)) {
        header.thumbnail = QPixmap();
    }
    in >> formatCount;
    if (in.status() != QDataStream::Ok) {
        return ClipboardItem();
    }

    QList<QByteArray> uniqueBlobs;
    auto *mimeData = new QMimeData;
    for (quint32 i = 0; i < formatCount; ++i) {
        QString format;
        quint32 dataIndex = 0;
        QByteArray data;
        in >> format >> dataIndex >> data;
        // The writer hands out indexes densely, so entry i never points past i.
        // A larger one is corruption, and would otherwise size the blob list.
        if (dataIndex > i) {
            in.setStatus(QDataStream::ReadCorruptData);
        }
        if (in.status() != QDataStream::Ok) {
            delete mimeData;
            return ClipboardItem();
        }

        if (!data.isEmpty()) {
            while (uniqueBlobs.size() <= static_cast<int>(dataIndex)) {
                uniqueBlobs.append(QByteArray());
            }
            uniqueBlobs[dataIndex] = data;
            mimeData->setData(format, data);
        } else if (static_cast<int>(dataIndex) < uniqueBlobs.size()) {
            mimeData->setData(format, uniqueBlobs[dataIndex]);
        }
    }

    if (!hasMeaningfulMimeData(mimeData)) {
        if (!header.normalizedText.isEmpty()) {
            mimeData->setText(header.normalizedText);
        }
        if (!header.normalizedUrls.isEmpty()) {
            mimeData->setUrls(header.normalizedUrls);
        }
    }

    ClipboardItem item = finalizeLoadedItem(header.icon,
                                            header.time,
                                            header.name,
                                            header.favicon,
                                            header.title,
                                            header.url,
                                            header.alias,
                                            header.pinned,
                                            mimeData);
    if (!item.getName().isEmpty()) {
        item.setThumbnail(header.thumbnail);
        item.setSourceApp(header.sourceApp);
    }
    return item;
}
}

bool LocalSaver::saveToFile(const ClipboardItem &item, const QString &filePath,
                           const QImage &thumbnailOverride, bool preserveExistingThumbnail) {
    // Resolve thumbnail: explicit override > item's thumbnail > generate
    // from image data > preserve from existing file on disk.
    QPixmap thumbnail;
    if (!thumbnailOverride.isNull()) {
        thumbnail = QPixmap::fromImage(thumbnailOverride);
        thumbnail.setDevicePixelRatio(thumbnailOverride.devicePixelRatio());
    } else if (item.hasThumbnail()) {
        thumbnail = item.thumbnail();
        // If the thumbnail is much larger than the card preview area
        // (e.g. a raw OG image), scale it down with cover-crop to
        // avoid saving an oversized pixmap that renders incorrectly.
        const qreal dpr = maxThumbnailDevicePixelRatio();
        const QSize maxPixelSize = currentPreviewPixelSize(dpr);
        if (thumbnail.width() > maxPixelSize.width() * 1.5
            || thumbnail.height() > maxPixelSize.height() * 1.5) {
            if (item.getContentType() == RichText) {
                // Text keeps its top, not a close-up of its middle.
                QPixmap scaled = QPixmap::fromImage(cardTextThumbnail(thumbnail.toImage(), maxPixelSize));
                scaled.setDevicePixelRatio(dpr);
                thumbnail = scaled;
            } else {
                thumbnail = buildCardThumbnailPixmap(thumbnail);
            }
        }
    } else if (item.getContentType() != RichText) {
        // Not for rich text: its card shows the HTML, and a picture the source
        // app also put on the clipboard would stand in for it after a reload.
        QPixmap fullImage = item.getImage();
        if (!fullImage.isNull()) {
            thumbnail = buildCardThumbnailPixmap(fullImage);
        }
    }
    // Last resort: read thumbnail from existing file before we overwrite it.
    if (preserveExistingThumbnail && thumbnail.isNull() && QFileInfo::exists(filePath)) {
        ClipboardItem existing = loadFromFileLight(filePath, true);
        if (existing.hasThumbnail()) {
            thumbnail = existing.thumbnail();
        }
    }

    // Read the data first. An item read lightly loads it on demand from this
    // same file, and once the file is opened for writing there is nothing
    // left to load: a thumbnail drawn again used to save the item back with
    // no formats at all. Written to a temporary file, so a failed save keeps
    // the old one.
    const QMimeData *mimeData = item.getMimeData();
    QScopedPointer<QMimeData> fallbackMime;
    if ((!mimeData || mimeData->formats().isEmpty()) && QFileInfo::exists(filePath)) {
        // Nothing to save where the file has data: the item's data could not
        // be read (from a moved section, say), and this would erase it.
        ClipboardItem existing = loadFromFileLight(filePath, false);
        existing.ensureMimeDataLoaded();
        if (existing.getMimeData() && !existing.getMimeData()->formats().isEmpty()) {
            qWarning() << "[LocalSaver] saveToFile refused: path=" << filePath
                        << "reason=item has no data, the file has" << existing.getMimeData()->formats().size() << "formats";
            return false;
        }
    }
    if (!mimeData || !hasMeaningfulMimeData(mimeData)) {
        const QString fallbackText = item.getNormalizedText();
        const QList<QUrl> fallbackUrls = item.getNormalizedUrls();
        if (!fallbackText.isEmpty() || !fallbackUrls.isEmpty()) {
            fallbackMime.reset(new QMimeData);
            if (!fallbackText.isEmpty()) fallbackMime->setText(fallbackText);
            if (!fallbackUrls.isEmpty()) fallbackMime->setUrls(fallbackUrls);
            mimeData = fallbackMime.data();
        }
    }
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "[LocalSaver] saveToFile failed: path=" << filePath
                    << "reason=cannot open for writing";
        return false;
    }

    CurrentFormatHeader header;
    header.time = item.getTime();
    header.name = item.getName();
    header.icon = item.getIcon();
    header.favicon = item.getFavicon();
    header.title = item.getTitle();
    header.url = item.getUrl();
    header.alias = item.getAlias();
    header.pinned = item.isPinned();
    header.sourceApp = item.getSourceApp();
    header.contentType = quint32(item.getContentType());
    header.normalizedText = item.getNormalizedText();
    header.normalizedUrls = item.getNormalizedUrls();
    header.fingerprint = item.fingerprint();
    header.thumbnail = thumbnail;
    // Loading leaves out a rich-text thumbnail without these flags, and a rich
    // text one here never comes from a picture, so any it has is the HTML render.
    header.flags = kRichTextThumbnailFlags | richTextThemeFlag();
    if (header.contentType == quint32(Link) && !thumbnail.isNull()) {
        header.flags |= kFlagLinkPagePicture;
    }

    QDataStream out(&file);
    const qint64 mimeDataOffsetPos = writeCurrentFormatHeader(out, header);

    quint64 mimeDataOffset = static_cast<quint64>(file.pos());

    if (mimeData) {
        const QStringList formats = mimeData->formats();
        out << quint32(formats.size());
        QMap<QByteArray, quint32> hashToIndex;
        quint32 nextUniqueIndex = 0;
        for (const QString &format : formats) {
            const QByteArray data = mimeData->data(format);
            const QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha1);
            auto it = hashToIndex.constFind(hash);
            if (it != hashToIndex.constEnd()) {
                out << format << it.value() << QByteArray();
            } else {
                quint32 index = nextUniqueIndex++;
                hashToIndex.insert(hash, index);
                out << format << index << data;
            }
        }
    } else {
        out << quint32(0);
    }

    if (!file.seek(mimeDataOffsetPos)) {
        qWarning() << "[LocalSaver] saveToFile failed: path=" << filePath
                    << "reason=seek failed, offset=" << mimeDataOffsetPos
                    << "fileSize=" << file.size();
    }
    out << mimeDataOffset;
    if (out.status() != QDataStream::Ok) {
        qWarning() << "[LocalSaver] saveToFile failed: path=" << filePath
                    << "reason=stream error, status=" << out.status();
        file.cancelWriting();
        file.commit();
        return false;
    }
    if (!file.commit()) {
        qWarning() << "[LocalSaver] saveToFile failed: path=" << filePath
                    << "reason=commit failed," << file.errorString();
        return false;
    }
    return true;
}

namespace {
bool rewriteCurrentFormatHeader(const QString &filePath,
                                const QString *aliasOverride,
                                const bool *pinnedOverride,
                                const QPixmap *thumbnailOverride,
                                const QDateTime *timeOverride = nullptr,
                                const QString *nameOverride = nullptr) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                    << "reason=cannot open for reading";
        return false;
    }

    QDataStream in(&file);
    QString magic;
    quint32 version = 0;
    quint32 flags = 0;
    in >> magic >> version >> flags;
    const bool isCurrent = isKnownFormat(magic, version);
    if (!isCurrent || in.status() != QDataStream::Ok) {
        qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                    << "reason=invalid format or stream error, status=" << in.status();
        return false;
    }

    CurrentFormatHeader header;
    if (!readCurrentFormatHeader(in, version, header)) {
        return false;
    }
    header.flags = flags; // the thumbnail stays as it was, and so does what it says of it

    if (aliasOverride) {
        header.alias = *aliasOverride;
    }
    if (pinnedOverride) {
        header.pinned = *pinnedOverride;
    }
    if (thumbnailOverride) {
        header.thumbnail = *thumbnailOverride;
        header.flags = (header.flags & ~kFlagDarkRichTextThumbnail) | kRichTextThumbnailFlags | richTextThemeFlag();
        if (header.contentType == quint32(Link) && !header.thumbnail.isNull()) {
            header.flags |= kFlagLinkPagePicture;
        }
    }
    if (timeOverride && timeOverride->isValid()) {
        header.time = *timeOverride;
    }
    if (nameOverride && !nameOverride->isEmpty()) {
        header.name = *nameOverride;
    }

    const qint64 fileSize = file.size();
    const bool hasBlob = header.mimeDataOffset > 0 && header.mimeDataOffset < static_cast<quint64>(fileSize);
    bool blobHasPayload = false;
    if (hasBlob) {
        if (!file.seek(static_cast<qint64>(header.mimeDataOffset))) {
            qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                        << "reason=seek to MIME offset failed, offset=" << header.mimeDataOffset
                        << "fileSize=" << fileSize;
            return false;
        }
        QDataStream blobIn(&file);
        quint32 formatCount = 0;
        blobIn >> formatCount;
        if (blobIn.status() != QDataStream::Ok) {
            qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                        << "reason=stream error reading MIME format count, status=" << blobIn.status();
            return false;
        }
        QList<QByteArray> uniqueBlobs;
        for (quint32 i = 0; i < formatCount; ++i) {
            QString format;
            quint32 dataIndex = 0;
            QByteArray data;
            blobIn >> format >> dataIndex >> data;
            // The writer hands out indexes densely, so entry i never points past i.
            // A larger one is corruption, and would otherwise size the blob list.
            if (dataIndex > i) {
                blobIn.setStatus(QDataStream::ReadCorruptData);
            }
            if (blobIn.status() != QDataStream::Ok) {
                qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                            << "reason=stream error reading MIME entry, status=" << blobIn.status();
                return false;
            }
            if (!data.isEmpty()) {
                while (uniqueBlobs.size() <= static_cast<int>(dataIndex)) {
                    uniqueBlobs.append(QByteArray());
                }
                uniqueBlobs[dataIndex] = data;
                blobHasPayload = true;
            } else if (static_cast<int>(dataIndex) < uniqueBlobs.size()
                       && !uniqueBlobs[dataIndex].isEmpty()) {
                blobHasPayload = true;
            }
        }
        if (!file.seek(static_cast<qint64>(header.mimeDataOffset))) {
            qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                        << "reason=seek back to MIME offset failed, offset=" << header.mimeDataOffset
                        << "fileSize=" << fileSize;
            return false;
        }
    }

    QSaveFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                    << "reason=cannot open QSaveFile for writing";
        return false;
    }

    QDataStream out(&outFile);
    const qint64 offsetPos = writeCurrentFormatHeader(out, header);
    quint64 newMimeOffset = 0;
    const qint64 blobStart = outFile.pos();

    const bool shouldRepairMime = !blobHasPayload
        && (!header.normalizedText.isEmpty() || !header.normalizedUrls.isEmpty());

    if (hasBlob && !shouldRepairMime) {
        constexpr qint64 kChunkSize = 64 * 1024;
        QByteArray buffer;
        buffer.resize(static_cast<int>(kChunkSize));
        while (!file.atEnd()) {
            const qint64 read = file.read(buffer.data(), buffer.size());
            if (read <= 0) {
                qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                            << "reason=cannot read original MIME blob," << file.errorString();
                return false;
            }
            if (outFile.write(buffer.constData(), read) != read) {
                qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                            << "reason=cannot copy original MIME blob," << outFile.errorString();
                return false;
            }
        }
    } else {
        if (shouldRepairMime) {
            QByteArray urlPayload;
            if (!header.normalizedUrls.isEmpty()) {
                for (const QUrl &u : header.normalizedUrls) {
                    urlPayload.append(u.toString(QUrl::FullyEncoded).toUtf8());
                    urlPayload.append("\r\n");
                }
            }

            quint32 formatCount = 0;
            if (!header.normalizedText.isEmpty()) {
                ++formatCount;
            }
            if (!urlPayload.isEmpty()) {
                ++formatCount;
            }
            out << formatCount;
            quint32 dataIndex = 0;
            if (!header.normalizedText.isEmpty()) {
                out << QStringLiteral("text/plain;charset=utf-8") << dataIndex++ << header.normalizedText.toUtf8();
            }
            if (!urlPayload.isEmpty()) {
                out << QStringLiteral("text/uri-list") << dataIndex++ << urlPayload;
            }
        } else {
            out << quint32(0);
        }
    }

    // Windows readers do not share deletion. Release the original before
    // QSaveFile atomically replaces it with the completed temporary file.
    file.close();
    if (!outFile.seek(offsetPos)) {
        return false;
    }
    out << quint64(blobStart);

    if (out.status() != QDataStream::Ok) {
        qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                    << "reason=stream error after write, status=" << out.status();
        return false;
    }

    if (!outFile.commit()) {
        qWarning() << "[LocalSaver] rewriteCurrentFormatHeader failed: path=" << filePath
                    << "reason=commit failed," << outFile.errorString();
        return false;
    }
    return true;
}
}

bool LocalSaver::updateMetadata(const QString &filePath, const QString &alias, bool pinned) {
    return rewriteCurrentFormatHeader(filePath, &alias, &pinned, nullptr);
}

bool LocalSaver::updateTimestamp(const QString &filePath, const QDateTime &time, const QString &name) {
    // Lightweight header-only rewrite that doesn't parse or touch the
    // MIME blob.  This succeeds even when the MIME section is damaged.
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QDataStream in(&file);
    quint32 version = 0, flags = 0;
    QString magic;
    in >> magic >> version >> flags;
    const bool isCurrent = isKnownFormat(magic, version);
    if (!isCurrent || in.status() != QDataStream::Ok) {
        return false;
    }

    CurrentFormatHeader header;
    if (!readCurrentFormatHeader(in, version, header)) {
        return false;
    }
    header.flags = flags;

    // Apply overrides.
    if (time.isValid()) header.time = time;
    if (!name.isEmpty()) header.name = name;

    // Read everything from mimeDataOffset onward as raw bytes.
    const qint64 mimeStart = static_cast<qint64>(header.mimeDataOffset);
    QByteArray mimeBlob;
    if (mimeStart > 0 && mimeStart < file.size()) {
        file.seek(mimeStart);
        mimeBlob = file.readAll();
    }
    file.close();

    // Rewrite: header + raw MIME blob at the same offset.
    QSaveFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QDataStream out(&outFile);
    writeCurrentFormatHeader(out, header);

    // Patch mimeDataOffset to the actual position after the new header.
    const qint64 newMimeStart = outFile.pos();
    if (!mimeBlob.isEmpty()) {
        outFile.write(mimeBlob);
    }
    // Seek back to overwrite the mimeDataOffset field.
    // It's the last quint64 before the MIME blob.
    const qint64 offsetFieldPos = newMimeStart - static_cast<qint64>(sizeof(quint64));
    if (offsetFieldPos > 0) {
        outFile.seek(offsetFieldPos);
        QDataStream patchOut(&outFile);
        patchOut << static_cast<quint64>(newMimeStart);
    }

    if (out.status() != QDataStream::Ok) {
        return false;
    }
    return outFile.commit();
}

bool LocalSaver::updateThumbnail(const QString &filePath, const QPixmap &thumbnail) {
    return rewriteCurrentFormatHeader(filePath, nullptr, nullptr, &thumbnail);
}

ClipboardItem LocalSaver::loadFromFile(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[LocalSaver] loadFromFile failed: path=" << filePath
                    << "reason=cannot open for reading";
        return ClipboardItem();
    }

    const QByteArray rawData = file.readAll();
    file.close();

    const ClipboardItem item = loadFromRawData(rawData);
    if (item.getName().isEmpty()) {
        qWarning() << "Failed to load clipboard history file:" << filePath;
        return ClipboardItem();
    }

    return item;
}

ClipboardItem LocalSaver::loadFromRawData(const QByteArray &rawData) {
    return loadCurrentFormat(rawData);
}

namespace {
bool isStoredImageFormat(const QString &format) {
    if (ContentClassifier::preferredImageFormats().contains(format) || format.startsWith(QStringLiteral("image/")))
        return true;
    if (!format.startsWith(QStringLiteral("application/x-qt-windows-mime;value=\""))) return false;
    for (const auto *value : {"PNG", "JFIF", "GIF", "DIB", "Bitmap"})
        if (format.contains(QLatin1String(value))) return true;
    return false;
}

QVariant readDisplayHint(QDataStream &in, quint64 mimeOffset, ContentType type) {
    QIODevice *device = in.device();
    if (!device || device->isSequential() || mimeOffset > quint64(device->size())
        || !device->seek(static_cast<qint64>(mimeOffset))) return {};

    quint32 count = 0;
    in >> count;
    // Light image rows inspect only header prefixes in the already-open stream.
    // An unusual format or a large EXIF block may leave the optional badge empty.
    int imageBudget = ClipboardImageDecoder::kSizeHintBytes;
    if (type == Image) count = qMin(count, 64u);
    struct BlobLocation {
        qint64 offset = 0;
        quint32 size = 0;
    };
    QList<BlobLocation> blobs;
    for (quint32 entry = 0; entry < count; ++entry) {
        QString format;
        quint32 dataIndex = 0;
        quint32 size = 0;
        if (!readBoundedMimeHeader(in, *device, format, dataIndex, size)
            || dataIndex > quint32(blobs.size())) return {};

        const bool hasPayload = size != 0 && size != 0xFFFFFFFF;
        BlobLocation location;
        if (hasPayload) {
            if (device->pos() > device->size() || size > quint64(device->size() - device->pos())) return {};
            location = {device->pos(), size};
        } else if (dataIndex < quint32(blobs.size())) {
            location = blobs.at(static_cast<qsizetype>(dataIndex));
        }
        if (dataIndex == quint32(blobs.size())) blobs.append(location);
        else if (hasPayload) blobs[static_cast<qsizetype>(dataIndex)] = location;

        if (type == Image && location.size && isStoredImageFormat(format)) {
            const qint64 here = device->pos();
            if (!device->seek(location.offset)) return {};
            const auto prefix = device->read(qMin(location.size, quint32(qMin(256, imageBudget))));
            imageBudget -= int(prefix.size());
            QSize pixels = probeImageSizeFromBytes(prefix);
            if (pixels.isEmpty() && quint32(prefix.size()) < location.size && imageBudget > 0) {
                const auto rest = device->read(qMin(location.size - quint32(prefix.size()), quint32(imageBudget)));
                imageBudget -= int(rest.size());
                pixels = probeImageSizeFromBytes(prefix + rest);
            }
            if (!pixels.isEmpty()) return pixels;
            if (!imageBudget || !device->seek(here)) return {};
        }
        if (type == Color && format == QStringLiteral("application/x-color")) {
            // Normal Qt color payloads are short ASCII color strings. Retain only
            // file ranges for other formats, including deduplicated predecessors.
            constexpr quint32 kMaxColorPayloadBytes = 256;
            if (location.size == 0 || location.size > kMaxColorPayloadBytes
                || !device->seek(location.offset)) return {};
            const QByteArray payload = device->read(location.size);
            if (payload.size() != location.size) return {};
            QMimeData mime;
            mime.setData(format, payload);
            return qvariant_cast<QColor>(mime.colorData());
        }
        if (hasPayload && !skipBytes(device, size)) return {};
    }
    return {};
}

ClipboardItem loadFromStreamLight(QDataStream &in, const QString &filePath, bool includeThumbnail) {
    quint32 flags = 0;
    quint32 version = 0;
    if (!readCurrentFormatPrefix(in, flags, version)) {
        return ClipboardItem();
    }
    CurrentFormatHeader header;
    if (!readCurrentFormatHeader(in, version, header)) {
        return ClipboardItem();
    }

    // Build a light-loaded ClipboardItem (no MIME data, no full image decode).
    ClipboardItem item;
    ContentType effectiveType = static_cast<ContentType>(header.contentType);
    if (!header.thumbnail.isNull()
        && effectiveType == Text
        && header.normalizedText.trimmed().isEmpty()
        && header.normalizedUrls.isEmpty()) {
        effectiveType = Image;
    }
    // Saved before plain-text addresses were links.
    if (effectiveType == Text && ContentClassifier::isWebLinkText(header.normalizedText)) {
        effectiveType = Link;
    }
    if (effectiveType == Text && header.normalizedUrls.isEmpty()
        && ContentClassifier::hexColorFromText(header.normalizedText).isValid()) {
        effectiveType = Color;
    }
    if (effectiveType == Link && !(flags & kFlagLinkPagePicture)) {
        header.thumbnail = QPixmap();
    }
    {
        // Keep enough source pixels for a ~44 DIP card icon on high-DPI screens.
        constexpr int kMaxIconSize = 128;
        QPixmap icon = header.icon;
        if (!icon.isNull() && (icon.width() > kMaxIconSize || icon.height() > kMaxIconSize)) {
            icon = icon.scaled(kMaxIconSize, kMaxIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        item.setIcon(icon);
    }
    item.setName(header.name);
    item.setTime(header.time);
    item.setTitle(header.title);
    item.setUrl(header.url);
    item.setAlias(header.alias);
    item.setPinned(header.pinned);
    item.setSourceApp(header.sourceApp);
    {
        constexpr int kMaxFaviconSize = 64;
        QPixmap fav = header.favicon;
        if (!fav.isNull() && (fav.width() > kMaxFaviconSize || fav.height() > kMaxFaviconSize)) {
            fav = fav.scaled(kMaxFaviconSize, kMaxFaviconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        item.setFavicon(fav);
    }
    item.setThumbnailAvailableHint(!header.thumbnail.isNull());
    if (includeThumbnail && !header.thumbnail.isNull()) {
        QPixmap thumb = header.thumbnail;
        // QDataStream does not preserve devicePixelRatio.  The thumbnail
        // may have been saved on a screen with a different DPR than the
        // current one (e.g. synced from 1080p to 4K).  Rescale to the
        // current screen's card preview size so it always displays at
        // the correct logical dimensions.
        const qreal currentDpr = maxThumbnailDevicePixelRatio();
        const QSize targetPixelSize = currentPreviewPixelSize(currentDpr);
        const bool otherShape = qAbs(thumb.width() * qreal(targetPixelSize.height())
                                     - thumb.height() * qreal(targetPixelSize.width()))
                                > 0.02 * thumb.height() * targetPixelSize.width();
        if (effectiveType == RichText && (otherShape || !isCurrentRichTextThumbnail(flags))) {
            // Rendered for the earlier card shape, or saved before one of the
            // fixes the flags record: left out, so the card makes it again from
            // the HTML (it keeps its thumbnail hint).
            thumb = QPixmap();
        } else if (thumb.size() != targetPixelSize) {
            // A thumbnail saved in another shape keeps its proportions: a picture
            // around its centre, text from its top, where its first lines are.
            const bool picture = effectiveType == Image || effectiveType == Office || effectiveType == Link;
            const QImage source = thumb.toImage();
            const QImage reshaped = picture ? cardPictureThumbnail(source, targetPixelSize)
                                            : cardTextThumbnail(source, targetPixelSize);
            if (!reshaped.isNull()) {
                thumb = QPixmap::fromImage(reshaped);
            }
        }
        if (!thumb.isNull()) {
            thumb.setDevicePixelRatio(currentDpr);
            item.setThumbnail(thumb);
        }
    }
    item.setSourceFilePath(filePath);
    item.setMimeDataFileOffset(header.mimeDataOffset);
    item.setFingerprintCache(header.fingerprint);
    {
        const QString capturedPath = filePath;
        const quint64 capturedOffset = header.mimeDataOffset;
        item.setMimeDataLoader([capturedPath, capturedOffset](ClipboardItem &self) {
            if (!LocalSaver::loadMimeSection(capturedPath, capturedOffset, self)) {
                // Set an empty but valid QMimeData so the item is not
                // left without MIME data and the loader is not retried.
                self.setMimeData(new QMimeData);
            }
        });
    }
    item.setLightLoaded(
        effectiveType,
        header.normalizedText,
        header.normalizedUrls,
        !header.thumbnail.isNull());
    if (effectiveType == Color) item.setColorHint(readDisplayHint(in, header.mimeDataOffset, Color).value<QColor>());
    if (effectiveType == Image) item.setImagePixelSizeHint(readDisplayHint(in, header.mimeDataOffset, Image).toSize());

    return item;
}
}

ClipboardItem LocalSaver::loadFromRawDataLight(const QByteArray &rawData,
                                               const QString &sourceFilePath,
                                               bool includeThumbnail) {
    if (rawData.isEmpty()) {
        return ClipboardItem();
    }

    QBuffer buffer;
    buffer.setData(rawData);
    if (!buffer.open(QIODevice::ReadOnly)) {
        return ClipboardItem();
    }

    QDataStream in(&buffer);
    return loadFromStreamLight(in, sourceFilePath, includeThumbnail);
}

ClipboardItem LocalSaver::loadFromFileLight(const QString &filePath, bool includeThumbnail) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[LocalSaver] loadFromFileLight failed: path=" << filePath
                    << "reason=cannot open for reading";
        return ClipboardItem();
    }

    QDataStream in(&file);
    ClipboardItem item = loadFromStreamLight(in, filePath, includeThumbnail);
    file.close();

    // The file may have been renamed (e.g. moveItemToFirst) while the
    // header still contains the old name.  Use the filename as the
    // canonical name so sorting by filename stays consistent.
    const QString fileBaseName = QFileInfo(filePath).completeBaseName();
    if (!item.getName().isEmpty() && item.getName() != fileBaseName) {
        item.setName(fileBaseName);
    }
    return item;
}

bool LocalSaver::loadMimeSection(const QString &filePath, quint64 offset, ClipboardItem &item,
                                bool allowCachedFallback, bool preserveMimeBytes) {
    // Suppress repeated warnings for the same file — corrupt files are
    // retried on every lazy-load and would otherwise flood the log.
    static QSet<QString> reportedPaths;
    auto warnOnce = [&](const char *reason, auto ...extra) {
        if (!reportedPaths.contains(filePath)) {
            reportedPaths.insert(filePath);
            qWarning().noquote() << QStringLiteral("[LocalSaver] loadMimeSection failed: path=%1 reason=%2")
                .arg(filePath, QLatin1String(reason));
        }
    };

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        warnOnce("cannot open for reading");
        return false;
    }

    quint64 resolvedOffset = offset;
    if (!seekToMimeSection(file, offset, &resolvedOffset)) {
        warnOnce("seek failed");
        file.close();
        return false;
    }

    QDataStream in(&file);
    quint32 formatCount = 0;
    in >> formatCount;
    if (in.status() != QDataStream::Ok) {
        warnOnce("stream error reading format count");
        file.close();
        return false;
    }

    // Read MIME formats with dedup reconstruction.
    QList<QByteArray> uniqueBlobs;
    const QString savedNormalizedText = item.getNormalizedText();
    const QList<QUrl> savedNormalizedUrls = item.getNormalizedUrls();

    auto *mimeData = new QMimeData;
    for (quint32 i = 0; i < formatCount; ++i) {
        QString format;
        quint32 dataIndex = 0;
        QByteArray data;
        in >> format >> dataIndex >> data;
        // The writer hands out indexes densely, so entry i never points past i.
        // A larger one is corruption, and would otherwise size the blob list.
        if (dataIndex > i) {
            in.setStatus(QDataStream::ReadCorruptData);
        }
        if (preserveMimeBytes && (format.isEmpty() || mimeData->hasFormat(format)
            || dataIndex > quint32(uniqueBlobs.size()))) {
            in.setStatus(QDataStream::ReadCorruptData);
        }
        if (in.status() != QDataStream::Ok) {
            warnOnce("stream error reading MIME entry");
            delete mimeData;
            file.close();
            return false;
        }

        if (!data.isEmpty() || (preserveMimeBytes && dataIndex == quint32(uniqueBlobs.size()))) {
            while (uniqueBlobs.size() <= static_cast<int>(dataIndex)) {
                uniqueBlobs.append(QByteArray());
            }
            uniqueBlobs[dataIndex] = data;
            mimeData->setData(format, data);
        } else if (static_cast<int>(dataIndex) < uniqueBlobs.size()) {
            mimeData->setData(format, uniqueBlobs[dataIndex]);
        }
    }
    file.close();

    if (!hasMeaningfulMimeData(mimeData)) {
        if (!allowCachedFallback) {
            delete mimeData;
            return false;
        }
        if (!savedNormalizedText.isEmpty()) {
            mimeData->setText(savedNormalizedText);
        }
        if (!savedNormalizedUrls.isEmpty()) {
            mimeData->setUrls(savedNormalizedUrls);
        }
    }

    // Save metadata that would be overwritten by operator=.
    const QString savedName = item.getName();
    const QDateTime savedTime = item.getTime();
    const QString savedTitle = item.getTitle();
    const QString savedUrl = item.getUrl();
    const QString savedAlias = item.getAlias();
    const bool savedPinned = item.isPinned();
    const QString savedSourceApp = item.getSourceApp();
    const QPixmap savedFavicon = item.getFavicon();
    const QPixmap savedThumbnail = item.thumbnail();
    const QByteArray savedFingerprint = item.fingerprint();
    const QString savedSourceFilePath = item.sourceFilePath();
    // Where the section was found, which a rewritten header can have moved.
    const quint64 savedMimeOffset = resolvedOffset;

    // Editing needs the original HTML bytes and exact format set. Default loads
    // still clean CF_HTML and materialize canonical image formats for display/paste.
    ClipboardItem fullItem;
    if (preserveMimeBytes) {
        fullItem.setIcon(item.getIcon());
        fullItem.setMimeData(mimeData);
    } else {
        fullItem = ClipboardItem(item.getIcon(), mimeData);
        delete mimeData;
    }

    item = fullItem;

    // Restore all preserved metadata.
    item.setName(savedName);
    item.setTime(savedTime);
    item.setTitle(savedTitle);
    item.setUrl(savedUrl);
    item.setAlias(savedAlias);
    item.setPinned(savedPinned);
    item.setSourceApp(savedSourceApp);
    item.setFavicon(savedFavicon);
    item.setThumbnail(savedThumbnail);
    item.setFingerprintCache(savedFingerprint);
    item.setSourceFilePath(savedSourceFilePath);
    item.setMimeDataFileOffset(savedMimeOffset);
    return true;
}

bool LocalSaver::loadMimePayloads(const QString &filePath,
                                  quint64 offset,
                                  QString *htmlOut,
                                  QByteArray *imageOut) {
    if (filePath.isEmpty() || (!htmlOut && !imageOut)) {
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "[LocalSaver] loadMimePayloads failed: path=" << filePath
                    << "reason=cannot open for reading";
        return false;
    }

    if (!seekToMimeSection(file, offset)) {
        qWarning() << "[LocalSaver] loadMimePayloads failed: path=" << filePath
                    << "reason=seek failed, offset=" << offset
                    << "fileSize=" << file.size();
        file.close();
        return false;
    }

    QDataStream in(&file);
    quint32 formatCount = 0;
    in >> formatCount;
    if (in.status() != QDataStream::Ok) {
        qWarning() << "[LocalSaver] loadMimePayloads failed: path=" << filePath
                    << "reason=stream error reading format count, status=" << in.status();
        file.close();
        return false;
    }

    constexpr quint32 kMaxPreviewHtmlBytes = 2 * 1024 * 1024;
    // Room for an uncompressed copy (a BMP, as Windows apps and some Linux
    // ones offer) of a long or 8K screenshot: 7680x4320 is 127 MB.
    constexpr quint32 kMaxPreviewImageBytes = 160 * 1024 * 1024;
    QList<QByteArray> uniqueBlobs;
    QByteArray htmlBytes;
    QByteArray imageBytes;

    for (quint32 i = 0; i < formatCount; ++i) {
        QString format;
        quint32 dataIndex = 0;
        in >> format >> dataIndex;
        // The writer hands out indexes densely, so entry i never points past i.
        // A larger one is corruption, and would otherwise size the blob list.
        if (dataIndex > i) {
            in.setStatus(QDataStream::ReadCorruptData);
        }
        if (in.status() != QDataStream::Ok) {
            qWarning() << "[LocalSaver] loadMimePayloads failed: path=" << filePath
                        << "reason=stream error reading MIME entry, status=" << in.status();
            file.close();
            return false;
        }

        while (uniqueBlobs.size() <= static_cast<int>(dataIndex)) {
            uniqueBlobs.append(QByteArray());
        }

        const bool wantsHtml = htmlOut && htmlBytes.isEmpty() && format == QStringLiteral("text/html");
        const bool wantsImage = imageOut && imageBytes.isEmpty() && isStoredImageFormat(format);
        const bool shouldRead = wantsHtml || wantsImage;

        QByteArray data;
        const quint32 maxBytes = wantsHtml ? kMaxPreviewHtmlBytes
            : (wantsImage ? kMaxPreviewImageBytes : 0);
        if (!readByteArrayWithLimit(in, shouldRead ? maxBytes : 0, &data)) {
            qWarning() << "[LocalSaver] loadMimePayloads failed: path=" << filePath
                        << "reason=stream error reading MIME data blob, status=" << in.status();
            file.close();
            return false;
        }

        if (!data.isEmpty()) {
            uniqueBlobs[dataIndex] = data;
        }

        QByteArray payload = data;
        if (payload.isEmpty() && static_cast<int>(dataIndex) < uniqueBlobs.size()) {
            payload = uniqueBlobs[dataIndex];
        }

        if (wantsHtml && htmlBytes.isEmpty()) {
            htmlBytes = payload;
        }
        if (wantsImage && imageBytes.isEmpty()) {
            imageBytes = payload;
        }

        if ((!htmlOut || !htmlBytes.isEmpty()) && (!imageOut || !imageBytes.isEmpty())) {
            // Collected everything we need.
            break;
        }
    }
    file.close();

    if (htmlOut) {
        *htmlOut = htmlBytes.isEmpty() ? QString() : QString::fromUtf8(htmlBytes);
    }
    if (imageOut) {
        *imageOut = imageBytes;
    }
    return true;
}

bool LocalSaver::isCurrentFormatFile(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    const bool isCurrent = isCurrentFormatDevice(&file);
    file.close();
    return isCurrent;
}

bool LocalSaver::removeItem(const QString &filePath) {
    // Also remove OCR sidecar if present.
    OcrService::removeSidecar(filePath);
    QFile file(filePath);
    return file.remove();
}

QSize ClipboardItem::getImagePixelSize() const {
    if (imageSizeCache_) {
        return *imageSizeCache_;
    }

    if (imageCache_ && !imageCache_->isNull()) {
        imageSizeCache_ = imageCache_->size();
        return *imageSizeCache_;
    }

    if (!mimeDataLoaded_) {
        imageSizeCache_ = probeImageSizeFromMimeSection(sourceFilePath_, mimeDataFileOffset_);
        return *imageSizeCache_;
    }

    QSize probed = probeImageSizeFromMimeData(mimeData_.data());
    if (!probed.isValid()) {
        const QPixmap pixmap = getImage();
        if (!pixmap.isNull()) {
            probed = pixmap.size();
        }
    }
    imageSizeCache_ = probed;
    return *imageSizeCache_;
}


bool ClipboardItem::containsDeep(const QString &keyword) const {
    if (keyword.isEmpty()) {
        return false;
    }

    if (contains(keyword)) {
        return true;
    }

    if (mimeDataLoaded_ || sourceFilePath_.isEmpty()) {
        return false;
    }

    return LocalSaver::mimeSectionContainsKeyword(sourceFilePath_, mimeDataFileOffset_, keyword);
}
