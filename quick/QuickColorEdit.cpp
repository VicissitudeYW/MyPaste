// input: Source board/item identity, RGB/alpha drafts and the original MIME version.
// output: Capability-checked color details and guarded shared-session color saves.
// pos: Quick color editing commands for text and native color items.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QColor>
#include <QRegularExpression>
#include <cmath>

QVariantMap QuickPanelHost::itemColorEditorData(const QString &boardId, const QString &itemId) {
    const auto *board = activeBoard(boardId);
    const auto details = board ? board->itemColorEditDetails(itemId) : QVariantMap{};
    setStatus(details.isEmpty() ? tr("条目已不可用") : details.value("error").toString());
    return details;
}

bool QuickPanelHost::editItemColor(const QString &boardId, const QString &itemId,
                                  const QString &rgbHex, double alpha,
                                  const QString &expectedRevision) {
    static const QRegularExpression rgbPattern(QStringLiteral("^#?[0-9A-Fa-f]{6}$"));
    const QString rgb = rgbHex.trimmed();
    if (!rgbPattern.match(rgb).hasMatch()) {
        setStatus(tr("请输入六位 HEX 色值"));
        return false;
    }
    if (!std::isfinite(alpha) || alpha < 0 || alpha > 255 || std::floor(alpha) != alpha) {
        setStatus(tr("Alpha 必须为 0 到 255 的整数"));
        return false;
    }
    const QByteArray revisionHex = expectedRevision.toLatin1();
    const QByteArray revision = QByteArray::fromHex(revisionHex);
    if (revision.size() != 32 || revision.toHex() != revisionHex.toLower()) {
        setStatus(tr("编辑内容版本无效，请重新打开编辑器"));
        return false;
    }
    QColor color(rgb.startsWith(QLatin1Char('#')) ? rgb : QLatin1Char('#') + rgb);
    color.setAlpha(static_cast<int>(alpha));
    auto *board = activeBoard(boardId);
    QString error;
    const bool saved = board && board->updateItemColor(itemId, color, revision, &error);
    setStatus(board ? error : tr("看板已不可用"));
    return saved;
}
