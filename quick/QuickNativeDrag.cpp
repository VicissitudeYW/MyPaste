// input: Stable board and item IDs from the Quick card drag gesture.
// output: A native copy drag carrying a snapshot of the item's export MIME.
// pos: Quick panel integration with platform drag and drop.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QDrag>
#include <QGuiApplication>
#include <QMimeData>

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
    if (!nativeItemDragEnabled() || nativeDragInProgress_ || !window_ || !window_->isVisible())
        return false;

    auto mime = nativeItemDragMimeData(boardId, itemId);
    if (!mime) return false;

    const QPointer<QuickPanelHost> host(this);
    auto *drag = new QDrag(window_);
    drag->setMimeData(mime.release());
    nativeDragInProgress_ = true;
    // Qt owns the drag during the platform operation, which can dispatch events.
    const Qt::DropAction action = drag->exec(Qt::CopyAction, Qt::CopyAction);
    if (host) host->nativeDragInProgress_ = false;
    return action == Qt::CopyAction;
}
