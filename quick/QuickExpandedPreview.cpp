// input: Stable item identity and the Quick board's safe display data.
// output: Expanded preview state that follows model updates while open.
// pos: Quick host commands for the same-window preview.
// update: Keep quick/README.md in sync.
#include "QuickPanelHost.h"

QVariantMap QuickPanelHost::expandedPreview() const {
    if (!expandedPreviewModel_) return {};
    return expandedPreviewModel_->expandedPreview(expandedPreviewId_);
}

bool QuickPanelHost::openExpandedPreview(const QString &itemId) {
    return openBoardExpandedPreview(selectedBoard_, itemId);
}

bool QuickPanelHost::openBoardExpandedPreview(const QString &boardId, const QString &itemId) {
    auto *model = models_.value(boardId);
    if (!model || model->expandedPreview(itemId).isEmpty()) return false;
    clearExpandedPreview();
    expandedPreviewModel_ = model;
    expandedPreviewId_ = itemId;
    model->ensurePreview(itemId);

    const auto update = [this] { emit expandedPreviewChanged(); };
    expandedPreviewConnections_ = {
        connect(model, &QAbstractItemModel::dataChanged, this, update),
        connect(model, &QAbstractItemModel::rowsRemoved, this, update),
        connect(model, &QAbstractItemModel::modelReset, this, update),
        connect(this, &QuickPanelHost::boardChanged, this, &QuickPanelHost::clearExpandedPreview)
    };
    emit expandedPreviewChanged();
    return true;
}

void QuickPanelHost::clearExpandedPreview() {
    if (expandedPreviewId_.isEmpty()) return;
    for (const auto &connection : expandedPreviewConnections_) disconnect(connection);
    expandedPreviewConnections_.clear();
    expandedPreviewModel_.clear();
    expandedPreviewId_.clear();
    emit expandedPreviewChanged();
}
