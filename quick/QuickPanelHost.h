// input: Window-independent application commands and the owned search model.
// output: Resizable Quick surface with screen-bounded floating text previews, conservative selection pruning and guarded drafts.
// pos: Optional Quick top-level surface.
// update: Keep quick/README.md in sync.
#pragma once
#include <QObject>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRect>
#include <QSortFilterProxyModel>
#include <QAbstractItemModel>
#include <memory>
#include "app/ClipboardApplication.h"
#include "ClipboardQuickModel.h"
#include "QuickBoardMetadataStore.h"
#include "QuickBoardSearchFilter.h"
class QQmlApplicationEngine;
class QMimeData;
class QScreen;
class QThread;
class QDialog;
class QuickPanelAcrylicBackdrop;
class QuickPanelHost final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel* itemModel READ displayModel NOTIFY boardChanged)
    Q_PROPERTY(QAbstractItemModel* pasteStackModel READ pasteStackModel CONSTANT)
    Q_PROPERTY(int pasteStackCount READ pasteStackCount NOTIFY pasteStackChanged)
    Q_PROPERTY(QVariantMap expandedPreview READ expandedPreview NOTIFY expandedPreviewChanged)
    Q_PROPERTY(QVariantMap ocrResult READ ocrResult NOTIFY ocrResultChanged)
    Q_PROPERTY(QVariantMap writingResult READ writingResult NOTIFY writingResultChanged)
    Q_PROPERTY(bool localRelatedItemsEnabled READ localRelatedItemsEnabled NOTIFY localWritingConfigurationChanged)
    Q_PROPERTY(bool linkActionPending READ linkActionPending NOTIFY linkActionPendingChanged)
    Q_PROPERTY(bool pasteStackCanUndo READ pasteStackCanUndo NOTIFY pasteStackChanged)
    Q_PROPERTY(bool pasteStackCollecting READ isPasteStackCollecting NOTIFY pasteStackCollectingChanged)
    Q_PROPERTY(QStringList boardIds READ boardIds NOTIFY navigationBoardsChanged)
    Q_PROPERTY(QVariantList navigationBoards READ navigationBoards NOTIFY navigationBoardsChanged)
    Q_PROPERTY(QVariantList archivedBoards READ archivedBoards NOTIFY navigationBoardsChanged)
    Q_PROPERTY(QStringList boardPalette READ boardPalette CONSTANT)
    Q_PROPERTY(QString selectedBoard READ selectedBoard NOTIFY boardChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool statusIsError READ statusIsError NOTIFY statusChanged)
    Q_PROPERTY(QString searchQuery READ filterText NOTIFY searchChanged)
    Q_PROPERTY(bool globalSearchEnabled READ globalSearchEnabled NOTIFY globalSearchEnabledChanged)
    Q_PROPERTY(bool searchFiltersActive READ searchFiltersActive NOTIFY searchFiltersChanged)
    Q_PROPERTY(int searchType READ searchType NOTIFY searchFiltersChanged)
    Q_PROPERTY(QString searchSourceApp READ searchSourceApp NOTIFY searchFiltersChanged)
    Q_PROPERTY(int searchPeriod READ searchPeriod NOTIFY searchFiltersChanged)
    Q_PROPERTY(QVariantList searchTypeOptions READ searchTypeOptions CONSTANT)
    Q_PROPERTY(QVariantList searchPeriodOptions READ searchPeriodOptions CONSTANT)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool autoPasteEnabled READ autoPasteEnabled CONSTANT)
    Q_PROPERTY(bool dark READ dark NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantMap contrastPalette READ contrastPalette NOTIFY appearanceChanged)
    Q_PROPERTY(bool animationsEnabled READ animationsEnabled NOTIFY motionPreferencesChanged)
    Q_PROPERTY(bool presentationVisible READ presentationVisible NOTIFY presentationVisibilityChanged)
    Q_PROPERTY(bool nativeItemDragEnabled READ nativeItemDragEnabled CONSTANT)
    Q_PROPERTY(int motionDuration READ motionDuration CONSTANT)
    Q_PROPERTY(QString uiFontFamily READ uiFontFamily CONSTANT)
    Q_PROPERTY(QRect availableWorkArea READ availableWorkArea NOTIFY workAreaChanged)
public:
    // Preserve the host API while search owns the single period definition.
    using SearchPeriod = QuickBoardSearchFilter::SearchPeriod;
    static constexpr SearchPeriod AnyTime = SearchPeriod::AnyTime;
    static constexpr SearchPeriod Today = SearchPeriod::Today;
    static constexpr SearchPeriod LastSevenDays = SearchPeriod::LastSevenDays;
    enum class StatusTone { Error, Success, Info };

    explicit QuickPanelHost(ClipboardApplication *,QObject *parent=nullptr,QString metadataPath={});
    ~QuickPanelHost() override;
    bool initialize(QString *error=nullptr);
    QQuickWindow *window() const { return window_; }
