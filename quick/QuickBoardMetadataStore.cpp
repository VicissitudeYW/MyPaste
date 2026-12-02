// input: QuickBoardMetadataStore API calls and version-1 through version-3 JSON documents.
// output: Validated ordered descriptors or atomically committed metadata bytes.
// pos: Quick-only metadata persistence; never reads or writes .mpaste payloads.
// update: Keep quick/README.md and application contracts in sync.
#include "QuickBoardMetadataStore.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <utility>

namespace {
bool fail(QString *error,const QString &message) {
    if(error) *error=message;
    return false;
}

bool hasExactKeys(const QJsonObject &object,const QStringList &keys) {
    if(object.size()!=keys.size()) return false;
    for(const QString &key:keys) if(!object.contains(key)) return false;
    return true;
}

bool validateBoards(const QList<QuickBoardMetadata> &boards,QString *error) {
    QSet<QString> ids;
    QSet<QString> titles;
    const QStringList palette=QuickBoardMetadataStore::colorPalette();
    for(const QuickBoardMetadata &board:boards) {
        const QUuid uuid(board.id);
        if(uuid.isNull()) return fail(error,QStringLiteral("Invalid board UUID"));
        const QString normalizedId=uuid.toString(QUuid::WithoutBraces).toLower();
        if(ids.contains(normalizedId)) return fail(error,QStringLiteral("Duplicate board UUID"));
        ids.insert(normalizedId);

        const QString trimmed=board.title.trimmed();
        if(trimmed.isEmpty() || trimmed!=board.title || board.title.size()>40)
            return fail(error,QStringLiteral("Invalid board title"));
        const QString foldedTitle=board.title.toCaseFolded();
        if(titles.contains(foldedTitle)) return fail(error,QStringLiteral("Duplicate board title"));
        titles.insert(foldedTitle);

        if(!palette.contains(board.color)) return fail(error,QStringLiteral("Invalid board color"));

        QSet<QString> itemIds;
        for(const QString &itemId:board.itemOrder) {
            if(itemId.isEmpty()) return fail(error,QStringLiteral("Invalid item order ID"));
            if(itemIds.contains(itemId)) return fail(error,QStringLiteral("Duplicate item order ID"));
            itemIds.insert(itemId);
        }
    }
    return true;
}
}

QuickBoardMetadataStore::QuickBoardMetadataStore(QString filePath)
    :filePath_(std::move(filePath)) {}

QStringList QuickBoardMetadataStore::colorPalette() {
    return {QStringLiteral("#E96766"),QStringLiteral("#E8A847"),
        QStringLiteral("#DBBF45"),QStringLiteral("#69A77A"),
        QStringLiteral("#42A9A5"),QStringLiteral("#518FC8"),
        QStringLiteral("#8071BD"),QStringLiteral("#B56B9D")};
}

bool QuickBoardMetadataStore::load(QList<QuickBoardMetadata> *boards,QString *error) const {
    if(error) error->clear();
    if(!boards) return fail(error,QStringLiteral("Board output is required"));
    if(!QFileInfo::exists(filePath_)) {
        boards->clear();
        return true;
    }

    QFile file(filePath_);
    if(!file.open(QIODevice::ReadOnly)) return fail(error,file.errorString());
    QJsonParseError parseError;
    const QJsonDocument document=QJsonDocument::fromJson(file.readAll(),&parseError);
    if(parseError.error!=QJsonParseError::NoError || !document.isObject())
        return fail(error,QStringLiteral("Malformed board metadata: %1").arg(parseError.errorString()));

    const QJsonObject root=document.object();
    if(!hasExactKeys(root,{QStringLiteral("version"),QStringLiteral("boards")})
        || !root.value(QStringLiteral("version")).isDouble()
        || !root.value(QStringLiteral("boards")).isArray())
        return fail(error,QStringLiteral("Unsupported or invalid board metadata schema"));

    const double versionValue=root.value(QStringLiteral("version")).toDouble(-1.0);
    if(versionValue!=1.0 && versionValue!=2.0 && versionValue!=3.0)
        return fail(error,QStringLiteral("Unsupported or invalid board metadata schema"));
    const int version=static_cast<int>(versionValue);

    QList<QuickBoardMetadata> parsed;
    const QJsonArray array=root.value(QStringLiteral("boards")).toArray();
    parsed.reserve(array.size());
    for(const QJsonValue &value:array) {
        if(!value.isObject()) return fail(error,QStringLiteral("Invalid board metadata entry"));
        const QJsonObject object=value.toObject();
        const QStringList v1Keys{QStringLiteral("id"),QStringLiteral("title"),QStringLiteral("color")};
        const QStringList v2Keys{QStringLiteral("id"),QStringLiteral("title"),QStringLiteral("color"),QStringLiteral("archived")};
        const QStringList v3Keys{QStringLiteral("id"),QStringLiteral("title"),QStringLiteral("color"),
            QStringLiteral("archived"),QStringLiteral("itemOrder")};
        if((version==1 && !hasExactKeys(object,v1Keys))
            || (version==2 && !hasExactKeys(object,v2Keys))
            || (version==3 && !hasExactKeys(object,v3Keys))
            || !object.value(QStringLiteral("id")).isString()
            || !object.value(QStringLiteral("title")).isString()
            || !object.value(QStringLiteral("color")).isString()
            || (version>=2 && !object.value(QStringLiteral("archived")).isBool())
            || (version==3 && !object.value(QStringLiteral("itemOrder")).isArray()))
            return fail(error,QStringLiteral("Invalid board metadata fields"));

        QStringList itemOrder;
        if(version==3) {
            const QJsonArray orderArray=object.value(QStringLiteral("itemOrder")).toArray();
            itemOrder.reserve(orderArray.size());
            for(const QJsonValue &itemId:orderArray) {
                if(!itemId.isString()) return fail(error,QStringLiteral("Invalid item order entry"));
                itemOrder.append(itemId.toString());
            }
        }
        parsed.append({object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("title")).toString(),
            object.value(QStringLiteral("color")).toString(),
            version>=2 && object.value(QStringLiteral("archived")).toBool(),itemOrder});
    }
    if(!validateBoards(parsed,error)) return false;
    *boards=parsed;
    return true;
}

bool QuickBoardMetadataStore::save(const QList<QuickBoardMetadata> &boards,QString *error) const {
    if(error) error->clear();
    if(!validateBoards(boards,error)) return false;

    QJsonArray array;
    for(const QuickBoardMetadata &board:boards) {
        QJsonArray itemOrder;
        for(const QString &itemId:board.itemOrder) itemOrder.append(itemId);
        array.append(QJsonObject{{QStringLiteral("id"),board.id},
            {QStringLiteral("title"),board.title},{QStringLiteral("color"),board.color},
            {QStringLiteral("archived"),board.archived},{QStringLiteral("itemOrder"),itemOrder}});
    }
    const QJsonDocument document(QJsonObject{{QStringLiteral("version"),3},
        {QStringLiteral("boards"),array}});

    QSaveFile file(filePath_);
    file.setDirectWriteFallback(false);
    if(!file.open(QIODevice::WriteOnly)) return fail(error,file.errorString());
    const QByteArray bytes=document.toJson(QJsonDocument::Indented);
    if(file.write(bytes)!=bytes.size()) {
        const QString message=file.errorString();
        file.cancelWriting();
        return fail(error,message);
    }
    if(!file.commit()) return fail(error,file.errorString());
    return true;
}
