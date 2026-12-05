// input: Active board/item identity and an explicit user-selected export path.
// output: Shared text, HTML and original-image exports with typed success and failure feedback.
// pos: Quick file-save presentation, using the shared board action service.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QApplication>
#include <QFileDialog>
#include <QPointer>
#include <QQuickWindow>
#include <QScopeGuard>

#include "widget/ClipboardBoardActionService.h"

bool QuickPanelHost::exportBoardItemToFile(const QString &boardId, const QString &itemId,
                                         const QString &filePath) {
    auto *session = activeBoard(boardId);
    const ClipboardItem item = session ? session->resolve(itemId) : ClipboardItem();
    if (item.getName().isEmpty()) {
        setStatus(tr("条目已不存在，无法保存"));
        return false;
    }
    if (!ClipboardBoardActionService::supportsSaveToFile(item.getContentType())) {
        setStatus(tr("此条目类型暂不支持保存到文件"));
        return false;
    }
    if (filePath.isEmpty()) return false;
    QString error;
    if (!ClipboardBoardActionService::exportItemToFile(item, filePath, &error)) {
        setStatus(tr("保存失败，请检查目标文件和写入权限"));
        return false;
    }
    setStatus(tr("文件已保存"), StatusTone::Success);
    return true;
}

bool QuickPanelHost::saveBoardItemToFile(const QString &boardId, const QString &itemId) {
    if (!window_ || !window_->isVisible() || qApp->property("mpasteFileDialogOpen").toBool())
        return false;
    auto *session = activeBoard(boardId);
    const ClipboardItem source = session ? session->resolve(itemId) : ClipboardItem();
    if (source.getName().isEmpty()
        || !ClipboardBoardActionService::supportsSaveToFile(source.getContentType())) {
        setStatus(tr("此条目无法保存到文件"));
        return false;
    }
    const ContentType type = source.getContentType();
    const QString suffix = ClipboardBoardActionService::defaultExportSuffix(type);
    const QPointer<QuickPanelHost> owner(this);
    qApp->setProperty("mpasteFileDialogOpen", true);
    const auto restorePanel = qScopeGuard([owner] {
        qApp->setProperty("mpasteFileDialogOpen", false);
        if (owner && owner->window_ && owner->window_->isVisible())
            owner->window_->requestActivate();
    });
    QFileDialog dialog(nullptr, tr("保存到文件"),
        ClipboardBoardActionService::suggestedExportPath(source, suffix),
        ClipboardBoardActionService::exportNameFilters(type));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDefaultSuffix(suffix.mid(1));
    dialog.setWindowModality(Qt::WindowModal);
    dialog.winId();
    if (dialog.windowHandle()) dialog.windowHandle()->setTransientParent(window_);
    if (type == Image) {
        connect(&dialog, &QFileDialog::filterSelected, &dialog, [&dialog](const QString &filter) {
            dialog.setDefaultSuffix(
                ClipboardBoardActionService::defaultImageSuffixForFilter(filter).mid(1));
        });
    }
    if (dialog.exec() != QDialog::Accepted || !owner) return false;
    session = activeBoard(boardId);
    const ClipboardItem current = session ? session->resolve(itemId) : ClipboardItem();
    if (current.getName().isEmpty() || current.fingerprint() != source.fingerprint()) {
        setStatus(tr("条目已改变，请重新选择后保存"));
        return false;
    }
    return exportBoardItemToFile(boardId, itemId, dialog.selectedFiles().value(0));
}
