// input: Depends on ScrollItemsWidget.h, ClipboardBoardService, ClipboardBoardActionService, Qt model/view APIs.
// output: Binds checked expiry to Widgets filtered-page stable-ID selection, caches and item actions.
// pos: Split from ScrollItemsWidgetMV.cpp -- item mutation and reordering actions.
// update: Keep widget/README.md and app/README.md in sync.
#include <QDateTime>
#include <QFileInfo>
#include <QListView>
#include <QScrollBar>

#include <utils/MPasteSettings.h>

#include "BoardInternalHelpers.h"
#include "data/LocalSaver.h"
#include "ClipboardBoardActionService.h"
#include "ClipboardBoardModel.h"
#include "ClipboardBoardProxyModel.h"
#include "ClipboardCardDelegate.h"
#include "ClipboardItemRenameDialog.h"
#include "ScrollItemsWidget.h"

using namespace BoardHelpers;

bool ScrollItemsWidget::addOneItem(const ClipboardItem &item) {
    return boardSession_->addOneItem(item);
}

bool ScrollItemsWidget::addAndSaveItem(const ClipboardItem &item) {
    return boardSession_->addAndSaveItem(item);
}

void ScrollItemsWidget::removeItems(const QList<ClipboardItem> &items) {
    if (!boardModel_ || items.isEmpty()) {
        return;
    }

    for (const ClipboardItem &item : items) {
        if (item.getName().isEmpty()) {
            continue;
        }
        pendingThumbnailNames_.remove(item.getName());
        missingThumbnailNames_.remove(item.getName());
        desiredThumbnailNames_.remove(item.getName());
    }

    const int removedCount = ClipboardBoardActionService::removeItems(boardService_, boardModel_, items);
    if (removedCount <= 0) {
        return;
    }

    syncPageWindow(true);
    refreshContentWidthHint();
    emit itemCountChanged(itemCountForDisplay());
}

void ScrollItemsWidget::removeItemByContent(const ClipboardItem &item) {
    if (!item.getName().isEmpty()) {
        pendingThumbnailNames_.remove(item.getName());
        missingThumbnailNames_.remove(item.getName());
        desiredThumbnailNames_.remove(item.getName());
    }

    // Remember the position so we can select the next item after removal.
    const int rowBefore = boardModel_ ? boardModel_->rowForName(item.getName()) : -1;

    if (ClipboardBoardActionService::removeItem(boardService_, boardModel_, item)) {
        // Select the item that now occupies the deleted position (i.e. the
        // next item), or the last item if we deleted the tail.
        if (boardModel_ && rowBefore >= 0) {
            const int nextRow = qMin(rowBefore, boardModel_->rowCount() - 1);
            if (nextRow >= 0) {
                setCurrentProxyIndex(proxyIndexForSourceRow(nextRow));
            }
        }

        if (paginationEnabled() && loadedPageTotalItems_ > 0) {
            loadedPageTotalItems_ = totalItemCountForPagination();
        }
        // A paged board is now one row short while later pages have moved up
        // by one: refill it, or the item that slid into this page's last slot
        // would be on no page at all. Same as removeItems(), selection kept.
        if (paginationEnabled()) {
            QScrollBar *scrollBar = horizontalScrollbar();
            const int scrollValue = scrollBar ? scrollBar->value() : 0;
            syncPageWindow(false);
            if (scrollBar) {
                scrollBar->setValue(qMin(scrollValue, scrollBar->maximum()));
            }
        }
        refreshContentWidthHint();
        emit itemCountChanged(itemCountForDisplay());
        emit pageStateChanged(currentPageNumber(), totalPageCount());
    }
}

void ScrollItemsWidget::applyFavoriteToItems(const QList<ClipboardItem> &items, bool favorite) {
    if (!boardModel_ || items.isEmpty()) {
        return;
    }

    for (const ClipboardItem &item : items) {
        const QList<int> rows = ClipboardBoardActionService::resolveRowsForItems(boardModel_, {item});
        const int row = rows.isEmpty() ? -1 : rows.first();
        if (row < 0) {
            continue;
        }

        const ClipboardItem currentItem = boardModel_->itemAt(row);
        const bool isFavorite = boardModel_->isFavorite(row);
        if (isFavorite == favorite) {
            continue;
        }

        setItemFavorite(currentItem, favorite);
        if (favorite) {
            emit itemStared(currentItem);
        } else {
            emit itemUnstared(currentItem);
        }
    }
}

void ScrollItemsWidget::setItemFavorite(const ClipboardItem &item, bool favorite) {
    boardSession_->setItemFavorite(item,favorite);
}

