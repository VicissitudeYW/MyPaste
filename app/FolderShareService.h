// input: Application-owned boards, isolated settings and an explicit exchange directory.
// output: Signed/unsigned versions, manual publisher trust and separate recipient pairing.
// pos: Shared non-visual application service for Widgets and Quick hosts.
// update: Keep app/README.md and folder-sharing verification documentation in sync.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <memory>

class ClipboardApplication;

class FolderShareService final : public QObject {
    Q_OBJECT
public:
    explicit FolderShareService(ClipboardApplication *application, QObject *parent = nullptr);
    ~FolderShareService() override;

    QString folder() const;
    bool configureFolder(const QString &path, QString *error = nullptr);
    QVariantMap state() const;
    QVariantList available() const;
    QVariantList relations() const;
    QVariantMap localIdentity() const;
    QVariantList trustedPublishers() const;
    bool createIdentity();
    bool pairPublisher(const QString &publicIdentity, const QString &confirmedFingerprint, const QString &label);
    bool revokePublisher(const QString &publisherId);
    QVariantMap localRecipientIdentity() const;
    QVariantList pairedRecipients(QString *error = nullptr) const;
    bool createRecipientIdentity();
    bool pairRecipient(const QString &publicCard, const QString &confirmedFingerprint, const QString &label);
    bool removeRecipient(const QString &profileId);
    bool requestPublishAuthenticated(const QString &boardId, const QString &itemId);
    bool requestPublishLinkedRootAuthenticated(const QString &boardId, const QString &itemId);
    bool requestPublishLinkedRoot(const QString &boardId, const QString &itemId);
    bool requestImportAndLink(const QString &shareId, const QString &targetBoardId);
    bool requestPublishUpdate(const QString &boardId, const QString &itemId);
    bool requestApplyUpdate(const QString &shareId, const QString &boardId, const QString &itemId);
    bool requestPublish(const QString &boardId, const QString &itemId);
    bool requestRefresh();
    bool requestImport(const QString &shareId, const QString &targetBoardId);
    void cancel();

signals:
    void stateChanged();
    void availableChanged();
    void configurationChanged();
    void identityChanged();
    void recipientIdentityChanged();

private:
    bool requestLinked(const QString &action, const QString &boardId,
                       const QString &itemId, const QString &shareId = {}, bool authenticated = false);
    class Private;
    std::unique_ptr<Private> d;
};
