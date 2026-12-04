// input: Boards, clipboard controllers, runtime profile and background services.
// output: App orchestration with capture pause gates and confirmed Windows publication.
// pos: Host-independent application orchestration; publication semantics retained.
// update: Keep app/README.md and widget/README.md in sync.
#include "ClipboardApplication.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScopedValueRollback>
#include <QTimer>
#include <QUuid>
#include <utility>

#include "widget/CopySoundPlayer.h"
#include "ClipboardBoardSession.h"
#include "widget/SyncWatcher.h"
#include "utils/ClipboardBoardService.h"
#include "utils/ClipboardExportService.h"
#include "widget/ClipboardPasteController.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardMonitor.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"
#include "utils/OcrService.h"

// OcrResultDialog class moved to MPasteWidget.cpp — the controller
// only emits ocrStarted/ocrCompleted/ocrFailed signals.

// ---------------------------------------------------------------------------
// Helper functions (moved from MPasteWidget.cpp)
// ---------------------------------------------------------------------------

namespace {

QString elideClipboardLogText(QString text, int maxLen = 48) {
    // Same rule as ClipboardMonitor's elideForLog: no clipboard text in the
    // log unless MPASTE_LOG_CLIPBOARD_TEXT=1 asks for it.
    static const bool logText = qEnvironmentVariableIntValue("MPASTE_LOG_CLIPBOARD_TEXT") != 0;
    if (!logText) {
        return QStringLiteral("<%1 chars>").arg(text.size());
    }
    text.replace(QLatin1Char('\n'), QLatin1Char(' '));
    text.replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (text.size() > maxLen) {
        text.truncate(maxLen);
        text.append(QStringLiteral("..."));
    }
    return text;
}

QString widgetItemSummary(const ClipboardItem &item) {
    return QStringLiteral("type=%1 fp=%2 text=\"%3\" htmlLen=%4 urlCount=%5")
        .arg(item.getContentType())
        .arg(QString::fromLatin1(item.fingerprint().toHex().left(12)))
        .arg(elideClipboardLogText(item.getNormalizedText()))
        .arg(item.getHtml().size())
        .arg(item.getNormalizedUrls().size());
}

// rehydrateClipboardItem is now ClipboardItem::rehydrate().

bool hasUsableMimeData(ClipboardItem item) {
    const QMimeData *mimeData = item.getMimeData();
    return mimeData && !mimeData->formats().isEmpty();
}

} // namespace

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------

ClipboardApplication::ClipboardApplication(
    const QMap<QString, ClipboardBoardSession*> &boardWidgetMap,
    ClipboardBoardSession *clipboardWidget,
    ClipboardBoardSession *staredWidget,
    QObject *parent)
    : ClipboardApplication(boardWidgetMap, clipboardWidget, staredWidget,
          std::make_unique<ClipboardMonitor>(), parent) {}

ClipboardApplication::ClipboardApplication(
    const QMap<QString, ClipboardBoardSession*> &boardWidgetMap,
    ClipboardBoardSession *clipboardWidget,
    ClipboardBoardSession *staredWidget,
    std::unique_ptr<ClipboardMonitor> monitor,
    QObject *parent)
    : QObject(parent)

    , boardWidgetMap_(boardWidgetMap)
    , clipboardWidget_(clipboardWidget)
    , staredWidget_(staredWidget)
    , monitor_(monitor.release())
{
    pasteStack_ = new PasteStackSession(this);
    initClipboard();
    initSound();

    for (auto *board : boardWidgetMap_.values()) {
        connectBoardSignals(board);
    }

    for (auto *session : boardWidgetMap_.values()) {
        connect(session,&QObject::destroyed,this,[this,session] {
            for(auto it=boardWidgetMap_.begin();it!=boardWidgetMap_.end();) {
                if(it.value()==session) it=boardWidgetMap_.erase(it); else ++it;
            }
            if(clipboardWidget_==session) clipboardWidget_=nullptr;
            if(staredWidget_==session) staredWidget_=nullptr;
        });
    }
    setupSyncWatcher();
}

