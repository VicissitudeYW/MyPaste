// input: Application-owned boards, isolated settings and an explicit exchange directory.
// output: Cancellable snapshots and explicit linked version publication/import/application.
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

private:
    bool requestLinked(const QString &action, const QString &boardId,
                       const QString &itemId, const QString &shareId = {});
    class Private;
    std::unique_ptr<Private> d;
};