#ifdef MPASTE_BUILD_TESTS
    quintptr acrylicBackdropWindowForTesting() const;
#endif
    QSortFilterProxyModel *displayModel() const;
    QAbstractItemModel *pasteStackModel() const;
    QVariantMap expandedPreview() const;
    QVariantMap ocrResult() const { return ocrResult_; }
    QVariantMap writingResult() const;
    bool localRelatedItemsEnabled() const;
    bool linkActionPending() const { return linkActionPending_; }
    int pasteStackCount() const;
    bool pasteStackCanUndo() const;
    bool isPasteStackCollecting() const;
    QString filterText() const { return filterText_; }
    bool globalSearchEnabled() const;
    bool searchFiltersActive() const;
    bool hasSearchCriteria() const;
    int searchType() const;
    QString searchSourceApp() const;
    int searchPeriod() const;
    QVariantList searchTypeOptions() const;
    QVariantList searchPeriodOptions() const;
    QStringList boardIds() const;
    QVariantList navigationBoards() const;
    QVariantList archivedBoards() const;
    QStringList boardPalette() const { return QuickBoardMetadataStore::colorPalette(); }
    QString selectedBoard() const { return selectedBoard_; }
    QString status() const { return status_; }
    StatusTone statusTone() const { return statusTone_; }
    bool statusIsError() const { return statusTone_ == StatusTone::Error; }
    bool dark() const;
    QVariantMap contrastPalette() const;
    bool loading() const { return loadingBoards_.value(selectedBoard_,false); }
    bool autoPasteEnabled() const;
    bool animationsEnabled() const;
    bool presentationVisible() const { return presentationVisible_; }
    bool nativeItemDragEnabled() const;
    std::unique_ptr<QMimeData> nativeItemDragMimeData(const QString &boardId, const QString &itemId) const;
    int motionDuration() const { return kMotionDurationMs; }
    QString uiFontFamily() const { return uiFontFamily_; }
    QRect availableWorkArea() const;
    Q_INVOKABLE void selectBoard(const QString &);
    Q_INVOKABLE void setSearch(const QString &);
    Q_INVOKABLE void setGlobalSearchEnabled(bool enabled);
    Q_INVOKABLE void setSearchFilters(int type, const QString &sourceApp, int period);
    Q_INVOKABLE void clearSearchFilters();
    Q_INVOKABLE void clearSearchCriteria();
    Q_INVOKABLE QVariantList searchSourceOptions() const;
    Q_INVOKABLE void showPanel();
    Q_INVOKABLE void hidePanel();
    Q_INVOKABLE void resizePanelHeight(int preferredHeight);
    Q_INVOKABLE void completeAnimatedHide();
    Q_INVOKABLE bool createBoard(const QString &title,const QString &color);
    Q_INVOKABLE bool updateBoardMetadata(const QString &boardId,const QString &title,const QString &color);
    Q_INVOKABLE bool archiveBoard(const QString &boardId);
    Q_INVOKABLE bool restoreBoard(const QString &boardId);
    Q_INVOKABLE bool canMoveBoard(const QString &boardId,int direction) const;
    Q_INVOKABLE bool moveBoard(const QString &boardId,int direction);
    Q_INVOKABLE bool addItemToBoard(const QString &sourceBoardId,const QString &itemId,const QString &targetBoardId);
    Q_INVOKABLE int addItemsToBoard(const QVariantList &entries,const QString &targetBoardId);
    Q_INVOKABLE QVariantMap itemEditorData(const QString &boardId, const QString &itemId);
    Q_INVOKABLE QVariantMap itemColorEditorData(const QString &boardId, const QString &itemId);
    Q_INVOKABLE QVariantMap itemLinkActionDetails(const QString &boardId, const QString &itemId) const;
    Q_INVOKABLE bool performItemLinkAction(const QString &boardId, const QString &itemId, const QString &action);
    Q_INVOKABLE QString createTextItem(const QString &boardId, const QString &text);
    Q_INVOKABLE bool renameItem(const QString &boardId, const QString &itemId, const QString &title);
    Q_INVOKABLE bool editItemText(const QString &boardId, const QString &itemId, const QString &text);
    Q_INVOKABLE bool editItemText(const QString &boardId, const QString &itemId,
                                 const QString &text, const QString &expectedRevision);
    Q_INVOKABLE bool editItemRichText(const QString &boardId, const QString &itemId,
                                    const QString &html, const QString &expectedRevision);
    Q_INVOKABLE bool editItemColor(const QString &boardId, const QString &itemId,
                                  const QString &rgbHex, double alpha, const QString &expectedRevision);
    Q_INVOKABLE bool transformItemImage(const QString &boardId, const QString &itemId,
                                       const QString &operation);
    Q_INVOKABLE bool boardItemImageTransformBusy(const QString &boardId) const;
    Q_INVOKABLE bool canUndoBoardItemEdit(const QString &boardId, const QString &itemId) const;
    Q_INVOKABLE bool undoBoardItemEdit(const QString &boardId, const QString &itemId);
    Q_INVOKABLE bool startNativeItemDrag(const QString &boardId, const QString &itemId);
    Q_INVOKABLE bool startNativePasteStackEntryDrag(const QString &entryId, QQuickItem *handle);
    Q_INVOKABLE bool moveItemWithinBoard(const QString &boardId,const QString &itemId,
        const QString &targetItemId,bool before);
    Q_INVOKABLE QString itemIdAtFilteredIndex(int index) const;
    Q_INVOKABLE QString resultBoardId(int row) const;
    Q_INVOKABLE QString resultItemId(int row) const;
    Q_INVOKABLE QVariantList selectionEntries() const;
    Q_INVOKABLE bool selectionChangeNeedsPrune(const QList<int> &roles) const;
    Q_INVOKABLE bool pasteItem(const QString &,bool plainText=false);
    Q_INVOKABLE bool pasteBoardItem(const QString &boardId, const QString &itemId, bool plainText);
    Q_INVOKABLE bool pasteItems(const QStringList &itemIds);
    Q_INVOKABLE bool pasteSearchResults(const QVariantList &entries);
    Q_INVOKABLE int addItemsToPasteStack(const QStringList &itemIds);
    Q_INVOKABLE int addSearchResultsToPasteStack(const QVariantList &entries);
    Q_INVOKABLE int showSearchResultInBoard(const QString &boardId, const QString &itemId);
    Q_INVOKABLE int showSearchResultInHistory(const QString &boardId, const QString &itemId);
    Q_INVOKABLE bool movePasteStackEntry(int fromRow,int toRow);
    Q_INVOKABLE void reversePasteStack();
    Q_INVOKABLE bool undoPasteStackConsumption();
    Q_INVOKABLE bool setPasteStackCollecting(bool collecting);
    Q_INVOKABLE void clearPasteStack();
    Q_INVOKABLE bool pasteNextFromStack();
    Q_INVOKABLE bool pasteAllFromStack();
    Q_INVOKABLE void preparePreview(const QString &);
    Q_INVOKABLE void prepareBoardPreview(const QString &boardId, const QString &itemId);
    Q_INVOKABLE bool openExpandedPreview(const QString &itemId);
    Q_INVOKABLE bool openBoardExpandedPreview(const QString &boardId, const QString &itemId);
    Q_INVOKABLE void clearExpandedPreview();
    Q_INVOKABLE bool requestItemOcr(const QString &boardId, const QString &itemId);
    Q_INVOKABLE bool refreshItemOcr();
    Q_INVOKABLE bool copyOcrResult();
    Q_INVOKABLE void clearOcrResult();
    Q_INVOKABLE bool requestItemRewrite(const QString &boardId, const QString &itemId);
    Q_INVOKABLE bool requestRelatedItems(const QString &boardId, const QString &itemId);
    Q_INVOKABLE int showRelatedItem(const QString &itemId);
    Q_INVOKABLE void clearRelatedItems();
    Q_INVOKABLE bool copyWritingResult();
    Q_INVOKABLE void clearWritingResult();
    Q_INVOKABLE void openLocalWritingSettings();
    Q_INVOKABLE void openHistoryRetentionSettings();
    Q_INVOKABLE bool saveBoardItemToFile(const QString &boardId, const QString &itemId);
    bool exportBoardItemToFile(const QString &boardId, const QString &itemId, const QString &filePath);
    void togglePanel();