ClipboardApplication::~ClipboardApplication() {
    delete pasteController_; // Its pending publication cleanup still needs the monitor.
    delete monitor_;
}

ClipboardBoardSession *ClipboardApplication::createBoardSession(const QString &boardId) {
    const QUuid uuid(boardId);
    if (uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != boardId
        || boardWidgetMap_.contains(boardId)) {
        return nullptr;
    }
    auto *session = new ClipboardBoardSession(boardId, this);
    boardWidgetMap_.insert(boardId, session);
    connectBoardSignals(session);
    connect(session, &QObject::destroyed, this, [this, boardId]() {
        boardWidgetMap_.remove(boardId);
    });
    return session;
}

// ---------------------------------------------------------------------------
// Init helpers
// ---------------------------------------------------------------------------

void ClipboardApplication::initClipboard() {
    if (!monitor_) monitor_ = new ClipboardMonitor();
    pasteController_ = new ClipboardPasteController(monitor_, this);
    startupCaptureCancelled_ = monitor_->isCapturePaused();
    connect(monitor_, &ClipboardMonitor::capturePausedChanged, this, [this](bool paused) {
        if (paused) {
            startupCaptureCancelled_ = true;
            heldCaptures_.clear();
            setPasteStackCollecting(false);
        }
        emit capturePausedChanged(paused);
    });

    connect(monitor_, &ClipboardMonitor::clipboardActivityObserved,
            this, &ClipboardApplication::clipboardActivityObserved);
    connect(monitor_, &ClipboardMonitor::clipboardUpdated,
            this, &ClipboardApplication::clipboardUpdated);
    connect(monitor_, &ClipboardMonitor::clipboardCopyCaptured, this,
            [this](const ClipboardItem &item, int) {
        if (isCapturePaused() || !pasteStackCollecting_ || !clipboardWidget_ || pasteController_->isPasting()) return;
        const QByteArray lastPaste = pasteController_->lastPastedFingerprint();
        if (!lastPaste.isEmpty() && lastPaste == item.fingerprint()) return;
        pasteStack_->appendItem(clipboardWidget_->getCategory(), item.getName(), item, true);
    });
    connect(monitor_, &ClipboardMonitor::clipboardMimeCompleted,
            this, [this](const QString &itemName, const QMap<QString, QByteArray> &extraFormats) {
        if (isCapturePaused()) return;
        if (clipboardWidget_) clipboardWidget_->mergeDeferredMimeFormats(itemName, extraFormats);
        pasteStack_->mergeCapturedMime(itemName, extraFormats);
    });
}

void ClipboardApplication::initSound() {
    copySoundPlayer_ = new CopySoundPlayer(QStringLiteral(":/resources/resources/sound.wav"), this);
}

void ClipboardApplication::setupSyncWatcher() {
    if (RuntimeProfile::isTest()) return;
    const QString rootDir = QDir::cleanPath(MPasteSettings::getInst()->getSaveDir());
    if (rootDir.isEmpty()) {
        return;
    }

    if (!syncWatcher_) {
        syncWatcher_ = new SyncWatcher(this);
        connect(syncWatcher_, &SyncWatcher::syncRequested, this, [this]() {
            if (!hostVisible_) {
                syncWatcher_->setPendingReload();
                return;
            }
            syncHistoryBoardsIncremental();
        });
    }

    syncWatcher_->setBoardServices(
        clipboardWidget_ ? clipboardWidget_->boardServiceRef() : nullptr,
        staredWidget_ ? staredWidget_->boardServiceRef() : nullptr);

    const QStringList categoryDirs = {
        QDir::cleanPath(rootDir + QDir::separator() + MPasteSettings::CLIPBOARD_CATEGORY_NAME),
        QDir::cleanPath(rootDir + QDir::separator() + MPasteSettings::STAR_CATEGORY_NAME)
    };
    syncWatcher_->setup(rootDir, categoryDirs);
}

