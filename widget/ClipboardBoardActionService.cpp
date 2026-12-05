// input: Depends on ClipboardBoardActionService.h, ClipboardBoardModel, ClipboardBoardService, and LocalSaver persistence helpers.
// output: Resolves deletion targets once and commits actual successful IDs, plus shared item/export actions.
// pos: Widget-layer action helper implementation for persistence-aware board mutations.
// update: If I change, update widget/README.md.
#include "ClipboardBoardActionService.h"

#include <algorithm>
#include <QDateTime>
#include <QDir>
#include <QSaveFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <functional>

#include "ClipboardBoardModel.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardBoardService.h"

namespace ClipboardBoardActionService {

namespace {
QString sanitizeExportBaseName(QString baseName) {
    static const QString invalidChars = QStringLiteral("<>:\"/\\|?*");
    for (QChar &ch : baseName) {
        if (ch.unicode() < 32 || invalidChars.contains(ch)) {
            ch = QLatin1Char(' ');
        }
    }

    baseName = baseName.simplified();
    while (!baseName.isEmpty()
           && (baseName.endsWith(QLatin1Char(' ')) || baseName.endsWith(QLatin1Char('.')))) {
        baseName.chop(1);
    }
    return baseName;
}

bool writeUtf8File(const QString &filePath, const QString &contents, QString *errorMessage) {
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }

    const QByteArray payload = contents.toUtf8();
    if (file.write(payload) != payload.size()) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }

    if (!file.commit()) {
        if (errorMessage) {
            *errorMessage = file.errorString();
        }
        return false;
    }
    return true;
}
}

void refreshPersistedItem(ClipboardBoardModel *boardModel,
                          ClipboardBoardService *boardService,
                          int row) {
    if (!boardModel || !boardService || row < 0) {
        return;
    }

    const ClipboardItem existing = boardModel->itemAt(row);
    if (existing.getName().isEmpty()) {
        return;
    }

    ClipboardItem reloaded = boardService->loadItemLight(boardService->filePathForItem(existing));
    if (reloaded.getName().isEmpty()) {
        return;
    }

    boardModel->updateItem(row, reloaded);
}

bool persistItemMetadata(ClipboardBoardService *boardService,
                         ClipboardBoardModel *boardModel,
                         int row,
                         const ClipboardItem &item) {
    if (!boardService || item.getName().isEmpty()) {
        return false;
    }

    const QString filePath = boardService->filePathForItem(item);
    if (filePath.isEmpty() || !QFileInfo::exists(filePath)) {
        return false;
    }

    LocalSaver saver;
    if (saver.updateMetadata(filePath, item.getAlias(), item.isPinned())) {
        boardService->refreshIndexedItemForPath(filePath);
        refreshPersistedItem(boardModel, boardService, row);
        return true;
    }

    ClipboardItem fullItem = saver.loadFromFile(filePath);
    if (fullItem.getName().isEmpty()) {
        return false;
    }

    fullItem.setAlias(item.getAlias());
    fullItem.setPinned(item.isPinned());
    if (!saver.saveToFile(fullItem, filePath)) {
        return false;
    }
    boardService->refreshIndexedItemForPath(filePath);
    refreshPersistedItem(boardModel, boardService, row);
    return true;
}

QList<int> resolveRowsForItems(ClipboardBoardModel *boardModel,
                               const QList<ClipboardItem> &items) {
    QList<int> rows;
    if (!boardModel || items.isEmpty()) {
        return rows;
    }

    for (const ClipboardItem &item : items) {
        int row = boardModel->rowForMatchingItem(item);
        if (row < 0) {
            row = boardModel->rowForFingerprint(item.fingerprint());
        }
        if (row >= 0 && !rows.contains(row)) {
            rows.append(row);
        }
    }
    return rows;
}

