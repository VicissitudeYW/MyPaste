// input: Stable color item identity, an exact MIME revision and the board persistence service.
// output: Guarded native/plain-text color edits with full-MIME one-step undo.
// pos: Shared board session color edit orchestration on the GUI thread.
// update: Keep app/README.md in sync.
#include "ClipboardBoardSession.h"
#include "data/LocalSaver.h"

#include <QMimeData>

bool ClipboardBoardSession::readColorForEdit(ClipboardItem &item, QColor *color,
                                            bool *nativeColor, QString *errorMessage) const {
    if (!item.isMimeDataLoaded() && !LocalSaver::loadMimeSection(
            item.sourceFilePath(), item.mimeDataFileOffset(), item, false, true)) {
        *errorMessage = tr("Unable to read the original item.");
        return false;
    }
    const QMimeData *mime = item.getMimeData();
    if (!mime || mime->formats().isEmpty()) {
        *errorMessage = tr("Unable to read the original item.");
        return false;
    }
    *color = QColor();
    *nativeColor = mime->hasColor();
    if (*nativeColor) {
        *color = qvariant_cast<QColor>(mime->colorData());
    } else {
        QString text;
        if (readOriginalPlainTextForEdit(item, &text))
            *color = ContentClassifier::hexColorFromText(text);
    }
    if (!color->isValid()) {
        *errorMessage = *nativeColor ? tr("The color value is invalid.")
            : tr("Only native colors or standalone six-digit HEX text can be edited.");
        return false;
    }
    return true;
}

QVariantMap ClipboardBoardSession::itemColorEditDetails(const QString &itemId) const {
    QVariantMap details{{QStringLiteral("canEditColor"), false},
                        {QStringLiteral("rgbHex"), QString()},
                        {QStringLiteral("alpha"), 255},
                        {QStringLiteral("nativeColor"), false},
                        {QStringLiteral("editRevision"), QString()},
                        {QStringLiteral("error"), QString()}};
    ClipboardItem visible = resolve(itemId);
    if (visible.getName().isEmpty()) {
        details[QStringLiteral("error")] = tr("The item is no longer available.");
        return details;
    }
    if (itemEditSaveInProgress_ || service_->isItemSavePending(itemId)) {
        details[QStringLiteral("error")] = tr("The item is still being saved. Please try again.");
        return details;
    }
    ClipboardItem current = service_->loadItemLight(service_->filePathForName(itemId), true);
    QColor color;
    bool nativeColor = false;
    QString error;
    if (current.getName() != itemId || !readColorForEdit(current, &color, &nativeColor, &error)) {
        details[QStringLiteral("error")] = error.isEmpty() ? tr("Unable to read the original item.") : error;
        return details;
    }
    const QByteArray revision = itemMimeRevisionForEdit(current);
    if (revision.size() != 32 || !matchesItemSourceForEdit(visible, current, revision)) {
        details[QStringLiteral("error")] = tr("The item changed. Reopen the editor to load its current content.");
        return details;
    }
    details[QStringLiteral("canEditColor")] = true;
    details[QStringLiteral("rgbHex")] = color.name(QColor::HexRgb).toUpper();
    details[QStringLiteral("alpha")] = color.alpha();
    details[QStringLiteral("nativeColor")] = nativeColor;
    details[QStringLiteral("editRevision")] = QString::fromLatin1(revision.toHex());
    return details;
}

bool ClipboardBoardSession::updateItemColor(const QString &itemId, const QColor &color,
                                           const QByteArray &expectedRevision, QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (itemEditSaveInProgress_ || service_->isItemSavePending(itemId)) {
        if (errorMessage) *errorMessage = tr("The item is still being saved. Please try again.");
        return false;
    }
    ClipboardItem visible = resolve(itemId);
    if (visible.getName().isEmpty()) {
        if (errorMessage) *errorMessage = tr("The item is no longer available.");
        return false;
    }
    if (!color.isValid()) {
        if (errorMessage) *errorMessage = tr("The color value is invalid.");
        return false;
    }
    ClipboardItem current = service_->loadItemLight(service_->filePathForName(itemId), true);
    QColor originalColor;
    bool nativeColor = false;
    QString readError;
    if (current.getName() != itemId
        || !readColorForEdit(current, &originalColor, &nativeColor, &readError)) {
        if (errorMessage) *errorMessage = readError.isEmpty() ? tr("Unable to read the original item.") : readError;
        return false;
    }
    const QByteArray revision = itemMimeRevisionForEdit(current);
    if (expectedRevision.size() != 32 || revision != expectedRevision
        || !matchesItemSourceForEdit(visible, current, revision)) {
        if (errorMessage) *errorMessage = tr("The item changed. Reopen the editor to load its current content.");
        return false;
    }
    if (!nativeColor && color.alpha() != 255) {
        if (errorMessage) *errorMessage = tr("Plain-text colors must be fully opaque.");
        return false;
    }
    // The editor exposes 8-bit RGBA. Keep every original byte and the prior undo
    // when those visible components match, including higher-precision QColor data.
    if (originalColor.rgba() == color.rgba()) return true;

    const QColor editedColor(color.red(), color.green(), color.blue(), color.alpha());
    QMimeData mime;
    if (nativeColor) mime.setColorData(editedColor);
    mime.setText(editedColor.name(nativeColor && editedColor.alpha() != 255
        ? QColor::HexArgb : QColor::HexRgb).toUpper());
    ClipboardItem edited(current.getIcon(), &mime);
    edited.setName(current.getName());
    edited.setTime(current.getTime());
    edited.setAlias(current.getAlias());
    edited.setPinned(current.isPinned());
    edited.setSourceApp(current.getSourceApp());
    edited.setTitle(current.getTitle());
    edited.setUrl(current.getUrl());
    edited.setFavicon(current.getFavicon());
    if (hasOtherMatchingItemForEdit(edited.fingerprint(), itemId)) {
        if (errorMessage) *errorMessage = tr("An item with matching content already exists.");
        return false;
    }
    return commitItemEdit(current, edited, errorMessage);
}
