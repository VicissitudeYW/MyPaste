// input: Stable IDs from Quick card and Paste Stack drag gestures.
// output: Native copy drags carrying image PNG file URLs and item MIME, with stack consumption on accepted drops.
// pos: Quick panel integration with platform drag and drop.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QDrag>
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QMimeData>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <QUrl>
#include <utility>

#include "utils/ClipboardExportService.h"
#include "utils/RuntimeProfile.h"

namespace {
QString dragExportRoot() {
    if (RuntimeProfile::isTest()) return QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("drag-exports"));
    return QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
        .filePath(QStringLiteral("MyPaste/drag-exports"));
}

QString exportedImagePath(const QDir &directory) {
    return directory.filePath(QStringLiteral("MyPaste-") + directory.dirName().mid(4, 12) + QStringLiteral(".png"));
}

void removeDragExport(const QFileInfo &directory) {
    if (!directory.isDir() || directory.isSymLink() || directory.isJunction()
        || directory.absolutePath() != QDir(dragExportRoot()).absolutePath()
        || !directory.fileName().startsWith(QStringLiteral("png-")) || QUuid(directory.fileName().mid(4)).isNull()) return;
    const QDir folder(directory.absoluteFilePath());
    QFile marker(folder.filePath(QStringLiteral(".mypaste-drag-export")));
    const QString image = exportedImagePath(folder);
    if (QFileInfo(marker).isSymLink() || QFileInfo(image).isSymLink() || !marker.open(QIODevice::ReadOnly)
        || marker.read(128) != directory.fileName().toUtf8()) return;
    marker.close();
    if (QFileInfo::exists(image) && !QFile::remove(image)) return;
    marker.remove();
    QDir().rmdir(directory.absoluteFilePath());
}

struct DragExport {
    QFileInfo directory;
    bool accepted = false;
    ~DragExport() { if (!accepted) removeDragExport(directory); }
};

void pruneDragExports() {
    const QDir root(dragExportRoot());
    if (!root.exists() || QFileInfo(root.path()).isSymLink() || QFileInfo(root.path()).isJunction()) return;
    const auto directories = root.entryInfoList(QStringList{QStringLiteral("png-*")}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &directory : directories) {
        if (directory.lastModified().secsTo(QDateTime::currentDateTimeUtc()) >= 86400) removeDragExport(directory);
    }
}

bool addPngFileUrl(QMimeData *mime, const QImage &image) {
    if (!mime || image.isNull()) return false;
    QDir root;
    if (!root.mkpath(dragExportRoot()) || QFileInfo(dragExportRoot()).isSymLink()
        || QFileInfo(dragExportRoot()).isJunction()) return false;
    const QString directoryName = QStringLiteral("png-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString directory = QDir(dragExportRoot()).filePath(directoryName);
    if (!QDir().mkdir(directory)) return false;
    const QString marker = QDir(directory).filePath(QStringLiteral(".mypaste-drag-export"));
    QFile markerFile(marker);
    if (!markerFile.open(QIODevice::WriteOnly | QIODevice::NewOnly)
        || markerFile.write(directoryName.toUtf8()) != directoryName.size() || !markerFile.flush()) {
        markerFile.close();
        QFile::remove(marker);
        QDir().rmdir(directory);
        return false;
    }
    markerFile.close();
    const QString imagePath = exportedImagePath(QDir(directory));
    if (!image.save(imagePath, "PNG")) {
        QFile::remove(imagePath);
        QFile::remove(marker);
        QDir().rmdir(directory);
        return false;
    }
    mime->setUrls({QUrl::fromLocalFile(imagePath)});
    auto temporary = std::make_shared<DragExport>();
    temporary->directory = QFileInfo(directory);
    mime->setProperty("mypasteExport", QVariant::fromValue(temporary));
    return true;
}

bool addPngFileUrl(QMimeData *mime) {
    if (!mime || !mime->hasImage()) return false;
    const QVariant value = mime->imageData();
    QImage image;
    if (value.metaType().id() == QMetaType::QImage) image = qvariant_cast<QImage>(value);
    else if (value.metaType().id() == QMetaType::QPixmap) image = qvariant_cast<QPixmap>(value).toImage();
    return addPngFileUrl(mime, image);
}
}