int removeItems(ClipboardBoardService *boardService,
                ClipboardBoardModel *boardModel,
                const QList<ClipboardItem> &items,
                QStringList *removedNames,
                QString *errorMessage) {
    if (removedNames) removedNames->clear();
    if (errorMessage) errorMessage->clear();
    if (!boardModel || items.isEmpty()) return 0;

    QStringList candidates;
    for (const ClipboardItem &item : items) {
        const auto rows = resolveRowsForItems(boardModel, {item});
        QString name;
        if (!rows.isEmpty()) {
            name = boardModel->itemAt(rows.first()).getName();
        } else if (boardService) {
            const auto *meta = boardService->indexedItemForFingerprint(item.fingerprint());
            if (meta) name = meta->name;
        }
        if (!name.isEmpty() && !candidates.contains(name)) candidates.append(name);
    }

    QStringList successful;
    for (const QString &name : candidates) {
        QString error;
        if (boardService && !boardService->deleteItemByPathQuiet(
                boardService->filePathForName(name), &error)) {
            if (errorMessage && errorMessage->isEmpty()) *errorMessage = error;
            continue;
        }
        // Count notifications may already have replaced every model row.
        const int row = boardModel->rowForName(name);
        if (!boardService && (row < 0 || boardModel->itemAt(row).getName() != name)) continue;
        if (row >= 0 && boardModel->itemAt(row).getName() == name) boardModel->removeItemAt(row);
        successful.append(name);
    }
    if (removedNames) *removedNames = successful;
    return successful.size();
}

bool removeItem(ClipboardBoardService *boardService,
                ClipboardBoardModel *boardModel,
                const ClipboardItem &item,
                QStringList *removedNames,
                QString *errorMessage) {
    return removeItems(boardService, boardModel, {item}, removedNames, errorMessage) > 0;
}

bool setFavorite(ClipboardBoardModel *boardModel,
                 const ClipboardItem &item,
                 bool favorite) {
    if (!boardModel || item.getName().isEmpty()) {
        return false;
    }

    int row = boardModel->rowForMatchingItem(item);
    if (row < 0) {
        row = boardModel->rowForFingerprint(item.fingerprint());
    }
    if (row < 0 || boardModel->isFavorite(row) == favorite) {
        return false;
    }

    boardModel->setFavoriteByFingerprint(item.fingerprint(), favorite);
    return true;
}

bool applyPinnedState(ClipboardBoardModel *boardModel,
                      ClipboardBoardService *boardService,
                      int row,
                      int targetRow,
                      bool pinned) {
    if (!boardModel || row < 0) {
        return false;
    }

    ClipboardItem updated = boardModel->itemAt(row);
    if (updated.getName().isEmpty() || updated.isPinned() == pinned) {
        return false;
    }

    updated.setPinned(pinned);
    boardModel->updateItem(row, updated);
    boardModel->moveItemToRow(row, targetRow);
    if (boardService) {
        persistItemMetadata(boardService, boardModel, targetRow, updated);
    }
    return true;
}

bool supportsSaveToFile(ContentType type) {
    return type == Text
        || type == RichText
        || type == Image;
}

QString exportBaseNameForItem(const ClipboardItem &item) {
    QString baseName = item.getAlias().trimmed();
    if (baseName.isEmpty()) {
        baseName = item.getTitle().trimmed();
    }
    if (baseName.isEmpty()) {
        baseName = item.getNormalizedText().section(QLatin1Char('\n'), 0, 0).trimmed();
    }
    if (baseName.isEmpty()) {
        baseName = item.getName().trimmed();
    }

    baseName = sanitizeExportBaseName(baseName);
    if (baseName.size() > 64) {
        baseName = baseName.left(64).trimmed();
    }
    if (!baseName.isEmpty()) {
        return baseName;
    }

    const QDateTime timestamp = item.getTime().isValid() ? item.getTime() : QDateTime::currentDateTime();
    return QStringLiteral("clipboard-%1").arg(timestamp.toString(QStringLiteral("yyyyMMdd-HHmmss")));
}