void ScrollItemsWidget::syncAlias(const QByteArray &fingerprint, const QString &alias) {
    if (!boardModel_ || fingerprint.isEmpty()) {
        return;
    }

    const int rowCount = boardModel_->rowCount();
    for (int row = 0; row < rowCount; ++row) {
        const ClipboardItem *item = boardModel_->itemPtrAt(row);
        if (!item || item->fingerprint() != fingerprint) {
            continue;
        }
        ClipboardItem updated = boardModel_->itemAt(row);
        if (updated.getAlias() == alias) {
            continue;
        }
        updated.setAlias(alias);
        boardModel_->updateItem(row, updated);
        if (boardService_) {
            ClipboardBoardActionService::persistItemMetadata(boardService_, boardModel_, row, updated);
        }
    }
}

void ScrollItemsWidget::moveSelectedToFirst() {
    const int sourceRow = selectedSourceRow();
    if (sourceRow >= 0) {
        moveItemToFirst(sourceRow);
    }
}

void ScrollItemsWidget::moveItemByNameToFirst(const QString &itemName) {
    if (itemName.isEmpty() || !boardModel_) {
        return;
    }
    const int row = boardModel_->rowForName(itemName);
    qInfo().noquote() << QStringLiteral("[move-by-name] name=%1 foundRow=%2 rowCount=%3")
        .arg(itemName).arg(row).arg(boardModel_->rowCount());
    if (row >= 0) {
        moveItemToFirst(row);
    }
}

int ScrollItemsWidget::moveItemToFirst(int sourceRow) {
    if (sourceRow < 0 || !boardModel_) {
        return sourceRow;
    }

    ClipboardItem item = boardModel_->itemAt(sourceRow);
    if (item.getName().isEmpty()) {
        return sourceRow;
    }

    const int pinRow = pinnedInsertRow();
    qInfo().noquote() << QStringLiteral("[moveItemToFirst] sourceRow=%1 name=%2 fp=%3 pinnedInsertRow=%4")
        .arg(sourceRow).arg(item.getName()).arg(QString::fromLatin1(item.fingerprint().toHex().left(12))).arg(pinRow);

    const int targetRow=boardSession_->promoteItem(item.getName());
    if(cardDelegate_) cardDelegate_->invalidateCard(item.getName());

    if (shouldEvictPages() && currentPage_ != 0) {
        currentPage_ = 0;
        reloadCurrentPageItems(true);
        syncPageWindow(true);
        return 0;
    }
    if (paginationEnabled() && currentPage_ != 0) {
        setCurrentPageNumber(1);
    }

    const QScrollBar *sb = horizontalScrollbar();
    if (!sb || sb->value() <= sb->minimum()) {
        setCurrentProxyIndex(proxyIndexForSourceRow(targetRow));
    }
    return targetRow;
}

void ScrollItemsWidget::setItemPinned(const ClipboardItem &item, bool pinned) {
    if (!boardModel_) {
        return;
    }
    const int row = boardModel_->rowForName(item.getName());
    if (row < 0) {
        return;
    }

    const ClipboardItem updated = boardModel_->itemAt(row);
    if (updated.isPinned() == pinned) {
        return;
    }

    if (shouldEvictPages()) {
        ClipboardItem persisted = updated;
        persisted.setPinned(pinned);
        boardModel_->updateItem(row, persisted);
        if (!ClipboardBoardActionService::persistItemMetadata(boardService_, boardModel_, row, persisted)) {
            return;
        }
        loadedPage_ = -1;
        loadedPageBaseOffset_ = -1;
        loadedPageTotalItems_ = -1;
        syncPageWindow(false);
        refreshContentWidthHint();
        updateHoverActionBar(currentProxyIndex());
        return;
    }

    const int targetRow = pinned ? 0 : unpinnedInsertRowForItem(updated, row);
    if (!ClipboardBoardActionService::applyPinnedState(boardModel_, boardService_, row, targetRow, pinned)) {
        return;
    }
    const QModelIndex targetIndex = proxyIndexForSourceRow(targetRow);
    setCurrentProxyIndex(targetIndex);
    updateHoverActionBar(targetIndex);
    refreshContentWidthHint();
}