// ---------------------------------------------------------------------------
// Board signal wiring
// ---------------------------------------------------------------------------

void ClipboardApplication::connectBoardSignals(ClipboardBoardSession *boardWidget) {
    if (boardWidget == staredWidget_) {
        connect(boardWidget, &ClipboardBoardSession::itemEdited, this, [this] {
            const auto fingerprints = staredWidget_->loadAllFingerprints();
            for (auto *board : std::as_const(boardWidgetMap_)) {
                if (board && board != staredWidget_) board->setFavoriteFingerprints(fingerprints);
            }
        });
    }
    connect(boardWidget, &ClipboardBoardSession::doubleClicked,
            this, [this, boardWidget](const ClipboardItem &item) {
        emit pasteRequested(item, false, boardWidget);
    });

    connect(boardWidget, &ClipboardBoardSession::plainTextPasteRequested,
            this, [this](const ClipboardItem &item) {
        emit pasteRequested(item, true, nullptr);
    });

    connect(boardWidget, &ClipboardBoardSession::ocrRequested,
            this, [this, boardWidget](const ClipboardItem &item) {
        handleOcrRequest(boardWidget, item);
    });

    connect(boardWidget, &ClipboardBoardSession::itemCountChanged,
            this, [this, boardWidget](int count) {
        emit boardItemCountChanged(boardWidget->getCategory(), count);
    });

    connect(boardWidget, &ClipboardBoardSession::selectionStateChanged,
            this, [this, boardWidget]() {
        emit boardSelectionStateChanged(boardWidget->getCategory());
    });

    connect(boardWidget, &ClipboardBoardSession::pageStateChanged,
            this, [this, boardWidget](int, int) {
        emit boardPageStateChanged(boardWidget->getCategory());
    });

    connect(boardWidget, &ClipboardBoardSession::itemStared,
            this, [this](const ClipboardItem &item) {
        ClipboardItem updatedItem(item);
        if (!hasUsableMimeData(updatedItem)) {
            ClipboardItem rehydrated = ClipboardItem::rehydrate(updatedItem);
            if (!rehydrated.getName().isEmpty()) {
                updatedItem = rehydrated;
            }
        }
        staredWidget_->addAndSaveItem(updatedItem);
        clipboardWidget_->setItemFavorite(updatedItem, true);
    });

    connect(boardWidget, &ClipboardBoardSession::itemUnstared,
            this, [this, boardWidget](const ClipboardItem &item) {
        staredWidget_->removeItemByContent(item);
        if (boardWidget == staredWidget_) {
            clipboardWidget_->setItemFavorite(item, false);
        }
    });

    connect(boardWidget, &ClipboardBoardSession::aliasChanged,
            this, [this, boardWidget](const QByteArray &fingerprint, const QString &alias) {
        for (auto *other : boardWidgetMap_.values()) {
            if (other && other != boardWidget) {
                other->syncAlias(fingerprint, alias);
            }
        }
    });

    connect(boardWidget, &ClipboardBoardSession::localPersistenceChanged,
            this, [this]() {
        if (syncWatcher_) {
            syncWatcher_->suppressReloadUntil(QDateTime::currentMSecsSinceEpoch() + 800);
        }
    });
}

// ---------------------------------------------------------------------------
// Clipboard slots
// ---------------------------------------------------------------------------

void ClipboardApplication::clipboardActivityObserved(int wId) {
    if (isCapturePaused() || pasteController_->isPasting()) {
        return;
    }
    copySoundPlayer_->playCopySoundIfNeeded(wId);
}

void ClipboardApplication::releaseHeldCapture() {
    if (heldCaptures_.isEmpty()) {
        return;
    }
    const auto heldCaptures = std::move(heldCaptures_);
    heldCaptures_.clear();
    for (const auto &capture : heldCaptures) {
        if (isCapturePaused()) {
            return;
        }
        clipboardUpdated(capture.first, capture.second);
    }
}

