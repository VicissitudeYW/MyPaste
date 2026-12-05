// input: Explicit profile identity and manually confirmed public fingerprints.
// output: Public signing/recipient identities, P-256 signatures and durable manual pairing.
// pos: Sharing-only Windows CNG and current-user protected persistence boundary.
// update: Keep utils/README.md and tests/sharing/README.md in sync.
#pragma once

#include <QByteArray>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace FolderShareIdentity {
constexpr int PublicKeyBytes = 72;
constexpr int SignatureBytes = 64;
constexpr int MaxIdentityBytes = 2048;
constexpr int MaxRecipientCardBytes = 2048;
QString storageDirectory();
QString fingerprint(const QByteArray &publicKey);
QString publicText(const QString &publisher, const QByteArray &publicKey);
bool parsePublicText(const QString &text, QString *publisher, QByteArray *publicKey,
                     QString *error = nullptr);
bool localIdentity(QVariantMap *identity, QString *error = nullptr);
bool createLocalIdentity(const QString &publisher, QString *error = nullptr);
bool pairPublisher(const QString &text, const QString &confirmedFingerprint,
                   const QString &label, QString *error = nullptr);
bool revokePublisher(const QString &publisher, QString *error = nullptr);
bool trustedPublishers(QVariantList *publishers, QString *error = nullptr);
bool localRecipientIdentity(QVariantMap *identity, QString *error = nullptr);
bool createRecipientIdentity(const QString &profileId, QString *error = nullptr);
bool parseRecipientCard(const QString &text, QVariantMap *identity, QString *error = nullptr);
bool pairRecipient(const QString &text, const QString &confirmedFingerprint,
                   const QString &label, QString *error = nullptr);
bool pairedRecipients(QVariantList *recipients, QString *error = nullptr);
bool removeRecipient(const QString &profileId, QString *error = nullptr);
bool accepts(const QString &publisher, const QByteArray &publicKey, QString *error = nullptr);
bool sign(const QString &publisher, const QByteArray &statement,
          QByteArray *publicKey, QByteArray *signature, QString *error = nullptr);
bool verify(const QByteArray &publicKey, const QByteArray &statement,
            const QByteArray &signature, QString *error = nullptr);
}