void QuickPanelHost::scheduleDragExportCleanup() {
    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &pruneDragExports);
    timer->start(3600000);
    QTimer::singleShot(0, this, &pruneDragExports);
}

bool QuickPanelHost::nativeItemDragEnabled() const {
    return RuntimeProfile::desktopIntegrationEnabled()
        && QGuiApplication::platformName() != QStringLiteral("offscreen");
}

std::unique_ptr<QMimeData> QuickPanelHost::nativeItemDragMimeData(
    const QString &boardId, const QString &itemId) const {
    if (!application_ || !boardIds().contains(boardId)) return {};
    const auto item = application_->resolveItem(boardId, itemId);
    std::unique_ptr<QMimeData> mime(ClipboardExportService::buildMimeData(item));
    if (item.getContentType() == Image && mime && !addPngFileUrl(mime.get())) return {};
    return mime;
}

bool QuickPanelHost::startNativeItemDrag(const QString &boardId, const QString &itemId) {
    if (!canStartNativeDrag()) return false;

    return executeNativeCopyDrag(window_, nativeItemDragMimeData(boardId, itemId)) == Qt::CopyAction;
}

bool QuickPanelHost::startNativePasteStackEntryDrag(const QString &entryId, QQuickItem *handle) {
    const QPointer<QQuickWindow> sourceWindow = handle ? handle->window() : nullptr;
    const bool supportedWindow = sourceWindow && sourceWindow->isVisible()
        && (sourceWindow == window_ || sourceWindow->objectName() == QStringLiteral("floatingPasteStack"));
    if (!nativeItemDragEnabled() || nativeDragInProgress_ || !application_ || !supportedWindow
        || !(QGuiApplication::mouseButtons() & Qt::LeftButton)) return false;

    const QPointer<ClipboardApplication> application(application_);
    const QString draggedEntryId(entryId);
    auto mime = application->beginPasteStackEntryDrag(draggedEntryId);
    if (!mime) return false;
    const auto item = application->pasteStack()->itemForEntryId(draggedEntryId);
    if (item.getContentType() == Image && !addPngFileUrl(mime.get())) {
        application->finishPasteStackEntryDrag(draggedEntryId, Qt::IgnoreAction);
        return false;
    }

    const QPointer<QuickPanelHost> host(this);
    handle->ungrabMouse();
    // The application outlives the popup and its delegates during the native drag.
    const auto action = host && sourceWindow && sourceWindow->isVisible() && !host->nativeDragInProgress_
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
    const auto temporary = mime->property("mypasteExport").value<std::shared_ptr<DragExport>>();
    auto *drag = new QDrag(source);
    drag->setMimeData(mime.release());
    nativeDragInProgress_ = true;
    // Qt owns the drag during the platform operation, which can dispatch events.
    const Qt::DropAction action = drag->exec(Qt::CopyAction, Qt::CopyAction);
    if (temporary) {
        temporary->accepted = action == Qt::CopyAction;
        if (!temporary->accepted) removeDragExport(temporary->directory);
    }
    if (host) host->nativeDragInProgress_ = false;
    return action;
}