void ClipboardApplication::clipboardUpdated(const ClipboardItem &nItem, int wId) {
    if (isCapturePaused() || !clipboardWidget_ || pasteController_->isPasting()) {
        return;
    }

    const QByteArray pastedFp = pasteController_->lastPastedFingerprint();
    if (!pastedFp.isEmpty() && nItem.fingerprint() == pastedFp) {
        pasteController_->clearLastPastedFingerprint();
        qInfo().noquote() << QStringLiteral("[clipboard-widget] clipboardUpdated suppressed echo wId=%1 fp=%2")
            .arg(wId)
            .arg(QString::fromLatin1(pastedFp.toHex().left(12)));
        return;
    }

    ClipboardBoardService *service = clipboardWidget_->boardServiceRef();
    if (service && !service->isIndexReady() && !indexWaitOver_) {
        // Without the index a copy of something already saved looks new and
        // would be saved twice; hold captures in order until the index is in.
        const bool armed = !heldCaptures_.isEmpty();
        heldCaptures_.append(qMakePair(nItem, wId));
        if (!armed) {
            connect(service, &ClipboardBoardService::indexReady, this,
                    &ClipboardApplication::releaseHeldCapture, Qt::SingleShotConnection);
            // A history that never finishes indexing must not swallow captures.
            QTimer::singleShot(4000, this, [this]() {
                indexWaitOver_ = true;
                releaseHeldCapture();
            });
        }
        qInfo().noquote() << QStringLiteral("[clipboard-widget] capture held until the history is indexed fp=%1")
            .arg(QString::fromLatin1(nItem.fingerprint().toHex().left(12)));
        return;
    }

    const bool added = clipboardWidget_->addAndSaveItem(nItem);
    qInfo().noquote() << QStringLiteral("[clipboard-widget] clipboardUpdated wId=%1 isPasting=%2 added=%3 %4")
        .arg(wId)
        .arg(pasteController_->isPasting())
        .arg(added)
        .arg(widgetItemSummary(nItem));

    if (added) {
        copiedWhenHide_ = true;

        // Auto OCR for image items when enabled.
        const ContentType ct = nItem.getContentType();
        if ((ct == Image || ct == Office)
            && MPasteSettings::getInst()->isAutoOcr()) {
            auto *bs = clipboardWidget_->boardServiceRef();
            const QString fp = bs ? bs->filePathForName(nItem.getName()) : QString();
            if (!fp.isEmpty() && OcrService::readSidecar(fp).status == OcrService::None) {
                ensureOcrService();
                QImage image;
                {
                    ClipboardItem memItem(nItem);
                    memItem.ensureMimeDataLoaded();
                    image = memItem.getImage().toImage();
                }
                if (image.isNull() || (image.width() <= 64 && image.height() <= 64)) {
                    if (QFile::exists(fp)) {
                        LocalSaver saver;
                        ClipboardItem diskItem = saver.loadFromFile(fp);
                        image = diskItem.getImage().toImage();
                    }
                }
                if (!image.isNull()) {
                    qInfo() << "[ocr] auto-ocr for" << nItem.getName();
                    clipboardWidget_->setOcrPending(nItem.getName(),true);
                    ocrService_->requestOcr(nItem.getName(), image);
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Loading / sync
// ---------------------------------------------------------------------------

void ClipboardApplication::loadFromSaveDir() {
    // Start the starred board load first.  Once its async index build
    // completes, read the fingerprints and apply them to the clipboard
    // board so favorite markers are always based on the fresh index.
    if (!staredWidget_ || !clipboardWidget_) return;
    if (!startupPrimeScheduled_) {
        startupPrimeScheduled_ = true;
        connect(clipboardWidget_->service(), &ClipboardBoardService::deferredLoadCompleted,
                this, &ClipboardApplication::primeCurrentClipboard, Qt::SingleShotConnection);
    }
    staredWidget_->loadFromSaveDirDeferred();

    auto *starService = staredWidget_->boardServiceRef();
    if (starService) {
        connect(starService, &ClipboardBoardService::deferredLoadCompleted, this, [this]() {
            clipboardWidget_->setFavoriteFingerprints(staredWidget_->loadAllFingerprints());
        }, Qt::SingleShotConnection);
    }

    clipboardWidget_->loadFromSaveDirDeferred();
    for (auto *session : boardWidgetMap_.values()) {
        if (session && session != clipboardWidget_ && session != staredWidget_) {
            session->loadFromSaveDirDeferred();
        }
    }
}

void ClipboardApplication::syncHistoryBoardsIncremental() {
    if (clipboardWidget_) clipboardWidget_->syncFromDiskIncremental();
    if (staredWidget_) staredWidget_->syncFromDiskIncremental();
}

void ClipboardApplication::onWidgetShown() {
    if (syncWatcher_ && syncWatcher_->checkPendingReload()) {
        syncHistoryBoardsIncremental();
    }
}

// ---------------------------------------------------------------------------
// Sealed interface delegations
// ---------------------------------------------------------------------------

bool ClipboardApplication::setClipboard(const ClipboardItem &item, bool plainText) {
    cancelPublication();
    return pasteController_->setClipboard(item, plainText);
}

void ClipboardApplication::requestClipboard(const ClipboardItem &item, bool plainText, WId target,
        QObject *context, std::function<void()> onPublished) {
    cancelPublication();
    const QPointer<ClipboardApplication> owner(this);
    pasteController_->requestClipboard(item, plainText, target, context,
        [owner, onPublished=std::move(onPublished)](quint64, ClipboardPasteController::PublicationResult result) {
            if (!owner) return;
            if (result == ClipboardPasteController::PublicationResult::Published) {
                if (onPublished) onPublished();
            } else if (result == ClipboardPasteController::PublicationResult::Failed) {
                emit owner->publicationFailed();
            }
        });
}

void ClipboardApplication::cancelPublication() {
    if (stackHidingHost_) return;
    if (stackPaste_) {
        finishStackPaste(false);
        pasteController_->cancelPaste();
    }
    pasteController_->cancelPublication();
}

std::unique_ptr<QMimeData> ClipboardApplication::beginPasteStackEntryDrag(const QString &entryId) {
    if (entryId.isEmpty() || isPasteStackEntryDragInProgress() || stackPaste_) return {};

    const ClipboardItem item = pasteStack_->itemForEntryId(entryId);
    std::unique_ptr<QMimeData> mime(ClipboardExportService::buildMimeData(item));
    if (mime) stackDragEntryId_ = entryId;
    return mime;
}

bool ClipboardApplication::finishPasteStackEntryDrag(const QString &entryId, Qt::DropAction action) {
    if (!isPasteStackEntryDragInProgress() || stackDragEntryId_ != entryId) return false;

    const QString draggedEntryId = std::exchange(stackDragEntryId_, QString());
    return action == Qt::CopyAction && pasteStack_->consumeEntry(draggedEntryId);
}

bool ClipboardApplication::startPasteStack(QStringList entryIds, WId target, QObject *host,
        std::function<void()> hideHost, std::function<void(bool)> finished) {
    if (!host || entryIds.isEmpty() || stackPaste_ || isPasteStackEntryDragInProgress()
        || (!target && entryIds.size() > 1)) return false;
    const auto captured = pasteController_->captureBatchTarget(target);
    if (target && !captured.window) return false;
    setPasteStackCollecting(false);
    stackPaste_.emplace(StackPaste{captured, host, std::move(entryIds), std::move(hideHost),
                                   std::move(finished)});
    publishStackEntry(++stackPasteGeneration_);
    return true;
}

void ClipboardApplication::publishStackEntry(quint64 generation) {
    if (generation != stackPasteGeneration_ || !stackPaste_) return;
    if (!stackPaste_->host) {
        finishStackPaste(false);
        return;
    }
    const QString entryId = stackPaste_->entryIds.first();
    const ClipboardItem item = pasteStack_->itemForEntryId(entryId);
    if (item.getName().isEmpty()) {
        finishStackPaste(false);
        return;
    }
    const auto target = stackPaste_->target;
    pasteController_->requestClipboard(item, false, target.window, this,
        [this, generation, entryId, target](quint64, ClipboardPasteController::PublicationResult result) {
            if (generation != stackPasteGeneration_ || !stackPaste_) return;
            if (!stackPaste_->host || result != ClipboardPasteController::PublicationResult::Published) {
                finishStackPaste(false);
                return;
            }
            if (!stackPaste_->continuation && stackPaste_->hideHost) {
                const auto hideHost = stackPaste_->hideHost;
                const QScopedValueRollback<bool> hiding(stackHidingHost_, true);
                hideHost();
            }
            if (generation != stackPasteGeneration_ || !stackPaste_) return;

            const auto complete = [this, generation, entryId](bool sent) {
                if (generation != stackPasteGeneration_ || !stackPaste_) return;
                if (!sent || !stackPaste_->host) {
                    finishStackPaste(false);
                    return;
                }
                pasteStack_->consumeEntry(entryId);
                if (generation != stackPasteGeneration_ || !stackPaste_) return;
                stackPaste_->entryIds.removeFirst();
                if (stackPaste_->entryIds.isEmpty()) {
                    finishStackPaste(true);
                    return;
                }
                stackPaste_->continuation = true;
                // Delivery is asynchronous in the target. Give it time to read the clipboard
                // before replacing the payload with the next item.
                QTimer::singleShot(150, this, [this, generation] { publishStackEntry(generation); });
            };
            if (target.window) pasteController_->pasteToTarget(target.window, complete, true);
            else complete(true);
        }, target.window ? &target : nullptr, stackPaste_->continuation);
}

void ClipboardApplication::finishStackPaste(bool success) {
    auto command = std::exchange(stackPaste_, std::nullopt);
    ++stackPasteGeneration_;
    if (command && command->host && command->finished) command->finished(success);
}

void ClipboardApplication::clearPasteStack() {
    setPasteStackCollecting(false);
    if (stackPaste_) cancelPublication();
    pasteStack_->clear();
}

void ClipboardApplication::setPasteStackCollecting(bool collecting) {
    if (pasteStackCollecting_ == collecting
        || (collecting && (isCapturePaused() || !clipboardWidget_ || stackPaste_))) return;
    pasteStackCollecting_ = collecting;
    emit pasteStackCollectingChanged();
}

void ClipboardApplication::pasteToTarget(WId targetWindow) {
    pasteController_->pasteToTarget(targetWindow);
}

void ClipboardApplication::primeCurrentClipboard() {
    if (!isCapturePaused() && !startupCaptureCancelled_) monitor_->primeCurrentClipboard();
}

bool ClipboardApplication::isCapturePaused() const {
    return monitor_->isCapturePaused();
}

void ClipboardApplication::setCapturePaused(bool paused) {
    monitor_->setCapturePaused(paused);
}

// ---------------------------------------------------------------------------
// OCR
// ---------------------------------------------------------------------------

void ClipboardApplication::ensureOcrService() {
    if (ocrService_) {
        return;
    }
    ocrService_ = new OcrService(this);
    connect(ocrService_, &OcrService::ocrFinished,
            this, [this](const QString &itemName, const OcrService::Result &result) {
        qInfo() << "[ocr] finished item=" << itemName
                << "status=" << result.status
                << "textLen=" << result.text.length()
                << "error=" << result.errorMessage;
        if (result.status == OcrService::Ready) {
            bool written = false;
            for (auto *w : boardWidgetMap_.values()) {
                auto *bs = w->boardServiceRef();
                if (!bs) continue;
                const QString filePath = bs->filePathForName(itemName);
                if (QFile::exists(filePath)) {
                    OcrService::writeSidecar(filePath, result);
                    bs->refreshIndexedItemForPath(filePath);
                    written = true;
                }
            }
            if (!written && !result.text.isEmpty()) {
                QTimer::singleShot(2000, this, [this, itemName, result]() {
                    for (auto *w : boardWidgetMap_.values()) {
                        auto *bs = w->boardServiceRef();
                        if (!bs) continue;
                        const QString filePath = bs->filePathForName(itemName);
                        if (QFile::exists(filePath)) {
                            OcrService::writeSidecar(filePath, result);
                            bs->refreshIndexedItemForPath(filePath);
                        }
                    }
                });
            }
        }
        for (auto *w : boardWidgetMap_.values()) {
            w->setOcrPending(itemName,false);
        }
        const bool manual = manualOcrItems_.remove(itemName);
        if (manual) {
            if (result.status != OcrService::Ready || result.text.isEmpty()) {
                const QString msg = result.status == OcrService::Failed
                    ? result.errorMessage
                    : tr("No text recognized in this image.");
                emit ocrFailed(msg);
                return;
            }
            emit ocrCompleted(result.text);
        }
    });
}

void ClipboardApplication::handleOcrRequest(ClipboardBoardSession *boardWidget, const ClipboardItem &item) {
    ensureOcrService();
    lastOcrItem_ = item;
    // Check sidecar cache.
    {
        auto *bs = boardWidget->boardServiceRef();
        if (bs) {
            const QString fp = bs->filePathForName(item.getName());
            const OcrService::Result cached = OcrService::readSidecar(fp);
            if (cached.status == OcrService::Ready && !cached.text.isEmpty()) {
                emit ocrCompleted(cached.text);
                return;
            }
        }
    }
    // Load image.
    QImage image;
    auto *bs = boardWidget->boardServiceRef();
    if (bs) {
        const QString fp = bs->filePathForName(item.getName());
        if (QFile::exists(fp)) {
            LocalSaver saver;
            ClipboardItem diskItem = saver.loadFromFile(fp);
            image = diskItem.getImage().toImage();
        }
    }
    if (image.isNull() || (image.width() <= 64 && image.height() <= 64)) {
        ClipboardItem memItem(item);
        memItem.ensureMimeDataLoaded();
        QImage memImage = memItem.getImage().toImage();
        if (!memImage.isNull() && memImage.width() > image.width()) {
            image = memImage;
        }
    }
    if (image.isNull()) {
        image = item.thumbnail().toImage();
    }
    if (image.isNull()) {
        emit ocrFailed(tr("No image data available for OCR."));
        return;
    }
    emit ocrStarted();
    manualOcrItems_.insert(item.getName());
    ocrService_->requestOcr(item.getName(), image);
}

// showOcrResultDialog moved to MPasteWidget — the controller only emits signals.

ClipboardItem ClipboardApplication::resolveItem(const QString &boardId,const QString &itemId) const {
    const auto *session=board(boardId);
    return session ? session->resolve(itemId) : ClipboardItem();
}

int ClipboardApplication::addToPasteStack(const QString &boardId, const QStringList &itemIds) {
    if (!pasteStack_ || !board(boardId)) {
        return 0;
    }

    int added = 0;
    for (const QString &itemId : itemIds) {
        const ClipboardItem item = resolveItem(boardId, itemId);
        if (pasteStack_->appendItem(boardId, itemId, item)) {
            ++added;
        }
    }
    return added;
}

bool ClipboardApplication::requestItemClipboard(const QString &boardId,const QString &itemId,bool plainText,
        WId target,QObject *context,std::function<void()> onPublished) {
    if(!context) return false;
    const auto snapshot=resolveItem(boardId,itemId);
    if(snapshot.getName().isEmpty()) return false;
    requestClipboard(snapshot,plainText,target,context,std::move(onPublished));
    return true;
}
void ClipboardApplication::setHostVisible(bool visible) {
    hostVisible_=visible;
    for(auto *session:boardWidgetMap_) session->setVisibleHint(visible);
    if(visible) onWidgetShown();
}
