// input: Synthetic clipboard items and the shared MIME combination/export helpers.
// output: Ordered local-file, deduplication, text compatibility and all-or-nothing MIME checks.
// pos: Independent P08b contract helper without clipboard access or native input.
// update: Keep tests/windows/README.md and utils/README.md in sync.
#ifndef MPASTE_MULTI_PASTE_CONTRACT_H
#define MPASTE_MULTI_PASTE_CONTRACT_H

#include <QDir>
#include <QDebug>
#include <QImage>
#include <QMimeData>
#include <QUrl>
#include <memory>
#include "data/ClipboardItem.h"
#include "utils/ClipboardExportService.h"

inline bool runMultiPasteContract() {
    bool passed = true;
    const auto check = [&passed](const char *name, bool condition) {
        qInfo() << "[multi-paste-contract]" << name << (condition ? "PASS" : "FAIL");
        passed = passed && condition;
    };
    const auto fromMime = [](const QString &name, const QMimeData &mime) {
        ClipboardItem item(QPixmap(), &mime);
        item.setName(name);
        return item;
    };
    const QDir root(QDir::tempPath());
    const QUrl first = QUrl::fromLocalFile(root.absoluteFilePath(QStringLiteral("P08b/中文 first.txt")));
    const QUrl second = QUrl::fromLocalFile(root.absoluteFilePath(QStringLiteral("P08b/second.txt")));
    const QUrl third = QUrl::fromLocalFile(root.absoluteFilePath(QStringLiteral("P08b/third folder")));
    QMimeData firstFiles;
    firstFiles.setUrls({first, second});
    QMimeData secondFiles;
    secondFiles.setUrls({second, third, first});
    const ClipboardItem fileA = fromMime(QStringLiteral("files-a"), firstFiles);
    const ClipboardItem fileB = fromMime(QStringLiteral("files-b"), secondFiles);
    const std::unique_ptr<QMimeData> files(ClipboardExportService::buildCombinedMimeData({fileA, fileB}));
    check("file-order-and-first-occurrence-deduplication", files
        && files->urls() == QList<QUrl>{first, second, third}
        && files->hasFormat(QStringLiteral("text/uri-list")));
    if (files) {
        const ClipboardItem combined = fromMime(QStringLiteral("combined"), *files);
        const std::unique_ptr<QMimeData> exported(ClipboardExportService::buildMimeData(combined));
        check("combined-files-survive-normal-export", combined.getContentType() == File
            && exported && exported->urls() == QList<QUrl>{first, second, third});
    }
    const std::unique_ptr<QMimeData> reversed(ClipboardExportService::buildCombinedMimeData({fileB, fileA}));
    check("provided-display-order-is-preserved", reversed
        && reversed->urls() == QList<QUrl>{second, third, first});

    QMimeData textMime;
    textMime.setText(QStringLiteral("plain first"));
    QMimeData richMime;
    richMime.setHtml(QStringLiteral("<b>rich second</b>"));
    QMimeData linkMime;
    linkMime.setUrls({QUrl(QStringLiteral("https://example.com/third"))});
    const ClipboardItem text = fromMime(QStringLiteral("text"), textMime);
    const ClipboardItem rich = fromMime(QStringLiteral("rich"), richMime);
    const ClipboardItem link = fromMime(QStringLiteral("link"), linkMime);
    const std::unique_ptr<QMimeData> combinedText(
        ClipboardExportService::buildCombinedMimeData({text, rich, link}));
    check("text-rich-and-link-remain-plain-text", combinedText
        && combinedText->text() == QStringLiteral("plain first\n\nrich second\n\nhttps://example.com/third")
        && !combinedText->hasUrls() && !combinedText->hasHtml());

    QImage image(2, 2, QImage::Format_ARGB32);
    image.fill(Qt::red);
    QMimeData imageMime;
    imageMime.setImageData(image);
    const ClipboardItem picture = fromMime(QStringLiteral("image"), imageMime);
    for (const auto &mixed : {QList<ClipboardItem>{text, fileA}, {text, picture},
                              {fileA, picture}, {picture, text}, {fileA, link}}) {
        const std::unique_ptr<QMimeData> rejected(ClipboardExportService::buildCombinedMimeData(mixed));
        check("heterogeneous-selection-rejected-as-a-whole", !rejected);
    }
    QMimeData relativeMime;
    relativeMime.setUrls({QUrl(QStringLiteral("file:relative.txt"))});
    const ClipboardItem relative = fromMime(QStringLiteral("relative"), relativeMime);
    const std::unique_ptr<QMimeData> rejectedRelative(
        ClipboardExportService::buildCombinedMimeData({fileA, relative}));
    const std::unique_ptr<QMimeData> rejectedMissing(
        ClipboardExportService::buildCombinedMimeData({fileA, ClipboardItem()}));
    const std::unique_ptr<QMimeData> rejectedSingle(
        ClipboardExportService::buildCombinedMimeData({fileA}));
    check("relative-missing-and-single-selections-rejected", !rejectedRelative && !rejectedMissing && !rejectedSingle);
    return passed;
}

#endif
