// input: Depends on ClipboardBoardModel, ClipboardBoardService, and ClipboardItem identity semantics.
// output: Board-level item actions with actual-success deletion names/counts and export policy.
// pos: Shared application actions for checked board persistence and mutation.
// update: Keep this header block and app/README.md in sync.
#ifndef MPASTE_CLIPBOARDACTIONSERVICE_H
#define MPASTE_CLIPBOARDACTIONSERVICE_H

#include <QList>
#include <QStringList>

#include "data/ClipboardItem.h"

class ClipboardBoardModel;
class ClipboardBoardService;

namespace ClipboardBoardActionService {

void refreshPersistedItem(ClipboardBoardModel *boardModel,
                          ClipboardBoardService *boardService,
                          int row);

bool persistItemMetadata(ClipboardBoardService *boardService,
                         ClipboardBoardModel *boardModel,
                         int row,
                         const ClipboardItem &item);

QList<int> resolveRowsForItems(ClipboardBoardModel *boardModel,
                               const QList<ClipboardItem> &items);

int removeItems(ClipboardBoardService *boardService,
                ClipboardBoardModel *boardModel,
                const QList<ClipboardItem> &items,
                QStringList *removedNames = nullptr,
                QString *errorMessage = nullptr);

bool removeItem(ClipboardBoardService *boardService,
                ClipboardBoardModel *boardModel,
                const ClipboardItem &item,
                QStringList *removedNames = nullptr,
                QString *errorMessage = nullptr);

bool setFavorite(ClipboardBoardModel *boardModel,
                 const ClipboardItem &item,
                 bool favorite);

bool applyPinnedState(ClipboardBoardModel *boardModel,
                      ClipboardBoardService *boardService,
                      int row,
                      int targetRow,
                      bool pinned);

bool supportsSaveToFile(ContentType type);

QString exportBaseNameForItem(const ClipboardItem &item);

QString defaultExportDirectory();

QString defaultExportSuffix(ContentType type);

QString suggestedExportPath(const ClipboardItem &item, const QString &suffix);

QString ensureFileSuffix(const QString &filePath, const QString &suffix);

QString exportNameFilters(ContentType type);

QString imageSaveFilters();

QString defaultImageSuffixForFilter(const QString &selectedFilter);

bool exportItemToFile(const ClipboardItem &item,
                      const QString &filePath,
                      QString *errorMessage);

} // namespace ClipboardBoardActionService

#endif // MPASTE_CLIPBOARDACTIONSERVICE_H
