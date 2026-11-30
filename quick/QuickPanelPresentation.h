// input: Qt logical work area and installed font-family names.
// output: Bounded bottom-panel geometry and an installed UI family.
// pos: Pure presentation policy, independent of clipboard commands.
// update: Keep quick/README.md in sync.
#pragma once
#include <QRect>
#include <QStringList>

namespace QuickPanelPresentation {
QRect bottomPanelGeometry(const QRect &available, int preferredHeight = 360);
QString chooseQuickUiFontFamily(const QStringList &available, const QString &fallback);
}
