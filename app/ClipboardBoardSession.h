// input: Existing board service/model and optional presentation-policy callbacks.
// output: Shared board ownership, checked deletion results, guarded edits and exact-baseline sharing updates.
// pos: Application layer; standalone operation never constructs a QWidget.
// update: Keep app/README.md and widget/README.md in sync.
#pragma once
#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <functional>
#include <optional>
#include "widget/ClipboardBoardModel.h"
#include "utils/ClipboardBoardService.h"
#include "utils/ClipboardImageTransform.h"
class ClipboardBoardSession : public QObject {
    Q_OBJECT
public:
    struct Presentation {
        std::function<void(const QString &,bool)> captured;
        std::function<bool()> shouldNotifyAdded,onFirstPage;
        std::function<void()> load, sync;
        std::function<bool(const ClipboardItem &, QString *)> remove;
        std::function<void(const QByteArray &,const QString &)> alias;
        std::function<void(const QString &)> move;
    };
    explicit ClipboardBoardSession(const QString &category,QObject *parent=nullptr);
    ClipboardBoardModel *model() const { return model_; }
    ClipboardBoardService *service() const { return service_; }
    ClipboardBoardService *boardServiceRef() const { return service_; }
    QString getCategory() const { return service_->category(); }
    Q_INVOKABLE QString combinedPlainTextForItems(const QStringList &itemIds) const;
    QString createTextItem(const QString &text, const QString &alias, QString *errorMessage = nullptr);
    bool importSharedSnapshot(const ClipboardItem &item, QString *errorMessage = nullptr);
    bool sharedItemMime(const QString &itemId, QMap<QString, QByteArray> *mime,
                        QString *errorMessage = nullptr) const;
    bool applySharedUpdate(const QString &itemId, const QByteArray &expectedRevision,
                           const QMap<QString, QByteArray> &mime, QString *errorMessage = nullptr);
    bool renameItem(const QString &itemId, const QString &alias, QString *errorMessage = nullptr);
    bool updateItemText(const QString &itemId, const QString &text, QString *errorMessage = nullptr);
    bool updateItemRichText(const QString &itemId, const QString &editedHtml,
                            const QByteArray &expectedRevision, QString *errorMessage = nullptr);
    QVariantMap itemColorEditDetails(const QString &itemId) const;
    bool updateItemColor(const QString &itemId, const QColor &color,
                         const QByteArray &expectedRevision, QString *errorMessage = nullptr);
    bool requestItemImageTransform(const QString &itemId, ClipboardImageTransformOperation operation,
                                   QString *errorMessage = nullptr);
    bool imageTransformBusy() const;
    bool canUndoItemEdit(const QString &itemId) const;
    bool undoItemEdit(const QString &itemId, QString *errorMessage = nullptr);
    Q_INVOKABLE QVariantMap itemEditDetails(const QString &itemId) const;
    void setRetainAfterHistoryExpiry(bool retain) { retainAfterHistoryExpiry_=retain; }
    void bindPresentation(Presentation callbacks) { presentation_=std::move(callbacks); managed_=true; }
    bool appendLoaded(const ClipboardItem &,bool favorite=false);
    ClipboardItem resolve(const QString &) const;
    void applyPending(const QString &,const ClipboardItem &);
    void applyThumbnail(const QString &,const QPixmap &);
    bool addOneItem(const ClipboardItem &);
    int promoteItem(const QString &);
    QStringList itemNamesInOrder() const;
    void applyItemOrder(const QStringList &);
    bool addAndSaveItem(const ClipboardItem &);
    QStringList trimExpiredItems();
    ClipboardBoardService::ExpiryTrimResult trimExpiredItemsChecked();
    void loadFromSaveDirDeferred();
    void syncFromDiskIncremental();
    QSet<QByteArray> loadAllFingerprints() { return service_->loadAllFingerprints(); }
    void setFavoriteFingerprints(const QSet<QByteArray> &);
    const QSet<QByteArray> &favoriteFingerprints() const { return favorites_; }
    void setItemFavorite(const ClipboardItem &,bool);
    bool removeItemByContent(const ClipboardItem &, QString *errorMessage = nullptr);
    void syncAlias(const QByteArray &,const QString &);
    void mergeDeferredMimeFormats(const QString &,const QMap<QString,QByteArray> &);
    void moveItemByNameToFirst(const QString &);
    void setOcrPending(const QString &name,bool pending) { emit ocrPendingChanged(name,pending); }
    void setVisibleHint(bool visible) { service_->setVisibleHint(visible); }
    void detachPresentation() { presentation_={}; managed_=false; }
signals:
    void itemsArrived(const QList<QPair<QString,ClipboardItem>> &items);
    void pendingArrived(const QString &,const ClipboardItem &);
    void thumbnailArrived(const QString &,const QPixmap &);
    void doubleClicked(const ClipboardItem &);
    void plainTextPasteRequested(const ClipboardItem &);
    void ocrRequested(const ClipboardItem &);
    void itemCountChanged(int);
    void selectionStateChanged();
    void pageStateChanged(int,int);
    void itemStared(const ClipboardItem &);
    void itemUnstared(const ClipboardItem &);
    void aliasChanged(const QByteArray &,const QString &);
    void localPersistenceChanged();
    void itemEdited(const QString &itemId);
    void itemEditUndoChanged();
    void imageTransformBusyChanged();
    void itemImageTransformFinished(const QString &itemId, bool success, const QString &error);
    void ocrPendingChanged(const QString &,bool);
private:
    struct ItemEditUndo {
        ClipboardItem original;
        QByteArray editedFingerprint;
        QByteArray editedMimeRevision;
    };
    bool commitItemEdit(const ClipboardItem &original, const ClipboardItem &edited, QString *errorMessage);
    QByteArray itemMimeRevisionForEdit(ClipboardItem &item) const;
    bool matchesItemSourceForEdit(ClipboardItem &visible, const ClipboardItem &original,
                                  const QByteArray &revision) const;
    bool readOriginalPlainTextForEdit(ClipboardItem &item, QString *text) const;
    bool readColorForEdit(ClipboardItem &item, QColor *color, bool *nativeColor,
                          QString *errorMessage) const;
    bool hasOtherMatchingItemForEdit(const QByteArray &fingerprint, const QString &excludedName) const;
    ClipboardItem currentItemForEditUndo() const;
    void invalidateItemEditUndoIfChanged();
    ClipboardBoardModel *model_;
    ClipboardBoardService *service_;
    Presentation presentation_;
    bool managed_=false;
    bool retainAfterHistoryExpiry_=false;
    QSet<QByteArray> favorites_;
    std::optional<ItemEditUndo> itemEditUndo_;
    bool itemEditSaveInProgress_=false;
    bool imageTransformBusy_=false;
    quint64 imageTransformGeneration_=0;
};
