// input: Explicit exchange paths and bounded saved-source MIME sections.
// output: Strict unsigned statements/authenticated envelopes and restart-safe immutable payload staging.
// pos: QtCore/QtGui value-only sharing format, safe for a service-owned worker.
// update: Keep utils/README.md and sharing contract documentation in sync.
#pragma once

#include "data/ContentType.h"
#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>
#include <atomic>

namespace FolderShareBundle {
constexpr qint64 MaxPayloadBytes = 16 * 1024 * 1024;
constexpr qint64 MaxStatementBytes = 64 * 1024;
constexpr qint64 MaxManifestBytes = 128 * 1024;
constexpr int MaxFormats = 64;
constexpr int MaxMetadataCharacters = 4096;

struct Snapshot {
    bool authenticated = false;
    QByteArray signerPublicKey;
    QString signerFingerprint;
    int version = 1;
    QString originPublisherId;
    QString lineageId;
    QString parentVersionId;
    QString id;
    QString publisherId;
    QString label;
    QString alias;
    QString title;
    QString sourceApp;
    QDateTime sourceTime;
    ContentType type = Text;
    QMap<QString, QByteArray> mime;
    QByteArray manifestSha256;
    QByteArray payloadSha256;
    qint64 payloadBytes = 0;
};

struct Prepared {
    Snapshot snapshot;
    QString directory;
    QByteArray manifest;
};

struct Listing {
    QList<Snapshot> snapshots;
    int rejected = 0;
    bool limited = false;
};

QByteArray mimeRevision(const QMap<QString, QByteArray> &mime);
bool isUuid(const QString &value);
bool safePath(const QString &path, bool allowMissing, QString *error = nullptr);
bool containsPath(const QString &parent, const QString &path);
bool validateFolder(const QString &folder, const QString &saveRoot,
                    const QString &ledgerDirectory, QString *error = nullptr);
bool validateContent(const Snapshot &snapshot, QString *error = nullptr,
                     const std::atomic_bool *cancelled = nullptr);
bool readSourceMime(const QString &path, quint64 mimeOffset,
                    QMap<QString, QByteArray> *mime, QString *error = nullptr,
                    const std::atomic_bool *cancelled = nullptr);
bool serialize(const QString &folder, Snapshot snapshot, Prepared *prepared,
               QString *error = nullptr, const std::atomic_bool *cancelled = nullptr);
bool authenticate(Prepared *prepared, QString *error = nullptr);
bool restorePrepared(const QString &folder, const QByteArray &manifest,
                     const QMap<QString, QByteArray> &mime, Prepared *prepared,
                     QString *error = nullptr, const std::atomic_bool *cancelled = nullptr);
bool stage(const QString &folder, const Prepared &prepared, QString *error = nullptr,
           const std::atomic_bool *cancelled = nullptr);
bool prepare(const QString &folder, Snapshot snapshot, Prepared *prepared,
             QString *error = nullptr, const std::atomic_bool *cancelled = nullptr);
bool commit(const QString &folder, const Prepared &prepared, QString *error = nullptr);
bool read(const QString &folder, const QString &id, Snapshot *snapshot,
          QString *error = nullptr, const std::atomic_bool *cancelled = nullptr);
bool list(const QString &folder, Listing *listing, QString *error = nullptr,
          const std::atomic_bool *cancelled = nullptr);
}