bool QuickPanelHost::pasteImageAsFile(const QString &boardId, const QString &itemId) {
    if (!application_ || !window_ || !window_->isVisible() || !presentationVisible_ || linkActionPending_)
        return false;
    if (!activeBoard(boardId)) {
        setStatus(tr("看板已不可用"));
        return false;
    }
    const ClipboardItem item = application_->resolveItem(boardId, itemId);
    if (item.getName().isEmpty() || item.getContentType() != Image) {
        setStatus(tr("仅支持将图片条目作为文件粘贴"));
        return false;
    }
    std::unique_ptr<QMimeData> sourceMime(ClipboardExportService::buildMimeData(item));
    if (!sourceMime || !addPngFileUrl(sourceMime.get())) {
        setStatus(tr("无法导出图片文件"));
        return false;
    }
    const auto temporary = sourceMime->property("mypasteExport").value<std::shared_ptr<DragExport>>();
    if (temporary) temporary->accepted = true;

    const bool autoPaste = autoPasteEnabled();
    const WId target = autoPaste ? target_ : WId(0);
    if (autoPaste && !target) {
        if (temporary) removeDragExport(temporary->directory);
        setStatus(tr("未找到可粘贴的目标窗口，请重新唤起面板"));
        return false;
    }
    QMimeData fileMime;
    fileMime.setUrls(sourceMime->urls());
    invalidateLinkAction();
    application_->cancelPublication();
    const quint64 generation = linkActionGeneration_;
    linkActionPending_ = true;
    emit linkActionPendingChanged();
    application_->requestClipboard(ClipboardItem(QPixmap(), &fileMime), false, target, this,
        [this, generation, boardId, itemId, target, autoPaste] {
            if (generation != linkActionGeneration_ || !application_) return;
            invalidateLinkAction();
            setStatus({});
            const QScopedValueRollback<bool> publishing(publicationHide_, true);
            hidePanel();
            if (autoPaste) application_->pasteToTarget(target);
            if (auto *board = application_->board(boardId)) board->moveItemByNameToFirst(itemId);
        },
        [this, generation, temporary] {
            if (temporary) removeDragExport(temporary->directory);
            if (generation != linkActionGeneration_) return;
            invalidateLinkAction();
            setStatus(tr("图片文件粘贴已取消，请重试"));
        },
        [this, generation, temporary] {
            if (temporary) removeDragExport(temporary->directory);
            if (generation != linkActionGeneration_) return;
            invalidateLinkAction();
            setStatus(tr("剪贴板暂时不可用，请重试"));
        });
    return true;
}

bool QuickPanelHost::copyImageAsFile(const QString &boardId, const QString &itemId) {
    if (!application_ || !window_ || !window_->isVisible() || !presentationVisible_ || linkActionPending_)
        return false;
    if (!activeBoard(boardId)) {
        setStatus(tr("看板已不可用"));
        return false;
    }
    const ClipboardItem item = application_->resolveItem(boardId, itemId);
    if (item.getName().isEmpty() || item.getContentType() != Image) {
        setStatus(tr("仅支持将图片条目作为文件复制"));
        return false;
    }
    std::unique_ptr<QMimeData> sourceMime(ClipboardExportService::buildMimeData(item));
    if (!sourceMime || !addPngFileUrl(sourceMime.get())) {
        setStatus(tr("无法导出图片文件"));
        return false;
    }
    const auto temporary = sourceMime->property("mypasteExport").value<std::shared_ptr<DragExport>>();
    if (temporary) temporary->accepted = true;

    QMimeData fileMime;
    fileMime.setUrls(sourceMime->urls());
    invalidateLinkAction();
    application_->cancelPublication();
    const quint64 generation = linkActionGeneration_;
    linkActionPending_ = true;
    emit linkActionPendingChanged();
    application_->requestClipboard(ClipboardItem(QPixmap(), &fileMime), false, WId(0), this,
        [this, generation] {
            if (generation != linkActionGeneration_ || !application_) return;
            invalidateLinkAction();
            setStatus({});
        },
        [this, generation, temporary] {
            if (temporary) removeDragExport(temporary->directory);
            if (generation != linkActionGeneration_) return;
            invalidateLinkAction();
            setStatus(tr("图片文件复制已取消，请重试"));
        },
        [this, generation, temporary] {
            if (temporary) removeDragExport(temporary->directory);
            if (generation != linkActionGeneration_) return;
            invalidateLinkAction();
            setStatus(tr("剪贴板暂时不可用，请重试"));
        });
    return true;
}
