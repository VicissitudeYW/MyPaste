// input: Depends on ScrollItemsWidget.h, ClipboardBoardService, ClipboardBoardActionService, Qt model/view APIs.
// output: Commits checked deletion/expiry using stable IDs and preserves failed selection/cache state.
// pos: Split from ScrollItemsWidgetMV.cpp -- item mutation and reordering actions.
// update: Keep widget/README.md and app/README.md in sync.
#include <QDateTime>
#include <QFileInfo>
#include <QListView>
#include <QScrollBar>
#include <QScopedValueRollback>
#include <QDebug>

#include <utils/MPasteSettings.h>

#include "BoardInternalHelpers.h"
#include "data/LocalSaver.h"
#include "app/ClipboardBoardActionService.h"
#include "app/ClipboardBoardModel.h"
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

int ScrollItemsWidget::removeItems(const QList<ClipboardItem> &items, bool selectNextAfterRemoval,
                                    QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (!boardModel_ || items.isEmpty() || itemRemovalInProgress_) return 0;
    const QScopedValueRollback<bool> removing(itemRemovalInProgress_, true);
    const auto rows = ClipboardBoardActionService::resolveRowsForItems(boardModel_, items);
    const int rowBefore = rows.isEmpty() ? -1 : rows.first();
    QStringList selectedNames;
    if (const auto *current = currentSelectedItem()) selectedNames.append(current->getName());
    for (const auto &selected : selectedItems()) {
        if (!selectedNames.contains(selected.getName())) selectedNames.append(selected.getName());
    }
    const auto pendingBefore = pendingThumbnailNames_;
    const auto missingBefore = missingThumbnailNames_;
    const auto desiredBefore = desiredThumbnailNames_;
    const auto managedBefore = managedThumbnailNames_;
    const auto loadingBefore = visibleLoadingThumbnailNames_;
    QHash<QString, ClipboardBoardModel::PreviewState> previewsBefore;
    for (int row = 0; row < boardModel_->rowCount(); ++row)
        previewsBefore.insert(boardModel_->itemAt(row).getName(), boardModel_->previewState(row));
    auto *scrollBar = horizontalScrollbar();
    const int scrollValue = scrollBar ? scrollBar->value() : 0;
    QStringList removedNames;
    QString error;
    const int removedCount = ClipboardBoardActionService::removeItems(
        boardService_, boardModel_, items, &removedNames, &error);
    if (errorMessage) *errorMessage = error;
    else if (!error.isEmpty()) qWarning() << "[explicit-delete]" << error;
    if (removedCount == 0) return 0;

    // A successful single-item command keeps the removed position as its selection anchor.
    if (selectNextAfterRemoval && rowBefore >= 0) selectedNames.clear();

    for (const auto &name : removedNames) {
        pendingThumbnailNames_.remove(name);
        missingThumbnailNames_.remove(name);
        desiredThumbnailNames_.remove(name);
        managedThumbnailNames_.remove(name);
        visibleLoadingThumbnailNames_.remove(name);
        if (cardDelegate_) cardDelegate_->invalidateCard(name);
        boardSession_->setOcrPending(name, false);
    }
    if (paginationEnabled()) {
        // A surviving focus may move across a page boundary after partial success.
        for (const auto &name : selectedNames) {
            if (removedNames.contains(name)) continue;
            const int position = boardService_->filteredItemIndex(
                name, currentTypeFilter_, currentKeyword_, asyncKeywordMatchedNames_);
            if (position < 0) continue;
            currentPage_ = position / PAGE_SIZE;
            break;
        }
    }
    syncPageWindow(false);
    for (int row = 0; row < boardModel_->rowCount(); ++row) {
        const QString name = boardModel_->itemAt(row).getName();
        if (removedNames.contains(name)) continue;
        if (pendingBefore.contains(name)) pendingThumbnailNames_.insert(name);
        if (missingBefore.contains(name)) missingThumbnailNames_.insert(name);
        if (desiredBefore.contains(name)) desiredThumbnailNames_.insert(name);
        if (managedBefore.contains(name)) managedThumbnailNames_.insert(name);
        if (loadingBefore.contains(name)) visibleLoadingThumbnailNames_.insert(name);
        if (previewsBefore.contains(name)) boardModel_->setPreviewState(row, previewsBefore.value(name));
    }
    bool restored = false;
    if (listView_ && listView_->selectionModel()) {
        listView_->selectionModel()->clearSelection();
        for (const auto &name : selectedNames) {
            if (removedNames.contains(name)) continue;
            const int row = boardModel_->rowForName(name);
            if (row < 0 || boardModel_->itemAt(row).getName() != name) continue;
            const auto index = proxyIndexForSourceRow(row);
            if (!index.isValid()) continue;
            if (!restored) setCurrentProxyIndex(index);
            else listView_->selectionModel()->select(index, QItemSelectionModel::Select);
            restored = true;
        }
    }
    if (!restored && selectNextAfterRemoval && rowBefore >= 0) {
        const int nextRow = qMin(rowBefore, boardModel_->rowCount() - 1);
        if (nextRow >= 0) setCurrentProxyIndex(proxyIndexForSourceRow(nextRow));
    }
    setFirstVisibleItemSelected();
    if (scrollBar) scrollBar->setValue(qMin(scrollValue, scrollBar->maximum()));
    refreshContentWidthHint();
    emit itemCountChanged(itemCountForDisplay());
    return removedCount;
}

bool ScrollItemsWidget::removeItemByContent(const ClipboardItem &item, QString *errorMessage) {
    return removeItems({item}, true, errorMessage) > 0;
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

        if (favorite) {
            setItemFavorite(currentItem, true);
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
