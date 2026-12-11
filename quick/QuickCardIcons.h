// input: A captured application icon or the local Windows Notepad executable.
// output: Displayable card icons and a cached accent-color candidate; never changes the clipboard item's source.
// pos: Quick presentation only. Keep quick/README.md in sync.
#pragma once

#include <QColor>
#include <QImage>
#include <QString>

namespace QuickCardIcons {
void prepareHistoricalIconVariants();
QImage visibleImage(QImage icon);
QColor accentColor(QImage icon);
QString notepadIconUrl();
QColor notepadIconAccentColor();
}
