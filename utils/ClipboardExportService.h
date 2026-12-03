// input: Depends on ClipboardItem data and Qt mime primitives.
// output: Builds original export MIME and ordered all-text or local-file combinations.
// pos: utils layer clipboard export helper.
#ifndef MPASTE_CLIPBOARD_EXPORT_SERVICE_H
#define MPASTE_CLIPBOARD_EXPORT_SERVICE_H

#include <QList>

class QMimeData;
class ClipboardItem;

namespace ClipboardExportService {

QMimeData *buildMimeData(const ClipboardItem &item);
// Takes distinct items in display order. Unsupported or incomplete selections fail as a whole.
QMimeData *buildCombinedMimeData(const QList<ClipboardItem> &items);

} // namespace ClipboardExportService

#endif // MPASTE_CLIPBOARD_EXPORT_SERVICE_H