QString defaultExportDirectory() {
    const QString documentsDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    return documentsDir.isEmpty() ? QDir::homePath() : documentsDir;
}

QString defaultExportSuffix(ContentType type) {
    switch (type) {
        case Text:
            return QStringLiteral(".txt");
        case RichText:
            return QStringLiteral(".html");
        case Image:
            return QStringLiteral(".png");
        default:
            return QString();
    }
}

QString suggestedExportPath(const ClipboardItem &item, const QString &suffix) {
    return QDir(defaultExportDirectory()).filePath(exportBaseNameForItem(item) + suffix);
}

QString ensureFileSuffix(const QString &filePath, const QString &suffix) {
    if (filePath.isEmpty() || !QFileInfo(filePath).suffix().isEmpty()) {
        return filePath;
    }
    return filePath + suffix;
}

QString exportNameFilters(ContentType type) {
    switch (type) {
        case Text:
            return QStringLiteral("Text Files (*.txt);;All Files (*)");
        case RichText:
            return QStringLiteral("HTML Files (*.html *.htm);;All Files (*)");
        case Image:
            return imageSaveFilters();
        default:
            return QString();
    }
}

QString imageSaveFilters() {
    return QStringLiteral("PNG Image (*.png);;JPEG Image (*.jpg *.jpeg);;BMP Image (*.bmp);;WebP Image (*.webp);;All Files (*)");
}

QString defaultImageSuffixForFilter(const QString &selectedFilter) {
    const QString lowerFilter = selectedFilter.toLower();
    if (lowerFilter.contains(QStringLiteral("*.jpg")) || lowerFilter.contains(QStringLiteral("*.jpeg"))) {
        return QStringLiteral(".jpg");
    }
    if (lowerFilter.contains(QStringLiteral("*.bmp"))) {
        return QStringLiteral(".bmp");
    }
    if (lowerFilter.contains(QStringLiteral("*.webp"))) {
        return QStringLiteral(".webp");
    }
    return QStringLiteral(".png");
}

bool exportItemToFile(const ClipboardItem &item,
                      const QString &filePath,
                      QString *errorMessage) {
    if (errorMessage) {
        errorMessage->clear();
    }
    if (filePath.isEmpty()) {
        return false;
    }

    switch (item.getContentType()) {
        case Text:
            return writeUtf8File(filePath, item.getNormalizedText(), errorMessage);
        case RichText: {
            const QMimeData *mimeData = item.getMimeData();
            const QString html = mimeData ? mimeData->html() : QString();
            if (!mimeData || !mimeData->hasHtml()) {
                if (errorMessage) {
                    *errorMessage = QStringLiteral("The current item does not contain savable HTML content.");
                }
                return false;
            }
            return writeUtf8File(filePath, html, errorMessage);
        }
        case Image: {
            item.getMimeData();
            const QPixmap pixmap = item.getImage();
            const QByteArray format = QFileInfo(filePath).suffix().toLatin1();
            if (pixmap.isNull() || format.isEmpty()) {
                if (errorMessage) {
                    *errorMessage = QStringLiteral("Unable to write the image to the target file.");
                }
                return false;
            }

            QSaveFile file(filePath);
            if (!file.open(QIODevice::WriteOnly)) {
                if (errorMessage) {
                    *errorMessage = file.errorString();
                }
                return false;
            }
            if (!pixmap.save(&file, format.constData())) {
                if (errorMessage) {
                    *errorMessage = file.error() == QFileDevice::NoError
                        ? QStringLiteral("Unable to write the image to the target file.")
                        : file.errorString();
                }
                return false;
            }
            if (!file.commit()) {
                if (errorMessage) {
                    *errorMessage = file.errorString();
                }
                return false;
            }
            return true;
        }
        default:
            if (errorMessage) {
                *errorMessage = QStringLiteral("The current item does not support export.");
            }
            return false;
    }
}

} // namespace ClipboardBoardActionService
