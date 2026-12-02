// input: Explicit metadata document path and ordered custom-board descriptors.
// output: Strict version-1 metadata loading and atomic ordered persistence.
// pos: Quick-only persistence boundary; clipboard payload files remain unchanged.
// update: Keep quick/README.md and application contracts in sync.
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

struct QuickBoardMetadata {
    QString id;
    QString title;
    QString color;
    bool archived = false;
};

class QuickBoardMetadataStore {
public:
    explicit QuickBoardMetadataStore(QString filePath);

    static QStringList colorPalette();
    bool load(QList<QuickBoardMetadata> *boards,QString *error) const;
    bool save(const QList<QuickBoardMetadata> &boards,QString *error) const;

private:
    QString filePath_;
};
