// input: Shared board model and image cache, owned independently of the QML engine.
// output: Read-only card and expanded preview data with bounded text and versioned URLs.
// pos: Display-only proxy; original MIME and item values never cross into QML.
// update: Keep quick/README.md and application contracts in sync.
#pragma once
#include <QAbstractListModel>
#include <QColor>
#include <QPointer>
#include <QVariantMap>
#include "app/ClipboardBoardSession.h"
#include "ClipboardImageProvider.h"
class ClipboardQuickModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Role { ItemIdRole=Qt::UserRole+101, PreviewTextRole, TypeRole, TitleRole,
        AliasRole, SourceAppRole, TimeRole, PinnedRole, FavoriteRole, PreviewStateRole,
        ImageUrlRole, IconUrlRole, FaviconUrlRole, ColorRole, DisplayDetailRole, FileCountRole,
        // FileCountRole + 1 is the existing search-result board identity role.
        CharacterCountRole=FileCountRole+2, IconAccentColorRole };
    explicit ClipboardQuickModel(ClipboardBoardSession *board,QObject *parent=nullptr,
        std::shared_ptr<ClipboardImageCache> cache={});
    QHash<int,QByteArray> roleNames() const override;
    int rowCount(const QModelIndex &parent=QModelIndex()) const override;
    QVariant data(const QModelIndex &,int role=Qt::DisplayRole) const override;
    bool setData(const QModelIndex &,const QVariant &,int) override { return false; }
    void ensurePreview(const QString &itemId);
    QVariantMap expandedPreview(const QString &itemId) const;
private:
    void refreshImages(int first,int last);
    void pruneImages();
    QString imageKey(const QString &name,const QString &kind) const;
    QPointer<ClipboardBoardSession> board_;
    std::shared_ptr<ClipboardImageCache> cache_;
    struct ImageRef { qint64 key=0; QString url; QColor accentColor; };
    QHash<QString,ImageRef> images_;
    QSet<QString> requestedNames_,pendingNames_;
};
