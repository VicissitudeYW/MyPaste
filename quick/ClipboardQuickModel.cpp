// input: Shared model notifications on the GUI thread.
// output: Safe card text, visible source icon snapshots, known photo dimensions and preview-state notifications.
// pos: Quick adapter, performs no lazy MIME reads.
// update: Keep quick/README.md in sync.
#include "ClipboardQuickModel.h"
#include "QuickCardIcons.h"
ClipboardQuickModel::ClipboardQuickModel(ClipboardBoardSession *board,QObject *parent,
        std::shared_ptr<ClipboardImageCache> cache)
    :QAbstractListModel(parent),board_(board),cache_(cache ? std::move(cache) : std::make_shared<ClipboardImageCache>()) {
    // Do not derive from a proxy: its public sourceModel property would expose
    // the raw ClipboardItem model to QML despite a display-role whitelist.
    connect(board->model(),&QAbstractItemModel::rowsAboutToBeInserted,this,[this](const QModelIndex &,int first,int last) { beginInsertRows({},first,last); });
    connect(board->model(),&QAbstractItemModel::rowsInserted,this,[this](const QModelIndex &,int first,int last) {
        endInsertRows(); refreshImages(first,last);
    });
    connect(board->model(),&QAbstractItemModel::rowsAboutToBeRemoved,this,[this](const QModelIndex &,int first,int last) { beginRemoveRows({},first,last); });
    connect(board->model(),&QAbstractItemModel::rowsRemoved,this,[this] { endRemoveRows(); pruneImages(); });
    connect(board->model(),&QAbstractItemModel::rowsAboutToBeMoved,this,[this](const QModelIndex &,int first,int last,const QModelIndex &,int destination) { beginMoveRows({},first,last,{},destination); });
    connect(board->model(),&QAbstractItemModel::rowsMoved,this,[this] { endMoveRows(); });
    connect(board->model(),&QAbstractItemModel::modelAboutToBeReset,this,[this] { beginResetModel(); });
    connect(board->model(),&QAbstractItemModel::modelReset,this,[this] { endResetModel(); pruneImages(); refreshImages(0,rowCount()-1); });
    connect(board,&QObject::destroyed,this,[this] { beginResetModel(); board_=nullptr; pruneImages(); endResetModel(); });
    connect(board->model(),&QAbstractItemModel::dataChanged,this,[this](const QModelIndex &first,const QModelIndex &last,const QList<int> &roles) {
        refreshImages(first.row(),last.row());
        // Only this exact source notification has presentation-only semantics.
        // Generic updateItem includes ItemRole and must retain all-role invalidation.
        const QList<int> publicRoles = roles == QList<int>{ClipboardBoardModel::PreviewStateRole}
            ? QList<int>{PreviewStateRole,ImageUrlRole,IconUrlRole,FaviconUrlRole,IconAccentColorRole} : QList<int>{};
        emit dataChanged(index(first.row(),0),index(last.row(),0),publicRoles);
    });
    connect(board,&ClipboardBoardSession::thumbnailArrived,this,[this](const QString &name,const QPixmap &image) {
        pendingNames_.remove(name);
        if(!board_) return;
        const int row=board_->model()->rowForName(name);
        if(row>=0) board_->model()->setPreviewState(row,image.isNull() ? ClipboardBoardModel::PreviewUnavailable : ClipboardBoardModel::PreviewReady);
    });
    refreshImages(0,rowCount()-1);
}
int ClipboardQuickModel::rowCount(const QModelIndex &parent) const { return !parent.isValid() && board_ ? board_->model()->rowCount() : 0; }
QHash<int,QByteArray> ClipboardQuickModel::roleNames() const {
    return {{ItemIdRole,"itemId"},{PreviewTextRole,"previewText"},{TypeRole,"contentType"},
        {TitleRole,"title"},{AliasRole,"alias"},{SourceAppRole,"sourceApp"},{TimeRole,"copiedAt"},
        {PinnedRole,"pinned"},{FavoriteRole,"favorite"},{PreviewStateRole,"previewState"},
        {ImageUrlRole,"imageUrl"},{IconUrlRole,"iconUrl"},{IconAccentColorRole,"iconAccentColor"},
        {FaviconUrlRole,"faviconUrl"},{ColorRole,"itemColor"},
        {DisplayDetailRole,"displayDetail"},{FileCountRole,"fileCount"},{CharacterCountRole,"characterCount"}};
}
QVariant ClipboardQuickModel::data(const QModelIndex &index,int role) const {
    if(!board_ || !index.isValid() || index.row()<0 || index.row()>=rowCount()) return {};
    const auto *item=board_->model()->itemPtrAt(index.row());
    if(!item) return {};
    switch(role) {
    case ItemIdRole: return item->getName();
    case Qt::DisplayRole:
    case PreviewTextRole: return item->getNormalizedTextPreview(512);
    case TypeRole: return int(item->getContentType());
    case TitleRole: return item->getTitle().left(512);
    case AliasRole: return item->getAlias().left(512);
    case SourceAppRole: return item->getSourceApp().left(128);
    case TimeRole: return item->getTime();
    case PinnedRole: return item->isPinned();
    case FavoriteRole: return board_->model()->isFavorite(index.row());
    case PreviewStateRole: return int(board_->model()->previewState(index.row()));
    case ImageUrlRole: return images_.value(imageKey(item->getName(),"thumbnail")).url;
    case IconUrlRole: return images_.value(imageKey(item->getName(),"icon")).url;
    case IconAccentColorRole: {
        const QColor accent = images_.value(imageKey(item->getName(),"icon")).accentColor;
        return accent.isValid() ? accent.name() : QString();
    }
    case FaviconUrlRole: return images_.value(imageKey(item->getName(),"favicon")).url;
    case ColorRole: {
        const auto color=item->getColor();
        return color.isValid() || item->getContentType()!=Color ? color : QColor(item->getNormalizedTextPreview(128).trimmed());
    }
    case FileCountRole: return item->getContentType()==File ? item->getNormalizedUrls().size() : 0;
    case CharacterCountRole: return item->normalizedTextLength();
    case DisplayDetailRole: {
        const auto type=item->getContentType();
        if(type==Image) {
            const QSize size=item->knownImagePixelSize();
            return size.isEmpty() ? QString() : QStringLiteral("%1 × %2").arg(size.width()).arg(size.height());
        }
        const auto urls=item->getNormalizedUrls(); // Cached light metadata; never ensureMimeDataLoaded.
        if(type==File) return urls.isEmpty() ? QString() : urls.first().fileName().left(256);
        if(type==Link) {
            const QUrl url(!item->getUrl().isEmpty() ? item->getUrl()
                : !urls.isEmpty() ? urls.first().toString() : item->getNormalizedText().trimmed());
            // Display only the host: never credentials, path, query or fragment.
            return (url.scheme()=="https" || url.scheme()=="http") ? url.host().left(256) : QString();
        }
        return QString();
    }
    default: return {};
    }
}
QString ClipboardQuickModel::imageKey(const QString &name,const QString &kind) const {
    // Length prefix makes arbitrary user category/item names unambiguous.
    const auto category=board_ ? board_->getCategory() : QString();
    return QString::number(category.size())+":"+category+QString::number(name.size())+":"+name+":"+kind;
}
void ClipboardQuickModel::refreshImages(int first,int last) {
    if(!board_) return;
    for(int row=qMax(0,first);row<=last && row<rowCount();++row) {
        const auto *item=board_->model()->itemPtrAt(row); if(!item) continue;
        if(!requestedNames_.contains(item->getName())) continue;
        const QPair<QString,QPixmap> values[]={{"thumbnail",item->thumbnail()},{"icon",item->getIcon()},{"favicon",item->getFavicon()}};
        for(const auto &value:values) {
            const auto key=imageKey(item->getName(),value.first);
            const bool isIcon = value.first == QStringLiteral("icon");
            const auto ref = images_.constFind(key);
            if(ref != images_.cend() && ref->key == value.second.cacheKey()
                && (value.second.isNull() || (isIcon && ref->url.isEmpty()) || cache_->contains(ref->url.mid(18)))) continue;
            const auto image = value.second.toImage();
            const auto visible = isIcon ? QuickCardIcons::visibleImage(image) : image;
            const auto accent = isIcon ? QuickCardIcons::accentColor(visible) : QColor();
            const auto token=cache_->publish(key, visible);
            images_.insert(key,{value.second.cacheKey(),token.isEmpty() ? QString() : "image://clipboard/"+token,accent});
        }
    }
}
void ClipboardQuickModel::ensurePreview(const QString &name) {
    if(!board_) return;
    const int row=board_->model()->rowForName(name); if(row<0) return;
    requestedNames_.insert(name); refreshImages(row,row);
    emit dataChanged(index(row,0),index(row,0),{ImageUrlRole,IconUrlRole,FaviconUrlRole,IconAccentColorRole});
    const auto item=board_->model()->itemAt(row);
    if(item.thumbnail().isNull() && item.hasThumbnailHint() && !pendingNames_.contains(name)) {
        pendingNames_.insert(name); board_->model()->setPreviewState(row,ClipboardBoardModel::PreviewLoading);
        board_->service()->requestThumbnailAsync(name,item.sourceFilePath().isEmpty() ? board_->service()->filePathForName(name) : item.sourceFilePath());
    }
}
QVariantMap ClipboardQuickModel::expandedPreview(const QString &itemId) const {
    if (!board_ || itemId.isEmpty()) return {};
    const int row = board_->model()->rowForName(itemId);
    const auto *item = board_->model()->itemPtrAt(row);
    if (!item) return {};

    const QModelIndex entry = index(row);
    const QString alias = item->getAlias();
    const QString title = alias.isEmpty() ? item->getTitle() : alias;
    constexpr qsizetype maxBodyLength = 65536;
    const QString text = item->getNormalizedText();
    QString body = text.left(maxBodyLength);
    if (text.size() > maxBodyLength) body.append(QChar(0x2026));
    return {
        {QStringLiteral("available"), true},
        {QStringLiteral("title"), title.left(512)},
        {QStringLiteral("body"), body},
        {QStringLiteral("sourceApp"), data(entry, SourceAppRole)},
        {QStringLiteral("contentType"), data(entry, TypeRole)},
        {QStringLiteral("copiedAt"), data(entry, TimeRole)},
        {QStringLiteral("imageUrl"), data(entry, ImageUrlRole)},
        {QStringLiteral("itemColor"), data(entry, ColorRole)}
    };
}
void ClipboardQuickModel::pruneImages() {
    QSet<QString> keep;
    if(board_) for(int row=0;row<rowCount();++row) {
        const auto name=board_->model()->itemAt(row).getName();
        for(const auto &kind:{QString("thumbnail"),QString("icon"),QString("favicon")}) keep.insert(imageKey(name,kind));
    }
    for(auto it=images_.begin();it!=images_.end();) {
        if(keep.contains(it.key())) { ++it; continue; }
        cache_->remove(it.key()); it=images_.erase(it);
    }
    if(board_) for(auto it=requestedNames_.begin();it!=requestedNames_.end();) {
        if(board_->model()->rowForName(*it)<0) { pendingNames_.remove(*it); it=requestedNames_.erase(it); } else ++it;
    }
    if(!board_) { requestedNames_.clear(); pendingNames_.clear(); }
}
