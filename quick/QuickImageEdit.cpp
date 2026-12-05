// input: Active board/item identity and a supported image operation name.
// output: Asynchronous image-transform acceptance, informational progress and source-board busy state.
// pos: Quick image-edit commands using the shared board session.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QHash>

#include "utils/ClipboardImageTransform.h"

bool QuickPanelHost::transformItemImage(const QString &boardId, const QString &itemId,
                                       const QString &operation) {
    auto *board = activeBoard(boardId);
    if (!board) {
        setStatus(tr("看板已不可用"));
        return false;
    }
    static const QHash<QString, ClipboardImageTransformOperation> operations{
        {QStringLiteral("rotateClockwise"), ClipboardImageTransformOperation::RotateClockwise},
        {QStringLiteral("rotateCounterclockwise"), ClipboardImageTransformOperation::RotateCounterclockwise},
        {QStringLiteral("flipHorizontal"), ClipboardImageTransformOperation::FlipHorizontal},
        {QStringLiteral("flipVertical"), ClipboardImageTransformOperation::FlipVertical}
    };
    const auto selectedOperation = operations.constFind(operation);
    if (selectedOperation == operations.cend()) {
        setStatus(tr("不支持此图片操作"));
        return false;
    }
    QString error;
    const bool accepted = board->requestItemImageTransform(itemId, selectedOperation.value(), &error);
    if (!accepted) {
        setStatus(error.isEmpty() ? tr("无法处理图片，请重试") : error);
        return false;
    }
    setStatus(tr("正在处理图片…"), StatusTone::Info);
    return true;
}

bool QuickPanelHost::boardItemImageTransformBusy(const QString &boardId) const {
    const auto *board = activeBoard(boardId);
    return board && board->imageTransformBusy();
}
