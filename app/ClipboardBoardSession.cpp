// input: Board service events and stable item identities.
// output: Shared checked deletion results, edits and exact-baseline sharing updates preserving local icons.
// pos: Application board session, GUI-thread only; disk work stays with existing service.
// update: Keep app/README.md in sync.
#include "ClipboardBoardSession.h"
#include "widget/ClipboardBoardActionService.h"
#include "utils/MPasteSettings.h"
#include "data/LocalSaver.h"
#include "utils/ThumbnailBuilder.h"
#include "utils/FolderShareBundle.h"
#include <QCryptographicHash>
#include <QDataStream>
#include <QDebug>
#include <QFileInfo>
#include <QRegularExpression>
#include <QScopedValueRollback>
#include <QSet>
#include <QTextDocument>
#include <QTextFormat>
#include <QUuid>

namespace {
bool isEditableTextFormat(const QString &format, const QString &mimeType) {
    const QStringList parts = format.split(QLatin1Char(';'));
    if (parts.size() > 2 || parts.first().trimmed().compare(
            mimeType, Qt::CaseInsensitive) != 0) return false;
    if (parts.size() == 1) return true;
    const QString parameter = parts.at(1).trimmed();
    const int equals = parameter.indexOf(QLatin1Char('='));
    if (equals < 0 || parameter.left(equals).trimmed().compare(
            QStringLiteral("charset"), Qt::CaseInsensitive) != 0) return false;
    QString charset = parameter.mid(equals + 1).trimmed();
    if (charset.startsWith(QLatin1Char('"')) && charset.endsWith(QLatin1Char('"')))
        charset = charset.mid(1, charset.size() - 2);
    return charset.compare(QStringLiteral("utf-8"), Qt::CaseInsensitive) == 0;
}

bool hasEditableTextFormats(const ClipboardItem &item) {
    const ContentType type = item.getContentType();
    if (type != Text && type != Link && type != Color) return false;
    QStringList formats;
    if (item.isMimeDataLoaded()) {
        const QMimeData *mime = item.getMimeData();
        if (!mime) return false;
        formats = mime->formats();
    } else if (!LocalSaver::mimeFormatNames(item.sourceFilePath(), item.mimeDataFileOffset(), &formats)) {
        return false;
    }
    if (formats.isEmpty()) return false;
    for (const QString &format : formats) {
        if (!isEditableTextFormat(format, QStringLiteral("text/plain"))) return false;
    }
    return true;
}

bool readOriginalPlainText(ClipboardItem &item, QString *text) {
    if (!item.isMimeDataLoaded() && !LocalSaver::loadMimeSection(
            item.sourceFilePath(), item.mimeDataFileOffset(), item, false, true)) return false;
    const QMimeData *mime = item.getMimeData();
    if (!mime || mime->formats().isEmpty()) return false;
    bool first = true;
    QString original;
    for (const QString &format : mime->formats()) {
        if (!isEditableTextFormat(format, QStringLiteral("text/plain"))) return false;
        const QByteArray bytes = mime->data(format);
        const QString decoded = QString::fromUtf8(bytes);
        if (bytes.isEmpty() || decoded.toUtf8() != bytes || (!first && decoded != original)) return false;
        original = decoded;
        first = false;
    }
    *text = original;
    return true;
}

QByteArray itemMimeRevision(ClipboardItem &item) {
    if (!item.isMimeDataLoaded() && !LocalSaver::loadMimeSection(
            item.sourceFilePath(), item.mimeDataFileOffset(), item, false, true)) return {};
    const QMimeData *mime = item.getMimeData();
    if (!mime || mime->formats().isEmpty()) return {};
    QMap<QString, QByteArray> formats;
    for (const QString &name : mime->formats()) formats.insert(name, mime->data(name));
    return FolderShareBundle::mimeRevision(formats);
}

bool matchesEditableSource(ClipboardItem &visible, const ClipboardItem &original,
                           const QByteArray &revision) {
    const QByteArray visibleRevision = itemMimeRevision(visible);
    if (visibleRevision.isEmpty()) return false;
    if (visibleRevision == revision) return true;
    // A previously materialized model may contain the existing display loader's
    // cleaned CF_HTML. Accept only that exact representation of the raw source.
    ClipboardItem displayed(original.getIcon(), original.getMimeData());
    return itemMimeRevision(displayed) == visibleRevision;
}

bool matchesEditedMime(ClipboardItem &item, const QByteArray &fingerprint,
                       const QByteArray &revision) {
    if (item.fingerprint() != fingerprint) return false;
    const QByteArray currentRevision = itemMimeRevision(item);
    return !currentRevision.isEmpty() && currentRevision == revision;
}

bool htmlHasResources(const QString &html) {
    static const QRegularExpression resourceTag(
        QStringLiteral(R"(<\s*(?:img|object|embed|iframe|script|link)\b)"),
        QRegularExpression::CaseInsensitiveOption);
    if (resourceTag.match(html).hasMatch()) return true;
    static const QRegularExpression resourceCss(
        QStringLiteral(R"(url\s*\(|@import\b)"), QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression styleBlock(
        QStringLiteral(R"(<\s*style\b[^>]*>([\s\S]*?)(?:</\s*style\s*>|$))"),
        QRegularExpression::CaseInsensitiveOption);
    auto blocks = styleBlock.globalMatch(html);
    while (blocks.hasNext()) {
        if (resourceCss.match(blocks.next().captured(1)).hasMatch()) return true;
    }
    // Inspect attributes only inside tags, so literal text such as url(...) remains editable.
    static const QRegularExpression tag(QStringLiteral(R"re(<(?:"[^"]*"|'[^']*'|[^'">])*>)re"));
    static const QRegularExpression styleAttribute(
        QStringLiteral(R"re(\sstyle\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s>]+)))re"),
        QRegularExpression::CaseInsensitiveOption);
    auto tags = tag.globalMatch(html);
    while (tags.hasNext()) {
        const auto style = styleAttribute.match(tags.next().captured());
        for (int capture = 1; capture <= 3; ++capture) {
            if (resourceCss.match(style.captured(capture)).hasMatch()) return true;
        }
    }
    return false;
}

class EditTextDocument final : public QTextDocument {
public:
    bool requestedResource() const { return requestedResource_; }
protected:
    QVariant loadResource(int type, const QUrl &url) override {
        Q_UNUSED(type);
        Q_UNUSED(url);
        requestedResource_ = true;
        // A valid empty payload also prevents Qt's global provider fallback.
        return QVariant(QByteArray());
    }
private:
    bool requestedResource_ = false;
};

bool normalizeEditableHtml(const QString &source, QString *html, QString *text) {
    const QString cleaned = cleanClipboardHtml(source);
    if (htmlHasResources(cleaned)) return false;
    EditTextDocument document;
    document.setUndoRedoEnabled(false);
    document.setHtml(cleaned);
    for (const QTextFormat &format : document.allFormats()) {
        if (format.hasProperty(QTextFormat::ImageName)
            || format.hasProperty(QTextFormat::BackgroundImageUrl)) return false;
    }
    // Layout resolves resource requests that may be deferred until rendering.
    document.size();
    const QString normalized = document.toHtml();
    if (document.requestedResource() || htmlHasResources(normalized)) return false;
    *html = normalized;
    *text = document.toPlainText();
    return true;
}

bool readEditableRichText(ClipboardItem &item, QString *html, QString *text,
                          QByteArray *revision, QString *errorMessage) {
    if (!item.isMimeDataLoaded() && !LocalSaver::loadMimeSection(
            item.sourceFilePath(), item.mimeDataFileOffset(), item, false, true)) {
        *errorMessage = ClipboardBoardSession::tr("Unable to read the original item.");
        return false;
    }
    const QMimeData *mime = item.getMimeData();
    if (!mime || mime->formats().isEmpty()) {
        *errorMessage = ClipboardBoardSession::tr("Unable to read the original item.");
        return false;
    }
    bool foundHtml = false;
    bool foundPlain = false;
    QString originalHtml;
    QString originalPlain;
    for (const QString &format : mime->formats()) {
        const bool isHtml = isEditableTextFormat(format, QStringLiteral("text/html"));
        const bool isPlain = isEditableTextFormat(format, QStringLiteral("text/plain"));
        if (!isHtml && !isPlain) {
            *errorMessage = ClipboardBoardSession::tr("This item contains an unsupported MIME format: %1.").arg(format);
            return false;
        }
        const QByteArray bytes = mime->data(format);
        const QString decoded = QString::fromUtf8(bytes);
        if (decoded.toUtf8() != bytes) {
            *errorMessage = ClipboardBoardSession::tr("The item contains text that is not valid UTF-8.");
            return false;
        }
        bool &found = isHtml ? foundHtml : foundPlain;
        QString &original = isHtml ? originalHtml : originalPlain;
        if (found && decoded != original) {
            *errorMessage = ClipboardBoardSession::tr("The item contains conflicting copies of the same text format.");
            return false;
        }
        original = decoded;
        found = true;
    }
    if (!foundHtml) {
        *errorMessage = ClipboardBoardSession::tr("Only plain text or supported HTML can be edited safely.");
        return false;
    }
    if (!normalizeEditableHtml(originalHtml, html, text)) {
        *errorMessage = ClipboardBoardSession::tr("HTML with embedded or external resources cannot be edited safely.");
        return false;
    }
    *revision = itemMimeRevision(item);
    if (revision->isEmpty()) {
        *errorMessage = ClipboardBoardSession::tr("Unable to read the original item.");
        return false;
    }
    return true;
}

bool hasOtherMatchingContent(const ClipboardBoardModel *model, const ClipboardBoardService *service,
                            const QByteArray &fingerprint, const QString &excludedName = {}) {
    for (int row = 0; row < model->rowCount(); ++row) {
        const ClipboardItem item = model->itemAt(row);
        if (item.getName() != excludedName && item.fingerprint() == fingerprint) return true;
    }
    for (const auto &item : service->indexedItemsMeta()) {
        if (item.name != excludedName && item.fingerprint == fingerprint
            && QFileInfo::exists(item.filePath)) return true;
    }
    return false;
}
}

QByteArray ClipboardBoardSession::itemMimeRevisionForEdit(ClipboardItem &item) const {
    return itemMimeRevision(item);
}
bool ClipboardBoardSession::matchesItemSourceForEdit(ClipboardItem &visible,
                                                    const ClipboardItem &original,
                                                    const QByteArray &revision) const {
    return matchesEditableSource(visible, original, revision);
}
bool ClipboardBoardSession::readOriginalPlainTextForEdit(ClipboardItem &item, QString *text) const {
    return readOriginalPlainText(item, text);
}
bool ClipboardBoardSession::hasOtherMatchingItemForEdit(const QByteArray &fingerprint,
                                                       const QString &excludedName) const {
    return hasOtherMatchingContent(model_, service_, fingerprint, excludedName);
}

ClipboardBoardSession::ClipboardBoardSession(const QString &c,QObject *p)
    :QObject(p),model_(new ClipboardBoardModel(this)),service_(new ClipboardBoardService(c,this)) {
    connect(service_,&ClipboardBoardService::itemsLoaded,this,[this](const auto &items) {
        if(!managed_) for(const auto &entry:items) appendLoaded(entry.second);
        emit itemsArrived(items); if(!managed_) emit itemCountChanged(model_->rowCount());
    });
    connect(service_,&ClipboardBoardService::pendingItemReady,this,[this](const QString &name,const ClipboardItem &item) {
        if(!managed_) applyPending(name,item);
        emit pendingArrived(name,item);
    });
    connect(service_,&ClipboardBoardService::thumbnailReady,this,[this](const QString &name,const QPixmap &image) {
        if(!managed_) applyThumbnail(name,image);
        emit thumbnailArrived(name,image);
    });
    connect(service_,&ClipboardBoardService::localPersistenceChanged,this,[this] {
        invalidateItemEditUndoIfChanged();
        if(!managed_) emit localPersistenceChanged();
    });
    connect(model_,&QAbstractItemModel::rowsRemoved,this,[this] { invalidateItemEditUndoIfChanged(); });
    connect(model_,&QAbstractItemModel::modelReset,this,[this] { invalidateItemEditUndoIfChanged(); });
    connect(model_,&QAbstractItemModel::dataChanged,this,
            [this](const QModelIndex &first,const QModelIndex &last,const QList<int> &roles) {
        if (!itemEditUndo_ || (!roles.isEmpty() && !roles.contains(ClipboardBoardModel::ItemRole))) return;
        const int row = model_->rowForName(itemEditUndo_->original.getName());
        if (row >= first.row() && row <= last.row()) invalidateItemEditUndoIfChanged();
    });
}
bool ClipboardBoardSession::appendLoaded(const ClipboardItem &item,bool favorite) {
    if(item.getName().isEmpty() || model_->rowForName(item.getName())>=0) return false;
    const bool starred=favorite || getCategory()==MPasteSettings::STAR_CATEGORY_NAME || favorites_.contains(item.fingerprint());
    if(item.isPinned()) {
        int row=0; while(row<model_->rowCount() && model_->itemAt(row).isPinned()) ++row;
        model_->insertItem(row,item,starred);
    } else model_->appendItem(item,starred);
    return true;
}
ClipboardItem ClipboardBoardSession::resolve(const QString &name) const {
    const int row=model_->rowForName(name);
    return row<0 ? ClipboardItem() : model_->itemAt(row);
}
QVariantMap ClipboardBoardSession::itemEditDetails(const QString &itemId) const {
    ClipboardItem item = resolve(itemId);
    if (item.getName().isEmpty()) return {};
    QString text;
    QString html;
    QString richError;
    QByteArray revision;
    ClipboardItem current = service_->loadItemLight(service_->filePathForName(itemId), true);
    bool richReadable = current.getName() == itemId
        && readEditableRichText(current, &html, &text, &revision, &richError);
    if (richReadable && !matchesEditableSource(item, current, revision)) {
        richReadable = false;
        richError = tr("The item changed. Reopen the editor to load its current content.");
    }
    if (richError.isEmpty() && !richReadable) richError = tr("Unable to read the original item.");
    const bool supported = !richReadable && hasEditableTextFormats(item);
    const bool readable = supported && readOriginalPlainText(item, &text);
    QVariantMap details{{QStringLiteral("title"), item.getAlias()},
                        {QStringLiteral("text"), text},
                        {QStringLiteral("html"), richReadable ? html : QString()},
                        {QStringLiteral("editRevision"), richReadable ? QString::fromLatin1(revision.toHex()) : QString()},
                        {QStringLiteral("canEditText"), readable},
                        {QStringLiteral("canEditRichText"), richReadable}};
    if (!readable && !richReadable) details.insert(QStringLiteral("error"),
        supported ? tr("Unable to read the original item.") : richError);
    return details;
}
QString ClipboardBoardSession::createTextItem(const QString &text, const QString &alias,
                                            QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (text.trimmed().isEmpty()) {
        if (errorMessage) *errorMessage = tr("Text cannot be empty.");
        return {};
    }
    QMimeData mime;
    mime.setText(text);
    ClipboardItem item(QPixmap(), &mime);
    if (hasOtherMatchingContent(model_, service_, item.fingerprint())) {
        if (errorMessage) *errorMessage = tr("An item with matching content already exists.");
        return {};
    }
    do {
        item.setName(QUuid::createUuid().toString(QUuid::WithoutBraces));
    } while (model_->rowForName(item.getName()) >= 0 || QFileInfo::exists(service_->filePathForItem(item)));
    item.setAlias(alias.trimmed());
    if (!service_->saveItemChecked(item, false, errorMessage)) return {};
    ClipboardItem saved = service_->loadItemLight(service_->filePathForItem(item));
    if (saved.getName().isEmpty()) saved = item;
    int row = 0;
    while (row < model_->rowCount() && model_->itemAt(row).isPinned()) ++row;
    model_->insertItem(row, saved, getCategory() == MPasteSettings::STAR_CATEGORY_NAME
        || favorites_.contains(saved.fingerprint()));
    emit itemCountChanged(model_->rowCount());
    emit itemEdited(saved.getName());
    return saved.getName();
}
bool ClipboardBoardSession::importSharedSnapshot(const ClipboardItem &source, QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    const auto fail = [errorMessage](const QString &reason) {
        if (errorMessage) *errorMessage = reason;
        return false;
    };
    if (!service_->isIndexReady()) return fail(tr("History is still loading. Retry shortly."));
    if (!FolderShareBundle::isUuid(source.getName()) || source.isPinned() || !source.getTime().isValid())
        return fail(tr("The shared local item identity is invalid."));
    const QString path = service_->filePathForItem(source);
    if (!FolderShareBundle::safePath(service_->saveDir(), true, errorMessage)
        || !FolderShareBundle::safePath(path, true, errorMessage)
        || !FolderShareBundle::containsPath(MPasteSettings::getInst()->getSaveDir(), path)) return false;
    if (service_->isItemSavePending(source.getName()))
        return fail(tr("The imported item is still being saved. Retry shortly."));
    QMap<QString, QByteArray> expected;
    const QMimeData *mime = source.getMimeData();
    if (!mime) return fail(tr("The shared item has no MIME data."));
    for (const QString &format : mime->formats()) expected.insert(format, mime->data(format));
    const auto matchesSaved = [&](const ClipboardItem &saved) {
        if (saved.getName() != source.getName() || saved.getTime() != source.getTime()
            || saved.getTitle() != source.getTitle() || saved.getAlias() != source.getAlias()
            || saved.getSourceApp() != source.getSourceApp() || saved.isPinned()
            || saved.getContentType() != source.getContentType()) return false;
        QMap<QString, QByteArray> actual;
        return FolderShareBundle::readSourceMime(path, saved.mimeDataFileOffset(), &actual, errorMessage)
            && actual == expected;
    };
    const bool existed = QFileInfo::exists(path);
    if (existed) {
        // A pending intent may already have saved this exact UUID before a crash.
        // Any changed metadata or MIME is a conflict and must remain untouched.
        const ClipboardItem existing = service_->loadItemLight(path);
        if (!matchesSaved(existing))
            return fail(tr("The predetermined local item already exists with different content. It was kept."));
    } else {
        if (model_->rowForName(source.getName()) >= 0)
            return fail(tr("The predetermined local item ID is already in use. Retry after resolving the conflict."));
        if (!service_->saveItemChecked(source, false, errorMessage)) return false;
    }
    ClipboardItem saved = service_->loadItemLight(path, true);
    if (!matchesSaved(saved))
        return fail(tr("The imported item could not be verified after saving. Retry the import."));
    if (model_->rowForName(saved.getName()) < 0) {
        int row = 0;
        while (row < model_->rowCount() && model_->itemAt(row).isPinned()) ++row;
        model_->insertItem(row, saved, getCategory() == MPasteSettings::STAR_CATEGORY_NAME
            || favorites_.contains(saved.fingerprint()));
        emit itemCountChanged(model_->rowCount());
    }
    emit localPersistenceChanged();
    emit itemEdited(saved.getName());
    return true;
}
bool ClipboardBoardSession::sharedItemMime(const QString &itemId,
        QMap<QString, QByteArray> *mime, QString *errorMessage) const {
    const auto fail = [errorMessage] {
        if (errorMessage) *errorMessage = tr("The linked item changed, was deleted or is still saving. Keep local content and retry after resolving the conflict.");
        return false;
    };
    if (!mime) return fail();
    ClipboardBoardService::IndexedSourceSnapshot source;
    if (service_->snapshotIndexedItem(itemId, &source) != ClipboardBoardService::ExternalAccessStatus::Ok)
        return fail();
    if (!FolderShareBundle::containsPath(MPasteSettings::getInst()->getSaveDir(), source.meta.filePath)
        || !FolderShareBundle::readSourceMime(source.meta.filePath, source.meta.mimeDataOffset, mime, errorMessage))
        return false;
    if (!service_->isIndexedSourceCurrent(source)) return fail();
    const ClipboardItem *visible = model_->itemPtrAt(model_->rowForName(itemId));
    if (visible && visible->getName() == itemId) {
        if (visible->fingerprint() != source.meta.fingerprint) return fail();
        if (visible->isMimeDataLoaded()) {
            ClipboardItem copy = *visible;
            ClipboardItem raw;
            for (auto it = mime->cbegin(); it != mime->cend(); ++it) raw.setMimeFormat(it.key(), it.value());
            // Existing display-loaded CF_HTML may contain the constructor's exact cleaned view.
            if (!matchesEditableSource(copy, raw, FolderShareBundle::mimeRevision(*mime))) return fail();
        }
    }
    return true;
}

bool ClipboardBoardSession::applySharedUpdate(const QString &itemId,
        const QByteArray &expectedRevision, const QMap<QString, QByteArray> &mime,
        QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    QMap<QString, QByteArray> before;
    if (itemEditSaveInProgress_ || !sharedItemMime(itemId, &before, errorMessage)) return false;
    const QByteArray oldRevision = FolderShareBundle::mimeRevision(before);
    if (expectedRevision.size() != 32 || oldRevision != expectedRevision) {
        if (errorMessage) *errorMessage = tr("The linked item has local content changes. Import this version as a separate copy to keep both.");
        return false;
    }
    if (before == mime) return true;
    const QString path = service_->filePathForName(itemId);
    LocalSaver saver;
    ClipboardItem item = saver.loadFromFile(path);
    if (item.getName() != itemId) return false;
    // Preserve every local metadata field while replacing only the full MIME content.
    if (!LocalSaver::loadMimeSection(path, item.mimeDataFileOffset(), item, false, true)) return false;
    ClipboardItem edited;
    edited.setIcon(item.getIcon());
    for (auto it = mime.cbegin(); it != mime.cend(); ++it) edited.setMimeFormat(it.key(), it.value());
    edited.setName(item.getName());
    edited.setTime(item.getTime());
    edited.setAlias(item.getAlias());
    edited.setPinned(item.isPinned());
    edited.setSourceApp(item.getSourceApp());
    edited.setTitle(item.getTitle());
    edited.setUrl(item.getUrl());
    edited.setFavicon(item.getFavicon());
    item = ThumbnailBuilder::prepareItemForDisplayAndSave(edited);
    QMap<QString, QByteArray> finalCheck;
    if (!sharedItemMime(itemId, &finalCheck, errorMessage) || finalCheck != before) return false;
    QScopedValueRollback<bool> saving(itemEditSaveInProgress_, true);
    if (!service_->saveItemChecked(item, true, errorMessage)) return false;
    ClipboardItem saved = service_->loadItemLight(path, true);
    QMap<QString, QByteArray> actual;
    if (saved.getName() != itemId || !FolderShareBundle::readSourceMime(
            path, saved.mimeDataFileOffset(), &actual, errorMessage) || actual != mime) {
        if (errorMessage) *errorMessage = tr("The linked update was saved but readback failed. Retry this version to recover its recorded intent.");
        return false;
    }
    const int row = model_->rowForName(itemId);
    if (row >= 0) model_->updateItem(row, saved, true);
    model_->setFavoriteByFingerprint(saved.fingerprint(), getCategory() == MPasteSettings::STAR_CATEGORY_NAME
        || favorites_.contains(saved.fingerprint()));
    emit localPersistenceChanged();
    emit itemEdited(itemId);
    return true;
}

bool ClipboardBoardSession::renameItem(const QString &itemId, const QString &alias,
                                      QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    ClipboardBoardService::IndexedSourceSnapshot source;
    const auto status = service_->snapshotIndexedItem(itemId, &source);
    if (status != ClipboardBoardService::ExternalAccessStatus::Ok) {
        if (errorMessage) {
            if (status == ClipboardBoardService::ExternalAccessStatus::ItemSaving)
                *errorMessage = tr("The item is still being saved. Please try again.");
            else if (status == ClipboardBoardService::ExternalAccessStatus::IndexNotReady)
                *errorMessage = tr("History is still loading. Please try again.");
            else *errorMessage = tr("The item is no longer available.");
        }
        return false;
    }
    ClipboardItem item = service_->loadItemLight(source.meta.filePath, false);
    if (item.getName() != itemId || item.fingerprint() != source.meta.fingerprint
        || service_->filePathForItem(item) != source.meta.filePath
        || !service_->isIndexedSourceCurrent(source)) {
        if (errorMessage) *errorMessage = tr("The item changed. Please try again.");
        return false;
    }
    const QString title = alias.trimmed();
    if (item.getAlias() != title) {
        item.setAlias(title);
        if (!service_->updateMetadataChecked(item, errorMessage)) return false;
    }
    ClipboardItem saved = service_->loadItemLight(source.meta.filePath, true);
    if (saved.getName() != itemId) saved = item;
    const int row = model_->rowForName(itemId);
    const ClipboardItem *visible = model_->itemPtrAt(row);
    if (visible && visible->getName() == itemId) model_->updateItem(row, saved);
    emit itemEdited(itemId);
    return true;
}
bool ClipboardBoardSession::updateItemText(const QString &itemId, const QString &text,
                                          QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (itemEditSaveInProgress_) {
        if (errorMessage) *errorMessage = tr("The item is still being saved. Please try again.");
        return false;
    }
    const int row = model_->rowForName(itemId);
    if (row < 0) {
        if (errorMessage) *errorMessage = tr("The item is no longer available.");
        return false;
    }
    if (text.trimmed().isEmpty()) {
        if (errorMessage) *errorMessage = tr("Text cannot be empty.");
        return false;
    }
    ClipboardItem original = model_->itemAt(row);
    if (!hasEditableTextFormats(original)) {
        if (errorMessage) *errorMessage = tr("Only plain-text items can be edited safely.");
        return false;
    }
    QString originalText;
    if (!readOriginalPlainText(original, &originalText)) {
        if (errorMessage) *errorMessage = tr("Unable to read the original item.");
        return false;
    }
    if (originalText == text) return true;
    QMimeData mime;
    mime.setText(text);
    ClipboardItem item(original.getIcon(), &mime);
    item.setName(original.getName());
    item.setTime(original.getTime());
    item.setAlias(original.getAlias());
    item.setPinned(original.isPinned());
    item.setSourceApp(original.getSourceApp());
    if (hasOtherMatchingContent(model_, service_, item.fingerprint(), itemId)) {
        if (errorMessage) *errorMessage = tr("An item with matching content already exists.");
        return false;
    }
    return commitItemEdit(original, item, errorMessage);
}
bool ClipboardBoardSession::updateItemRichText(const QString &itemId, const QString &editedHtml,
                                              const QByteArray &expectedRevision, QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (itemEditSaveInProgress_) {
        if (errorMessage) *errorMessage = tr("The item is still being saved. Please try again.");
        return false;
    }
    ClipboardItem visible = resolve(itemId);
    if (visible.getName().isEmpty()) {
        if (errorMessage) *errorMessage = tr("The item is no longer available.");
        return false;
    }
    QString originalHtml;
    QString originalText;
    QString readError;
    QByteArray currentRevision;
    ClipboardItem current = service_->loadItemLight(service_->filePathForName(itemId), true);
    if (current.getName() != itemId) {
        if (errorMessage) *errorMessage = tr("Unable to read the original item.");
        return false;
    }
    if (!readEditableRichText(current, &originalHtml, &originalText, &currentRevision, &readError)) {
        if (errorMessage) *errorMessage = readError;
        return false;
    }
    if (expectedRevision.size() != 32 || currentRevision != expectedRevision
        || !matchesEditableSource(visible, current, currentRevision)) {
        if (errorMessage) *errorMessage = tr("The item changed. Reopen the editor to load its current content.");
        return false;
    }
    QString html;
    QString text;
    if (!normalizeEditableHtml(editedHtml, &html, &text)) {
        if (errorMessage) *errorMessage = tr("HTML with embedded or external resources cannot be edited safely.");
        return false;
    }
    // QML compares its initial formatted HTML first. This also preserves bytes for
    // equivalent Qt documents submitted directly, without replacing the previous undo.
    if (html == originalHtml) return true;
    if (text.trimmed().isEmpty()) {
        if (errorMessage) *errorMessage = tr("Text cannot be empty.");
        return false;
    }
    QMimeData mime;
    mime.setHtml(html);
    mime.setText(text);
    ClipboardItem item(current.getIcon(), &mime);
    item.setName(current.getName());
    item.setTime(current.getTime());
    item.setAlias(current.getAlias());
    item.setPinned(current.isPinned());
    item.setSourceApp(current.getSourceApp());
    if (hasOtherMatchingContent(model_, service_, item.fingerprint(), itemId)) {
        if (errorMessage) *errorMessage = tr("An item with matching content already exists.");
        return false;
    }
    // Checked saves do not prepare thumbnails. Build one from the new HTML before saving.
    item = ThumbnailBuilder::prepareItemForDisplayAndSave(item);
    return commitItemEdit(current, item, errorMessage);
}
bool ClipboardBoardSession::commitItemEdit(const ClipboardItem &original, const ClipboardItem &edited,
                                          QString *errorMessage) {
    ClipboardItem item = edited;
    const QByteArray revision = itemMimeRevision(item);
    if (revision.isEmpty()) {
        if (errorMessage) *errorMessage = tr("Unable to read the edited item.");
        return false;
    }
    const QString itemId = original.getName();
    {
        QScopedValueRollback<bool> saving(itemEditSaveInProgress_, true);
        if (!service_->saveItemChecked(item, true, errorMessage)) return false;
        ClipboardItem saved = service_->loadItemLight(service_->filePathForItem(item), true);
        if (saved.getName().isEmpty()) saved = item;
        const int currentRow = model_->rowForName(itemId);
        if (currentRow >= 0) model_->updateItem(currentRow, saved, true);
        model_->setFavoriteByFingerprint(saved.fingerprint(), getCategory() == MPasteSettings::STAR_CATEGORY_NAME
            || favorites_.contains(saved.fingerprint()));
        // LocalSaver writes these exact MIME bytes, including every format name.
        itemEditUndo_ = ItemEditUndo{original, item.fingerprint(), revision};
    }
    emit itemEditUndoChanged();
    emit itemEdited(itemId);
    return true;
}
ClipboardItem ClipboardBoardSession::currentItemForEditUndo() const {
    if (!itemEditUndo_) return {};
    const ItemEditUndo &undo = *itemEditUndo_;
    const QString itemId = undo.original.getName();
    const int row = model_->rowForName(itemId);
    const ClipboardItem *item = model_->itemPtrAt(row);
    // Row indexes can still be rebuilding while rowsRemoved is being emitted.
    if (item && item->getName() == itemId) {
        ClipboardItem visible = *item;
        if (!matchesEditedMime(visible, undo.editedFingerprint, undo.editedMimeRevision)) return {};
    }
    ClipboardItem current = service_->loadItemLight(service_->filePathForName(itemId));
    if (current.getName() != itemId
        || !matchesEditedMime(current, undo.editedFingerprint, undo.editedMimeRevision)) return {};
    return current;
}
void ClipboardBoardSession::invalidateItemEditUndoIfChanged() {
    if (!itemEditUndo_ || itemEditSaveInProgress_) return;
    if (!currentItemForEditUndo().getName().isEmpty()) return;
    itemEditUndo_.reset();
    emit itemEditUndoChanged();
}
bool ClipboardBoardSession::canUndoItemEdit(const QString &itemId) const {
    return !itemEditSaveInProgress_ && itemEditUndo_ && itemEditUndo_->original.getName() == itemId
        && !currentItemForEditUndo().getName().isEmpty();
}
bool ClipboardBoardSession::undoItemEdit(const QString &itemId, QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (itemEditSaveInProgress_ || !itemEditUndo_ || itemEditUndo_->original.getName() != itemId) {
        if (errorMessage) *errorMessage = tr("There is no recent edit to undo for this item.");
        return false;
    }
    const ClipboardItem current = currentItemForEditUndo();
    if (current.getName().isEmpty()) {
        itemEditUndo_.reset();
        emit itemEditUndoChanged();
        if (errorMessage) *errorMessage = tr("The item was removed or its content changed. The edit cannot be undone.");
        return false;
    }
    ClipboardItem restored = itemEditUndo_->original;
    restored.setName(current.getName());
    restored.setIcon(current.getIcon());
    restored.setTime(current.getTime());
    restored.setAlias(current.getAlias());
    restored.setPinned(current.isPinned());
    restored.setSourceApp(current.getSourceApp());
    if (hasOtherMatchingContent(model_, service_, restored.fingerprint(), itemId)) {
        if (errorMessage) *errorMessage = tr("An item with matching content already exists.");
        return false;
    }
    restored = ThumbnailBuilder::prepareItemForDisplayAndSave(restored);
    {
        QScopedValueRollback<bool> saving(itemEditSaveInProgress_, true);
        if (!service_->saveItemChecked(restored, true, errorMessage)) return false;
        ClipboardItem saved = service_->loadItemLight(service_->filePathForItem(restored), true);
        if (saved.getName().isEmpty() || !LocalSaver::loadMimeSection(
                saved.sourceFilePath(), saved.mimeDataFileOffset(), saved, false, true)) saved = restored;
        const int row = model_->rowForName(itemId);
        if (row >= 0) model_->updateItem(row, saved, true);
        model_->setFavoriteByFingerprint(saved.fingerprint(), getCategory() == MPasteSettings::STAR_CATEGORY_NAME
            || favorites_.contains(saved.fingerprint()));
        itemEditUndo_.reset();
    }
    emit itemEditUndoChanged();
    emit itemEdited(itemId);
    return true;
}
QString ClipboardBoardSession::combinedPlainTextForItems(const QStringList &itemIds) const {
    QSet<QString> remaining;
    for(const QString &itemId:itemIds) {
        if(itemId.isEmpty()) return {};
        remaining.insert(itemId);
    }
    if(remaining.size()<2) return {};

    QStringList textParts;
    textParts.reserve(remaining.size());
    for(int row=0;row<model_->rowCount();++row) {
        const auto item=model_->itemAt(row);
        if(!remaining.contains(item.getName())) continue;
        const auto type=item.getContentType();
        if(type!=Text && type!=Link && type!=RichText) return {};
        textParts.append(item.getNormalizedText());
        remaining.remove(item.getName());
    }
    if(!remaining.isEmpty() || textParts.size()<2) return {};
    return textParts.join(QStringLiteral("\n\n"));
}
void ClipboardBoardSession::applyPending(const QString &name,const ClipboardItem &item) {
    const int row=model_->rowForName(name);
    if(row<0 || item.getName()!=name) return;
    auto updated=item; const auto current=model_->itemAt(row);
    const bool metadata=current.getAlias()!=updated.getAlias() || current.isPinned()!=updated.isPinned();
    updated.setAlias(current.getAlias()); updated.setPinned(current.isPinned());
    model_->updateItem(row,updated);
    if(metadata) ClipboardBoardActionService::persistItemMetadata(service_,model_,row,updated);
}
void ClipboardBoardSession::applyThumbnail(const QString &name,const QPixmap &thumbnail) {
    const int row=model_->rowForName(name); if(row<0 || thumbnail.isNull()) return;
    auto item=model_->itemAt(row); item.setThumbnail(thumbnail); model_->updateItem(row,item);
}
bool ClipboardBoardSession::addAndSaveItem(const ClipboardItem &source) {
    if(source.getName().isEmpty()) return false;
    if(model_->rowForMatchingItem(source)>=0 || model_->rowForFingerprint(source.fingerprint())>=0) {
        addOneItem(source); return false;
    }
    if(const auto *indexed=service_->indexedItemForFingerprint(source.fingerprint())) {
        if(QFileInfo::exists(indexed->filePath)) {
            const QString path=indexed->filePath,name=indexed->name;
            auto existing=service_->loadItemLight(path,true);
            if(existing.getName().isEmpty()) return false;
            appendLoaded(existing); moveItemByNameToFirst(name);
            if(presentation_.captured) presentation_.captured(name,false);
            return false;
        }
    }
    const bool added=addOneItem(source);
    if(added) service_->processPendingItemAsync(source,source.getName());
    return added;
}
bool ClipboardBoardSession::addOneItem(const ClipboardItem &source) {
    if(source.getName().isEmpty()) return false;
    int row=model_->rowForMatchingItem(source);
    if(row<0) row=model_->rowForFingerprint(source.fingerprint());
    if(row>=0) {
        const auto current=model_->itemAt(row);
        const bool richer=source.getContentType()==RichText && current.getContentType()==RichText
            && source.getNormalizedText().size()>current.getNormalizedText().size();
        const bool upgrade=current.getContentType()==Text && source.getContentType()!=Text;
        const bool missing=!current.hasThumbnail() && current.getNormalizedText().trimmed().isEmpty()
            && current.getContentType()!=Color;
        if(richer || upgrade || missing) {
            auto updated=source; updated.setName(current.getName());
            updated.setAlias(current.getAlias()); updated.setPinned(current.isPinned());
            model_->updateItem(row,updated); service_->processPendingItemAsync(updated,updated.getName());
        }
        if(row!=0 || (presentation_.onFirstPage && !presentation_.onFirstPage())) moveItemByNameToFirst(current.getName());
        if(presentation_.captured) presentation_.captured(current.getName(),false);
        return false;
    }
    int rowToInsert=0;
    while(rowToInsert<model_->rowCount() && model_->itemAt(rowToInsert).isPinned()) ++rowToInsert;
    model_->insertItem(rowToInsert,source,getCategory()==MPasteSettings::STAR_CATEGORY_NAME || favorites_.contains(source.fingerprint()));
    if(!presentation_.shouldNotifyAdded || presentation_.shouldNotifyAdded()) service_->notifyItemAdded();
    if(presentation_.captured) presentation_.captured(source.getName(),true);
    else { trimExpiredItems(); emit itemCountChanged(model_->rowCount()); }
    return true;
}
QStringList ClipboardBoardSession::trimExpiredItems() {
    return trimExpiredItemsChecked().removedPaths;
}
ClipboardBoardService::ExpiryTrimResult ClipboardBoardSession::trimExpiredItemsChecked() {
    if(retainAfterHistoryExpiry_) return {};
    const auto result=service_->trimExpiredItemsChecked(MPasteSettings::getInst()->historyRetentionCutoff());
    for(const auto &path:result.removedPaths) {
        const QString name=QFileInfo(path).completeBaseName();
        const int row=model_->rowForName(name);
        if(row>=0 && model_->itemAt(row).getName()==name) model_->removeItemAt(row);
    }
    if(!result.failedPaths.isEmpty() || !result.sidecarCleanupFailedPaths.isEmpty())
        qWarning() << "[history-expiry] failed=" << result.failedPaths.size()
                   << "sidecarCleanupFailed=" << result.sidecarCleanupFailedPaths.size();
    if(!result.deferredPaths.isEmpty())
        qInfo() << "[history-expiry] deferred=" << result.deferredPaths.size();
    return result;
}
void ClipboardBoardSession::loadFromSaveDirDeferred() {
    if(presentation_.load) { presentation_.load(); return; }
    service_->stopDeferredLoad(); model_->clear(); service_->startAsyncLoad(40,40);
}
void ClipboardBoardSession::syncFromDiskIncremental() {
    if(presentation_.sync) { presentation_.sync(); return; }
    const auto changes=service_->syncIndexIncremental();
    for(const auto &path:changes.removedPaths) {
        const int row=model_->rowForName(QFileInfo(path).completeBaseName());
        if(row>=0) model_->removeItemAt(row);
    }
    for(const auto &path:changes.addedPaths) {
        const auto item=service_->loadItemLight(path,true);
        if(item.getName().isEmpty() || model_->rowForName(item.getName())>=0) continue;
        int row=0;
        while(row<model_->rowCount() && model_->itemAt(row).isPinned()) ++row;
        if(!item.isPinned()) while(row<model_->rowCount() && model_->itemAt(row).getTime()>=item.getTime()) ++row;
        model_->insertItem(row,item,getCategory()==MPasteSettings::STAR_CATEGORY_NAME || favorites_.contains(item.fingerprint()));
    }
    emit itemCountChanged(model_->rowCount());
}
void ClipboardBoardSession::setFavoriteFingerprints(const QSet<QByteArray> &set) {
    favorites_=set;
    model_->setFavoriteFingerprints(set);
}
void ClipboardBoardSession::setItemFavorite(const ClipboardItem &item,bool favorite) {
    if(favorite) favorites_.insert(item.fingerprint()); else favorites_.remove(item.fingerprint());
    model_->setFavoriteByFingerprint(item.fingerprint(),favorite);
}
bool ClipboardBoardSession::removeItemByContent(const ClipboardItem &item, QString *errorMessage) {
    if(presentation_.remove) return presentation_.remove(item, errorMessage);
    const bool removed = ClipboardBoardActionService::removeItem(service_, model_, item, nullptr, errorMessage);
    if(removed) emit itemCountChanged(service_->totalItemCount());
    return removed;
}
void ClipboardBoardSession::syncAlias(const QByteArray &fp,const QString &alias) {
    if(presentation_.alias) { presentation_.alias(fp,alias); return; }
    const int row=model_->rowForFingerprint(fp); if(row<0) return;
    auto item=model_->itemAt(row); item.setAlias(alias);
    ClipboardBoardActionService::persistItemMetadata(service_,model_,row,item);
}
void ClipboardBoardSession::mergeDeferredMimeFormats(const QString &name,const QMap<QString,QByteArray> &formats) {
    if(name.isEmpty() || formats.isEmpty()) return;
    const int row=model_->rowForName(name);
    auto item=row>=0 ? model_->itemAt(row) : service_->loadItemLight(service_->filePathForName(name),false);
    if(item.getName().isEmpty()) return;
    item.ensureMimeDataLoaded();
    for(auto i=formats.cbegin();i!=formats.cend();++i) item.setMimeFormat(i.key(),i.value());
    item.reclassifyContentType();
    if(row>=0) model_->updateItem(row,item);
    service_->saveItemQuiet(item);
}
int ClipboardBoardSession::promoteItem(const QString &name) {
    const int row=model_->rowForName(name); if(row<0) return row;
    auto item=model_->itemAt(row);
    if(!item.isPinned()) {
        item.setTime(QDateTime::currentDateTime());
        const QString path=item.sourceFilePath().isEmpty() ? service_->filePathForName(name) : item.sourceFilePath();
        if(QFileInfo::exists(path)) { LocalSaver saver; saver.updateTimestamp(path,item.getTime(),name); }
        model_->updateItem(row,item); service_->updateIndexedItemTime(name,item.getTime());
    }
    service_->moveIndexedItemToFront(name);
    int target=0;
    if(!item.isPinned()) while(target<model_->rowCount() && model_->itemAt(target).isPinned()) ++target;
    if(target!=row && target<model_->rowCount()) model_->moveItemToRow(row,target);
    return target;
}
QStringList ClipboardBoardSession::itemNamesInOrder() const {
    QStringList names;
    names.reserve(model_->rowCount());
    for(int row=0;row<model_->rowCount();++row) names.append(model_->itemAt(row).getName());
    return names;
}
void ClipboardBoardSession::applyItemOrder(const QStringList &requestedOrder) {
    QStringList desiredOrder;
    desiredOrder.reserve(model_->rowCount());
    QSet<QString> included;
    for(const QString &name:requestedOrder) {
        if(name.isEmpty() || included.contains(name)) continue;
        if(model_->rowForName(name)<0) continue;
        desiredOrder.append(name);
        included.insert(name);
    }
    for(const QString &name:itemNamesInOrder()) {
        if(!included.contains(name)) {
            desiredOrder.append(name);
            included.insert(name);
        }
    }
    for(int targetRow=0;targetRow<desiredOrder.size();++targetRow) {
        const int currentRow=model_->rowForName(desiredOrder.at(targetRow));
        if(currentRow>=0 && currentRow!=targetRow) model_->moveItemToRow(currentRow,targetRow);
    }
}
void ClipboardBoardSession::moveItemByNameToFirst(const QString &name) {
    if(presentation_.move) presentation_.move(name); else promoteItem(name);
}
