// input: Depends on ClipboardItem data, file-system paths, and LocalSaver persistence rules.
// output: Persistence, exact MIME reload and bounded plain-text/related privacy reads.
// pos: Data-layer persistence interface for clipboard item files.
// update: If I change, update this header block and my folder README.md.
//
// Created by ragdoll on 2021/5/24.
//

#ifndef MPASTE_LOCALSAVER_H
#define MPASTE_LOCALSAVER_H

#include <QByteArray>
#include <QImage>
#include <QString>
#include <atomic>
#include "ClipboardItem.h"

class LocalSaver {

public:
    enum class PlainTextReadStatus {
        Ok, NoPlainText, UnsupportedEncoding, ReadFailed, Cancelled, SensitiveContent
    };
    struct PlainTextReadResult {
        PlainTextReadStatus status = PlainTextReadStatus::ReadFailed;
        QString text;
        bool truncated = false;
        qint64 sourcePayloadBytes = 0;
    };

    bool saveToFile(const ClipboardItem &item, const QString &filePath,
                    const QImage &thumbnailOverride = QImage(),
                    bool preserveExistingThumbnail = true);
    bool removeItem(const QString &filePath);
    ClipboardItem loadFromFile(const QString &filePath);
    ClipboardItem loadFromRawData(const QByteArray &rawData);
    ClipboardItem loadFromRawDataLight(const QByteArray &rawData,
                                       const QString &sourceFilePath,
                                       bool includeThumbnail = false);
    ClipboardItem loadFromFileLight(const QString &filePath, bool includeThumbnail = false);
    bool updateMetadata(const QString &filePath, const QString &alias, bool pinned);
    bool updateTimestamp(const QString &filePath, const QDateTime &time, const QString &name);
    bool updateThumbnail(const QString &filePath, const QPixmap &thumbnail);
    static bool loadMimeSection(const QString &filePath, quint64 offset, ClipboardItem &item,
                                bool allowCachedFallback = true, bool preserveMimeBytes = false);
    static bool mimeFormatNames(const QString &filePath, quint64 offset, QStringList *formats);
    static bool loadMimePayloads(const QString &filePath,
                                 quint64 offset,
                                 QString *htmlOut,
                                 QByteArray *imageOut);
    static PlainTextReadResult readPlainTextBounded(
        const QString &filePath, quint64 mimeOffset, qint64 maxUtf8Bytes,
        const std::atomic_bool *cancelled = nullptr);
    static PlainTextReadResult readRelatedPlainTextBounded(
        const QString &filePath, quint64 mimeOffset, qint64 maxUtf8Bytes,
        const std::atomic_bool *cancelled = nullptr);
    static bool mimeSectionContainsKeyword(const QString &filePath, quint64 offset,
                                          const QString &keyword,
                                          bool *readSucceeded = nullptr,
                                          const std::atomic_bool *cancelled = nullptr);
    static bool isCurrentFormatFile(const QString &filePath);
};


#endif //MPASTE_LOCALSAVER_H
