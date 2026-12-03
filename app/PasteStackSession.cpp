// input: ClipboardItem MIME snapshots and Qt item-model operations.
// output: Independent temporary Paste Stack state; source sessions remain untouched.
// pos: Application-layer queue model shared by Widgets and Quick presentations.
// update: Keep app/README.md and app/PasteStackSession.h in sync.
#include "PasteStackSession.h"

#include <QMimeData>
#include <QUuid>
#include <algorithm>

PasteStackSession::PasteStackSession(QObject *parent)
    : QAbstractListModel(parent) {}

int PasteStackSession::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : entries_.size();
}

QVariant PasteStackSession::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= entries_.size()) {
        return {};
    }

    const Entry &entry = entries_.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return entry.item.getAlias().isEmpty() ? entry.item.getName() : entry.item.getAlias();
    case EntryIdRole:
        return entry.id;
    case SourceBoardIdRole:
        return entry.sourceBoardId;
    case SourceItemIdRole:
        return entry.sourceItemId;
    case ContentTypeRole:
        return static_cast<int>(entry.item.getContentType());
    case PreviewTextRole:
        return entry.item.getNormalizedText();
    default:
        return {};
    }
}

QHash<int, QByteArray> PasteStackSession::roleNames() const {
    auto roles = QAbstractListModel::roleNames();
    roles.insert(EntryIdRole, "entryId");
    roles.insert(SourceBoardIdRole, "sourceBoardId");
    roles.insert(SourceItemIdRole, "sourceItemId");
    roles.insert(NameRole, "name");
    roles.insert(ContentTypeRole, "contentType");
    roles.insert(PreviewTextRole, "previewText");
    return roles;
}

Qt::ItemFlags PasteStackSession::flags(const QModelIndex &index) const {
    const auto flags = QAbstractListModel::flags(index);
    return index.isValid() ? flags | Qt::ItemIsDragEnabled : flags;
}

QString PasteStackSession::entryIdAt(int row) const {
    return row >= 0 && row < entries_.size() ? entries_.at(row).id : QString();
}

ClipboardItem PasteStackSession::itemForEntryId(const QString &entryId) const {
    const int index = indexOfEntry(entryId);
    return index >= 0 ? entries_.at(index).item : ClipboardItem();
}

bool PasteStackSession::appendItem(const QString &sourceBoardId, const QString &sourceItemId,
        const ClipboardItem &item, bool fromLiveCopy) {
    if (sourceBoardId.isEmpty() || sourceItemId.isEmpty() || item.getName().isEmpty()) {
        return false;
    }

    ClipboardItem snapshot(item);
    snapshot.ensureMimeDataLoaded();
    const QMimeData *mimeData = snapshot.getMimeData();
    if (!mimeData || mimeData->formats().isEmpty()) {
        return false;
    }
    snapshot.setMimeDataLoader({});
    snapshot.setSourceFilePath({});
    snapshot.setMimeDataFileOffset(0);

    const int row = entries_.size();
    beginInsertRows(QModelIndex(), row, row);
    entries_.append({QUuid::createUuid().toString(QUuid::WithoutBraces).toLower(),
                     sourceBoardId, sourceItemId, snapshot, fromLiveCopy});
    endInsertRows();
    emit countChanged();
    return true;
}

void PasteStackSession::mergeCapturedMime(const QString &sourceItemId,
        const QMap<QString, QByteArray> &formats) {
    if (sourceItemId.isEmpty() || formats.isEmpty()) return;
    const auto merge = [&](Entry &entry) {
        if (!entry.fromLiveCopy || entry.sourceItemId != sourceItemId) return false;
        for (auto format = formats.cbegin(); format != formats.cend(); ++format)
            entry.item.setMimeFormat(format.key(), format.value());
        entry.item.reclassifyContentType();
        return true;
    };
    for (auto &consumed : consumedEntries_) merge(consumed.entry);
    for (int row = 0; row < entries_.size(); ++row) {
        if (merge(entries_[row])) emit dataChanged(index(row), index(row), {ContentTypeRole, PreviewTextRole});
    }
}

bool PasteStackSession::moveEntry(int fromRow, int toRow) {
    if (fromRow < 0 || fromRow >= entries_.size() || toRow < 0 || toRow >= entries_.size()
        || fromRow == toRow) {
        return false;
    }

    const int destinationChild = fromRow < toRow ? toRow + 1 : toRow;
    if (!beginMoveRows(QModelIndex(), fromRow, fromRow, QModelIndex(), destinationChild)) {
        return false;
    }
    entries_.move(fromRow, toRow);
    endMoveRows();
    return true;
}

void PasteStackSession::reverseOrder() {
    if (entries_.size() < 2) {
        return;
    }

    beginResetModel();
    std::reverse(entries_.begin(), entries_.end());
    endResetModel();
}

bool PasteStackSession::consumeEntry(const QString &entryId) {
    const int row = indexOfEntry(entryId);
    if (row < 0) {
        return false;
    }

    const bool undoWasAvailable = canUndo();
    consumedEntries_.append({entries_.at(row), row});
    beginRemoveRows(QModelIndex(), row, row);
    entries_.removeAt(row);
    endRemoveRows();
    emit countChanged();
    if (!undoWasAvailable) {
        emit canUndoChanged();
    }
    return true;
}

bool PasteStackSession::undoLastConsume() {
    if (consumedEntries_.isEmpty()) {
        return false;
    }

    const ConsumedEntry consumed = consumedEntries_.takeLast();
    const int row = std::clamp(consumed.row, 0, static_cast<int>(entries_.size()));
    beginInsertRows(QModelIndex(), row, row);
    entries_.insert(row, consumed.entry);
    endInsertRows();
    emit countChanged();
    if (!canUndo()) {
        emit canUndoChanged();
    }
    return true;
}

void PasteStackSession::clear() {
    const bool undoWasAvailable = canUndo();
    consumedEntries_.clear();
    if (entries_.isEmpty()) {
        if (undoWasAvailable) {
            emit canUndoChanged();
        }
        return;
    }

    beginResetModel();
    entries_.clear();
    endResetModel();
    emit countChanged();
    if (undoWasAvailable) {
        emit canUndoChanged();
    }
}

int PasteStackSession::indexOfEntry(const QString &entryId) const {
    if (entryId.isEmpty()) {
        return -1;
    }
    for (int index = 0; index < entries_.size(); ++index) {
        if (entries_.at(index).id == entryId) {
            return index;
        }
    }
    return -1;
}
