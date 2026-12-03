// input: Stable IDs from Quick card and Paste Stack drag gestures.
// output: Native copy drags carrying item export MIME and stack consumption on accepted drops.
// pos: Quick panel integration with platform drag and drop.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QDrag>
#include <QGuiApplication>
#include <QMimeData>
#include <utility>

#include "utils/ClipboardExportService.h"
#include "utils/RuntimeProfile.h"

bool QuickPanelHost::nativeItemDragEnabled() const {
    return RuntimeProfile::desktopIntegrationEnabled()
        && QGuiApplication::platformName() != QStringLiteral("offscreen");
}

std::unique_ptr<QMimeData> QuickPanelHost::nativeItemDragMimeData(
    const QString &boardId, const QString &itemId) const {
    if (!application_ || !boardIds().contains(boardId)) return {};
    const auto item = application_->resolveItem(boardId, itemId);
    return std::unique_ptr<QMimeData>(ClipboardExportService::buildMimeData(item));
}

bool QuickPanelHost::startNativeItemDrag(const QString &boardId, const QString &itemId) {
    if (!canStartNativeDrag()) return false;

    return executeNativeCopyDrag(window_, nativeItemDragMimeData(boardId, itemId)) == Qt::CopyAction;
}

bool QuickPanelHost::startNativePasteStackEntryDrag(const QString &entryId, QQuickItem *handle) {
    if (!canStartNativeDrag() || !application_ || !handle || handle->window() != window_
        || !(QGuiApplication::mouseButtons() & Qt::LeftButton)) return false;

    const QPointer<ClipboardApplication> application(application_);
    const QString draggedEntryId(entryId);
    auto mime = application->beginPasteStackEntryDrag(draggedEntryId);
    if (!mime) return false;

    const QPointer<QuickPanelHost> host(this);
    handle->ungrabMouse();
    // The application outlives the popup and its delegates during the native drag.
    const auto action = host && host->canStartNativeDrag()
        ? host->executeNativeCopyDrag(QGuiApplication::instance(), std::move(mime))
        : Qt::IgnoreAction;
    return application && application->finishPasteStackEntryDrag(draggedEntryId, action);
}

bool QuickPanelHost::canStartNativeDrag() const {
    return nativeItemDragEnabled() && !nativeDragInProgress_ && window_ && window_->isVisible();
}

Qt::DropAction QuickPanelHost::executeNativeCopyDrag(QObject *source, std::unique_ptr<QMimeData> mime) {
    if (!mime) return Qt::IgnoreAction;

    const QPointer<QuickPanelHost> host(this);
    auto *drag = new QDrag(source);
    drag->setMimeData(mime.release());
    nativeDragInProgress_ = true;
    // Qt owns the drag during the platform operation, which can dispatch events.
    const Qt::DropAction action = drag->exec(Qt::CopyAction, Qt::CopyAction);
    if (host) host->nativeDragInProgress_ = false;
    return action;
}
