// input: A captured application icon or the local Windows Notepad executable.
// output: Displayable card icons; never changes the clipboard item's source.
// pos: Quick presentation only. Keep quick/README.md in sync.
#pragma once

#include <QImage>
#include <QString>

namespace QuickCardIcons {
QImage visibleImage(QImage icon);
QString notepadIconUrl();
}