signals:
    void boardChanged();
    void navigationBoardsChanged();
    void statusChanged();
    void searchChanged();
    void globalSearchEnabledChanged();
    void searchFiltersChanged();
    void loadingChanged();
    void appearanceChanged();
    void motionPreferencesChanged();
    void workAreaChanged();
    void presentationVisibilityChanged();
    void pasteStackChanged();
    void pasteStackCollectingChanged();
    void expandedPreviewChanged();
    void ocrResultChanged();
    void writingResultChanged();
    void localWritingConfigurationChanged();
    void linkActionPendingChanged();
    void itemEditUndoChanged();
    void itemImageTransformStateChanged();
protected:
    bool eventFilter(QObject *,QEvent *) override;
private:
    static constexpr int kMotionDurationMs=140;
    void setStatus(const QString &, StatusTone tone = StatusTone::Error);
    void invalidateLinkAction();
    bool boardMoveIndices(const QString &boardId,int direction,int *boardIndex,int *neighborIndex) const;
    void applyStoredBoardItemOrder(const QString &boardId);
    void setPresentationVisible(bool);
    void hideWindowImmediately();
    bool activateHistoryRetentionSettings();
    bool conflictsWithBuiltinTitle(const QString &title) const;
    void refreshExpandedPreviewImage();
    void invalidateExpandedPreviewImage();
    bool beginItemOcr(const QString &boardId, const QString &itemId, bool forceRefresh);
    bool ocrSourceMatches() const;
    void applyOcrPresentation(const ClipboardApplication::OcrPresentation &state);
    void registerBoardModel(const QString &boardId);
    ClipboardBoardSession *activeBoard(const QString &boardId) const;
    void bindScreen(QScreen *);
    void applyPanelGeometry();
    void schedulePanelMaskUpdate();
    void updatePanelMask();
    QStringList itemIdsInDisplayOrder(const QStringList &itemIds) const;
    QList<QPair<QString, QString>> searchEntriesInDisplayOrder(const QVariantList &entries) const;
    bool pasteCombinedItems(const QList<ClipboardItem> &items);
    bool startStackPaste(QStringList entryIds);
    bool canStartNativeDrag() const;
    Qt::DropAction executeNativeCopyDrag(QObject *source, std::unique_ptr<QMimeData> mime);
    QPointer<ClipboardApplication> application_;
    std::shared_ptr<ClipboardImageCache> images_;
    std::shared_ptr<ClipboardImageCache> expandedImages_;
    std::shared_ptr<ClipboardImageCache> ocrImages_;
    QMap<QString,ClipboardQuickModel*> models_;
    QMap<QString,bool> loadingBoards_;
    QStringList baseBoardIds_;
    QList<QuickBoardMetadata> customBoards_;
    QuickBoardMetadataStore metadataStore_;
    bool metadataWritable_=true;
    QuickBoardSearchFilter *filter_;
    QString selectedBoard_,filterText_,status_;
    StatusTone statusTone_ = StatusTone::Info;
    quint64 statusGeneration_ = 0;
    std::unique_ptr<QQmlApplicationEngine> engine_;
