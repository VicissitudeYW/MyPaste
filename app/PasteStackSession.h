// input: Stable source identities and clipboard-item snapshots.
// output: Runtime-only temporary queue with independent ordering and consumption undo.
// pos: Application-layer state shared by Widgets and Quick presentations.
// update: Keep app/README.md in sync.
#ifndef MPASTE_PASTESTACKSESSION_H
#define MPASTE_PASTESTACKSESSION_H

#include <QAbstractListModel>
#include <QList>
#include <QMap>
#include <QString>

#include "data/ClipboardItem.h"

class PasteStackSession final : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY canUndoChanged)

public:
    enum Role {
        EntryIdRole = Qt::UserRole + 1,
        SourceBoardIdRole,
        SourceItemIdRole,
        NameRole,
        ContentTypeRole,
        PreviewTextRole
    };
    Q_ENUM(Role)

    explicit PasteStackSession(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    int count() const { return entries_.size(); }
    bool canUndo() const { return !consumedEntries_.isEmpty(); }
    QString entryIdAt(int row) const;
    ClipboardItem itemForEntryId(const QString &entryId) const;
    bool appendItem(const QString &sourceBoardId, const QString &sourceItemId, const ClipboardItem &item,
                    bool fromLiveCopy = false);
    void mergeCapturedMime(const QString &sourceItemId, const QMap<QString, QByteArray> &formats);
    bool moveEntry(int fromRow, int toRow);
    void reverseOrder();
    bool consumeEntry(const QString &entryId);
    bool undoLastConsume();
    void clear();

signals:
    void countChanged();
    void canUndoChanged();

private:
    struct Entry {
        QString id;
        QString sourceBoardId;
        QString sourceItemId;
        ClipboardItem item;
        bool fromLiveCopy = false;
    };

    struct ConsumedEntry {
        Entry entry;
        int row = 0;
    };

    int indexOfEntry(const QString &entryId) const;

    QList<Entry> entries_;
    QList<ConsumedEntry> consumedEntries_;
};

#endif // MPASTE_PASTESTACKSESSION_H