void ScrollItemsWidget::openAliasDialogForItem(const ClipboardItem &item) {
    if (!boardModel_) {
        return;
    }
    if (boardModel_->rowForName(item.getName()) < 0) {
        return;
    }
    const QString itemName = item.getName();
    ClipboardItemRenameDialog dialog(item.getAlias(), this);
    dialog.setSource(item.getIcon(), item.getSourceApp());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    // Rows can shift while the dialog is open (a new copy, a page reload),
    // so look the item up again instead of trusting the earlier row.
    if (!boardModel_) {
        return;
    }
    const int row = boardModel_->rowForName(itemName);
    if (row < 0) {
        return;
    }
    ClipboardItem updated = boardModel_->itemAt(row);
    updated.setAlias(dialog.alias());
    boardModel_->updateItem(row, updated);
    if (boardService_) {
        ClipboardBoardActionService::persistItemMetadata(boardService_, boardModel_, row, updated);
    }
    emit aliasChanged(updated.fingerprint(), updated.getAlias());
}

void ScrollItemsWidget::mergeDeferredMimeFormats(const QString &itemName,const QMap<QString,QByteArray> &formats) {
    boardSession_->mergeDeferredMimeFormats(itemName,formats);
    const int row=boardModel_->rowForName(itemName);
    if(row>=0) syncPreviewStateForRow(row);
    if(cardDelegate_) cardDelegate_->invalidateCard(itemName);
}

int ScrollItemsWidget::pinnedInsertRow() const {
    if (!boardModel_) {
        return 0;
    }
    const int rowCount = boardModel_->rowCount();
    for (int row = 0; row < rowCount; ++row) {
        const ClipboardItem *item = boardModel_->itemPtrAt(row);
        if (!item || !item->isPinned()) {
            return row;
        }
    }
    return rowCount;
}

int ScrollItemsWidget::unpinnedInsertRowForItem(const ClipboardItem &item, int excludeRow) const {
    if (!boardModel_) {
        return 0;
    }
    const QDateTime targetTime = item.getTime();
    const int rowCount = boardModel_->rowCount();
    int pinnedCount = 0;
    int insertRow = rowCount;

    for (int row = 0; row < rowCount; ++row) {
        if (row == excludeRow) {
            continue;
        }
        const ClipboardItem *candidate = boardModel_->itemPtrAt(row);
        if (!candidate) {
            continue;
        }
        if (candidate->isPinned()) {
            ++pinnedCount;
            continue;
        }
        if (!targetTime.isValid() || !candidate->getTime().isValid()) {
            continue;
        }
        if (targetTime >= candidate->getTime()) {
            insertRow = row;
            break;
        }
    }

    if (insertRow < pinnedCount) {
        insertRow = pinnedCount;
    }
    return insertRow;
}

void ScrollItemsWidget::trimExpiredItems() {
    if (category == MPasteSettings::STAR_CATEGORY_NAME || !boardService_) {
        return;
    }

    QStringList selectedNames;
    if (const ClipboardItem *item = currentSelectedItem()) selectedNames.append(item->getName());
    for (const ClipboardItem &item : selectedItems()) {
        if (!selectedNames.contains(item.getName())) selectedNames.append(item.getName());
    }
    const auto result = boardSession_->trimExpiredItemsChecked();
    const QStringList &removedPaths = result.removedPaths;
    if (!removedPaths.isEmpty() && boardModel_) {
        for (const QString &path : removedPaths) {
            const QString name = QFileInfo(path).completeBaseName();
            pendingThumbnailNames_.remove(name);
            missingThumbnailNames_.remove(name);
            desiredThumbnailNames_.remove(name);
            managedThumbnailNames_.remove(name);
            visibleLoadingThumbnailNames_.remove(name);
            if (cardDelegate_) cardDelegate_->invalidateCard(name);
        }
        if (paginationEnabled()) {
            // Count notifications can reload the old page before trim returns.
            // Resolve the surviving selection in filtered index order before loading its page.
            for (const QString &name : selectedNames) {
                const int index = boardService_->filteredItemIndex(
                    name, currentTypeFilter_, currentKeyword_, asyncKeywordMatchedNames_);
                if (index < 0) continue;
                currentPage_ = index / PAGE_SIZE;
                break;
            }
        }
        syncPageWindow(false);
        if (listView_ && listView_->selectionModel()) {
            bool restored = false;
            for (const QString &name : selectedNames) {
                const int row = boardModel_->rowForName(name);
                if (row < 0 || boardModel_->itemAt(row).getName() != name) continue;
                const QModelIndex index = proxyIndexForSourceRow(row);
                if (!index.isValid()) continue;
                if (!restored) {
                    setCurrentProxyIndex(index);
                    restored = true;
                } else {
                    listView_->selectionModel()->select(index, QItemSelectionModel::Select);
                }
            }
        }
        refreshContentWidthHint();
        emit itemCountChanged(itemCountForDisplay());
        setFirstVisibleItemSelected();
    }
}