#ifdef Q_OS_WIN
    std::unique_ptr<QuickPanelAcrylicBackdrop> acrylicBackdrop_;
#endif
    QPointer<QQuickWindow> window_;
    QPointer<QDialog> historyRetentionDialog_;
    QString expandedPreviewBoardId_;
    QString expandedPreviewId_;
    QPointer<ClipboardQuickModel> expandedPreviewModel_;
    QPointer<ClipboardBoardSession> expandedPreviewBoard_;
    QList<QMetaObject::Connection> expandedPreviewConnections_;
    QPointer<QThread> expandedImageThread_;
    quint64 expandedImageGeneration_ = 0;
    QByteArray expandedImageFingerprint_;
    int expandedImageContentType_ = -1;
    QString expandedImageUrl_;
    QString expandedImageError_;
    QSize expandedImageSize_;
    bool expandedImageLoading_ = false;
    QVariantMap ocrResult_;
    QByteArray ocrResultFingerprint_;
    qint64 ocrImageCacheKey_ = 0;
    QString ocrImageToken_;
    QList<QMetaObject::Connection> ocrResultConnections_;
    quint64 ocrResultGeneration_ = 0;
    quint64 writingResultGeneration_ = 0;
    quint64 linkActionGeneration_ = 0;
    bool linkActionPending_ = false;
    int preferredPanelHeight_ = 360;
    QString uiFontFamily_;
    QPointer<QScreen> geometryScreen_;
    QMetaObject::Connection availableGeometryConnection_;
    WId target_=0;
    quint32 targetProcessId_=0;
    quint32 targetThreadId_=0;
    bool publicationHide_=false;
    bool activatedThisShow_=false;
#ifdef Q_OS_WIN
    bool panelMaskUpdateQueued_=false;
    bool panelSurfaceAvailable_=false;
#endif
    bool presentationVisible_=false;
    bool hideAnimationPending_=false;
    bool nativeDragInProgress_=false;
    quint64 showCycle_=0;

};
