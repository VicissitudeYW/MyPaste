// input: Board service events and stable item identities.
// output: Shared lifetime/data mutation; legacy pagination remains a presentation policy.
// pos: Application board session, GUI-thread only; disk work stays with existing service.
// update: Keep app/README.md in sync.
#include "ClipboardBoardSession.h"
#include "widget/ClipboardBoardActionService.h"
#include "utils/MPasteSettings.h"
#include "data/LocalSaver.h"
#include <QFileInfo>
#include <QSet>
ClipboardBoardSession::ClipboardBoardSession(const QString &c,QObject *p)
    :QObject(p),model_(new ClipboardBoardModel(this)),service_(new ClipboardBoardService(c,this)) {
    connect(service_,&ClipboardBoardService::itemsLoaded,this,[this](const auto &items) {
        if(!managed_) for(const auto &entry:items) appendLoaded(entry.second);
        emit itemsArrived(items); if(!managed_) emit itemCountChanged(model_->rowCount());
    });
    connect(service_,&ClipboardBoardService::pendingItemReady,this,[this](const QString &name,const ClipboardItem &item) {
        if(!managed_) applyPending(name,item);
        emit pendingArrived(name,item);
    });
    connect(service_,&ClipboardBoardService::thumbnailReady,this,[this](const QString &name,const QPixmap &image) {
        if(!managed_) applyThumbnail(name,image);
        emit thumbnailArrived(name,image);
    });
    connect(service_,&ClipboardBoardService::localPersistenceChanged,this,[this] { if(!managed_) emit localPersistenceChanged(); });
}
bool ClipboardBoardSession::appendLoaded(const ClipboardItem &item,bool favorite) {
    if(item.getName().isEmpty() || model_->rowForName(item.getName())>=0) return false;
    const bool starred=favorite || getCategory()==MPasteSettings::STAR_CATEGORY_NAME || favorites_.contains(item.fingerprint());
    if(item.isPinned()) {
        int row=0; while(row<model_->rowCount() && model_->itemAt(row).isPinned()) ++row;
        model_->insertItem(row,item,starred);
    } else model_->appendItem(item,starred);
    return true;
}
ClipboardItem ClipboardBoardSession::resolve(const QString &name) const {
    const int row=model_->rowForName(name);
    return row<0 ? ClipboardItem() : model_->itemAt(row);
}
QString ClipboardBoardSession::combinedPlainTextForItems(const QStringList &itemIds) const {
    QSet<QString> remaining;
    for(const QString &itemId:itemIds) {
        if(itemId.isEmpty()) return {};
        remaining.insert(itemId);
    }
    if(remaining.size()<2) return {};

    QStringList textParts;
    textParts.reserve(remaining.size());
    for(int row=0;row<model_->rowCount();++row) {
        const auto item=model_->itemAt(row);
        if(!remaining.contains(item.getName())) continue;
        const auto type=item.getContentType();
        if(type!=Text && type!=Link && type!=RichText) return {};
        textParts.append(item.getNormalizedText());
        remaining.remove(item.getName());
    }
    if(!remaining.isEmpty() || textParts.size()<2) return {};
    return textParts.join(QStringLiteral("\n\n"));
}
void ClipboardBoardSession::applyPending(const QString &name,const ClipboardItem &item) {
    const int row=model_->rowForName(name);
    if(row<0 || item.getName()!=name) return;
    auto updated=item; const auto current=model_->itemAt(row);
    const bool metadata=current.getAlias()!=updated.getAlias() || current.isPinned()!=updated.isPinned();
    updated.setAlias(current.getAlias()); updated.setPinned(current.isPinned());
    model_->updateItem(row,updated);
    if(metadata) ClipboardBoardActionService::persistItemMetadata(service_,model_,row,updated);
}
void ClipboardBoardSession::applyThumbnail(const QString &name,const QPixmap &thumbnail) {
    const int row=model_->rowForName(name); if(row<0 || thumbnail.isNull()) return;
    auto item=model_->itemAt(row); item.setThumbnail(thumbnail); model_->updateItem(row,item);
}
bool ClipboardBoardSession::addAndSaveItem(const ClipboardItem &source) {
    if(source.getName().isEmpty()) return false;
    if(model_->rowForMatchingItem(source)>=0 || model_->rowForFingerprint(source.fingerprint())>=0) {
        addOneItem(source); return false;
    }
    if(const auto *indexed=service_->indexedItemForFingerprint(source.fingerprint())) {
        if(QFileInfo::exists(indexed->filePath)) {
            const QString path=indexed->filePath,name=indexed->name;
            auto existing=service_->loadItemLight(path,true);
            if(existing.getName().isEmpty()) return false;
            appendLoaded(existing); moveItemByNameToFirst(name);
            if(presentation_.captured) presentation_.captured(name,false);
            return false;
        }
    }
    const bool added=addOneItem(source);
    if(added) service_->processPendingItemAsync(source,source.getName());
    return added;
}
bool ClipboardBoardSession::addOneItem(const ClipboardItem &source) {
    if(source.getName().isEmpty()) return false;
    int row=model_->rowForMatchingItem(source);
    if(row<0) row=model_->rowForFingerprint(source.fingerprint());
    if(row>=0) {
        const auto current=model_->itemAt(row);
        const bool richer=source.getContentType()==RichText && current.getContentType()==RichText
            && source.getNormalizedText().size()>current.getNormalizedText().size();
        const bool upgrade=current.getContentType()==Text && source.getContentType()!=Text;
        const bool missing=!current.hasThumbnail() && current.getNormalizedText().trimmed().isEmpty()
            && current.getContentType()!=Color;
        if(richer || upgrade || missing) {
            auto updated=source; updated.setName(current.getName());
            updated.setAlias(current.getAlias()); updated.setPinned(current.isPinned());
            model_->updateItem(row,updated); service_->processPendingItemAsync(updated,updated.getName());
        }
        if(row!=0 || (presentation_.onFirstPage && !presentation_.onFirstPage())) moveItemByNameToFirst(current.getName());
        if(presentation_.captured) presentation_.captured(current.getName(),false);
        return false;
    }
    int rowToInsert=0;
    while(rowToInsert<model_->rowCount() && model_->itemAt(rowToInsert).isPinned()) ++rowToInsert;
    model_->insertItem(rowToInsert,source,getCategory()==MPasteSettings::STAR_CATEGORY_NAME || favorites_.contains(source.fingerprint()));
    if(!presentation_.shouldNotifyAdded || presentation_.shouldNotifyAdded()) service_->notifyItemAdded();
    if(presentation_.captured) presentation_.captured(source.getName(),true);
    else { trimExpiredItems(); emit itemCountChanged(model_->rowCount()); }
    return true;
}
QStringList ClipboardBoardSession::trimExpiredItems() {
    if(retainAfterHistoryExpiry_) return {};
    const auto removed=service_->trimExpiredItems(MPasteSettings::getInst()->historyRetentionCutoff());
    for(const auto &path:removed) {
        const int row=model_->rowForName(QFileInfo(path).completeBaseName());
        if(row>=0) model_->removeItemAt(row);
    }
    return removed;
}
void ClipboardBoardSession::loadFromSaveDirDeferred() {
    if(presentation_.load) { presentation_.load(); return; }
    service_->stopDeferredLoad(); model_->clear(); service_->startAsyncLoad(40,40);
}
void ClipboardBoardSession::syncFromDiskIncremental() {
    if(presentation_.sync) { presentation_.sync(); return; }
    const auto changes=service_->syncIndexIncremental();
    for(const auto &path:changes.removedPaths) {
        const int row=model_->rowForName(QFileInfo(path).completeBaseName());
        if(row>=0) model_->removeItemAt(row);
    }
    for(const auto &path:changes.addedPaths) {
        const auto item=service_->loadItemLight(path,true);
        if(item.getName().isEmpty() || model_->rowForName(item.getName())>=0) continue;
        int row=0;
        while(row<model_->rowCount() && model_->itemAt(row).isPinned()) ++row;
        if(!item.isPinned()) while(row<model_->rowCount() && model_->itemAt(row).getTime()>=item.getTime()) ++row;
        model_->insertItem(row,item,getCategory()==MPasteSettings::STAR_CATEGORY_NAME || favorites_.contains(item.fingerprint()));
    }
    emit itemCountChanged(model_->rowCount());
}
void ClipboardBoardSession::setFavoriteFingerprints(const QSet<QByteArray> &set) {
    favorites_=set;
    for(int i=0;i<model_->rowCount();++i) model_->setFavoriteByFingerprint(model_->itemAt(i).fingerprint(),set.contains(model_->itemAt(i).fingerprint()));
}
void ClipboardBoardSession::setItemFavorite(const ClipboardItem &item,bool favorite) {
    if(favorite) favorites_.insert(item.fingerprint()); else favorites_.remove(item.fingerprint());
    model_->setFavoriteByFingerprint(item.fingerprint(),favorite);
}
void ClipboardBoardSession::removeItemByContent(const ClipboardItem &item) {
    if(presentation_.remove) { presentation_.remove(item); return; }
    ClipboardBoardActionService::removeItem(service_,model_,item);
}
void ClipboardBoardSession::syncAlias(const QByteArray &fp,const QString &alias) {
    if(presentation_.alias) { presentation_.alias(fp,alias); return; }
    const int row=model_->rowForFingerprint(fp); if(row<0) return;
    auto item=model_->itemAt(row); item.setAlias(alias);
    ClipboardBoardActionService::persistItemMetadata(service_,model_,row,item);
}
void ClipboardBoardSession::mergeDeferredMimeFormats(const QString &name,const QMap<QString,QByteArray> &formats) {
    if(name.isEmpty() || formats.isEmpty()) return;
    const int row=model_->rowForName(name);
    auto item=row>=0 ? model_->itemAt(row) : service_->loadItemLight(service_->filePathForName(name),false);
    if(item.getName().isEmpty()) return;
    item.ensureMimeDataLoaded();
    for(auto i=formats.cbegin();i!=formats.cend();++i) item.setMimeFormat(i.key(),i.value());
    item.reclassifyContentType();
    if(row>=0) model_->updateItem(row,item);
    service_->saveItemQuiet(item);
}
int ClipboardBoardSession::promoteItem(const QString &name) {
    const int row=model_->rowForName(name); if(row<0) return row;
    auto item=model_->itemAt(row);
    if(!item.isPinned()) {
        item.setTime(QDateTime::currentDateTime());
        const QString path=item.sourceFilePath().isEmpty() ? service_->filePathForName(name) : item.sourceFilePath();
        if(QFileInfo::exists(path)) { LocalSaver saver; saver.updateTimestamp(path,item.getTime(),name); }
        model_->updateItem(row,item); service_->updateIndexedItemTime(name,item.getTime());
    }
    service_->moveIndexedItemToFront(name);
    int target=0;
    if(!item.isPinned()) while(target<model_->rowCount() && model_->itemAt(target).isPinned()) ++target;
    if(target!=row && target<model_->rowCount()) model_->moveItemToRow(row,target);
    return target;
}
QStringList ClipboardBoardSession::itemNamesInOrder() const {
    QStringList names;
    names.reserve(model_->rowCount());
    for(int row=0;row<model_->rowCount();++row) names.append(model_->itemAt(row).getName());
    return names;
}
void ClipboardBoardSession::applyItemOrder(const QStringList &requestedOrder) {
    QStringList desiredOrder;
    desiredOrder.reserve(model_->rowCount());
    QSet<QString> included;
    for(const QString &name:requestedOrder) {
        if(name.isEmpty() || included.contains(name)) continue;
        if(model_->rowForName(name)<0) continue;
        desiredOrder.append(name);
        included.insert(name);
    }
    for(const QString &name:itemNamesInOrder()) {
        if(!included.contains(name)) {
            desiredOrder.append(name);
            included.insert(name);
        }
    }
    for(int targetRow=0;targetRow<desiredOrder.size();++targetRow) {
        const int currentRow=model_->rowForName(desiredOrder.at(targetRow));
        if(currentRow>=0 && currentRow!=targetRow) model_->moveItemToRow(currentRow,targetRow);
    }
}
void ClipboardBoardSession::moveItemByNameToFirst(const QString &name) {
    if(presentation_.move) presentation_.move(name); else promoteItem(name);
}
