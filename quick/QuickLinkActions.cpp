// input: Source board/item identities, complete link MIME and fixed derived-text actions.
// output: Link preview actions, external opening and generation-guarded text publication with confirmed hide/paste.
// pos: Quick link actions using shared URL formatting and publication orchestration.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"

#include <QMimeData>
#include <QDesktopServices>
#include <QScopedValueRollback>
#include <QUrl>
#include <algorithm>

#include "utils/UrlTidy.h"

namespace {
struct LinkSource {
    QUrl url;
    QString title;
    QString error;
};

bool containsWhitespace(const QString &text) {
    return std::any_of(text.cbegin(), text.cend(), [](QChar character) { return character.isSpace(); });
}

LinkSource readLinkSource(ClipboardItem item) {
    LinkSource source;
    if (item.getName().isEmpty()) {
        source.error = QuickPanelHost::tr("条目已不可用，请重新选择");
        return source;
    }
    const QMimeData *mime = item.getMimeData();
    if (!mime || mime->formats().isEmpty()) {
        source.error = QuickPanelHost::tr("无法读取链接内容");
        return source;
    }
    const auto urls = item.getNormalizedUrls();
    if (urls.size() > 1) {
        source.error = QuickPanelHost::tr("该条目包含多个链接");
        return source;
    }
    if (urls.size() == 1) {
        source.url = urls.first();
    } else {
        const QString text = item.getNormalizedText().trimmed();
        const QString address = text.isEmpty() ? item.getUrl().trimmed() : text;
        if (!containsWhitespace(address)) source.url = QUrl(address, QUrl::StrictMode);
    }
    const QString scheme = source.url.scheme();
    if (!source.url.isValid() || source.url.host().isEmpty()
        || (scheme != QLatin1String("http") && scheme != QLatin1String("https"))
        || containsWhitespace(source.url.toString(QUrl::FullyEncoded))) {
        source.error = QuickPanelHost::tr("该条目没有有效的 HTTP(S) 链接");
        return source;
    }
    source.title = item.getTitle().simplified();
    return source;
}
}

QVariantMap QuickPanelHost::itemLinkActionDetails(const QString &boardId, const QString &itemId) const {
    QVariantMap details{{QStringLiteral("canCopyUrl"), false}, {QStringLiteral("canCopyClean"), false}, {QStringLiteral("canCopyMarkdown"), false},
                        {QStringLiteral("canCopyTitle"), false}, {QStringLiteral("canPasteMarkdown"), false},
                        {QStringLiteral("canOpenExternal"), false}};
    if (!activeBoard(boardId)) {
        details.insert(QStringLiteral("error"), tr("看板已不可用"));
        return details;
    }
    const auto source = readLinkSource(application_->resolveItem(boardId, itemId));
    if (!source.error.isEmpty()) {
        details.insert(QStringLiteral("error"), source.error);
        return details;
    }
    details.insert(QStringLiteral("canCopyClean"), true);
    details.insert(QStringLiteral("canCopyUrl"), true);
    details.insert(QStringLiteral("canCopyMarkdown"), true);
    details.insert(QStringLiteral("canCopyTitle"), !source.title.isEmpty());
    details.insert(QStringLiteral("canPasteMarkdown"), true);
    details.insert(QStringLiteral("canOpenExternal"), true);
    details.insert(QStringLiteral("url"), source.url.toString(QUrl::FullyEncoded));
    details.insert(QStringLiteral("domain"), source.url.host());
    details.insert(QStringLiteral("title"), source.title);
    details.insert(QStringLiteral("cleanUrl"), UrlTidy::withoutTracking(source.url).toString(QUrl::FullyEncoded));
    details.insert(QStringLiteral("markdown"), UrlTidy::markdown(source.url, source.title));
    return details;
}

bool QuickPanelHost::performItemLinkAction(const QString &boardId, const QString &itemId, const QString &action) {
    if (!application_ || !window_ || !window_->isVisible() || !presentationVisible_ || linkActionPending_)
        return false;
    setStatus({});
    if (action != QLatin1String("openExternal") && action != QLatin1String("copyUrl") && action != QLatin1String("copyClean") && action != QLatin1String("copyMarkdown")
        && action != QLatin1String("copyTitle") && action != QLatin1String("pasteMarkdown")) {
        setStatus(tr("不支持的链接操作"));
        return false;
    }
    if (!activeBoard(boardId)) {
        setStatus(tr("看板已不可用"));
        return false;
    }
    const auto source = readLinkSource(application_->resolveItem(boardId, itemId));
    if (!source.error.isEmpty()) {
        setStatus(source.error);
        return false;
    }
    if (action == QLatin1String("openExternal")) {
        if (QDesktopServices::openUrl(source.url)) return true;
        setStatus(tr("无法使用默认浏览器打开链接"));
        return false;
    }
    QString text;
    if (action == QLatin1String("copyUrl")) {
        text = source.url.toString(QUrl::FullyEncoded);
    } else if (action == QLatin1String("copyClean")) {
        text = UrlTidy::withoutTracking(source.url).toString(QUrl::FullyEncoded);
    } else if (action == QLatin1String("copyTitle")) {
        if (source.title.isEmpty()) {
            setStatus(tr("该链接没有标题"));
            return false;
        }
        text = source.title;
    } else {
        text = UrlTidy::markdown(source.url, source.title);
    }
    const bool pasteMarkdown = action == QLatin1String("pasteMarkdown");
    const bool autoPaste = pasteMarkdown && autoPasteEnabled();
    const WId target = autoPaste ? target_ : WId(0);
    if (autoPaste && !target) {
        setStatus(tr("未找到可粘贴的目标窗口，请重新唤起面板"));
        return false;
    }
    invalidateLinkAction();
    application_->cancelPublication();
    const quint64 generation = linkActionGeneration_;
    linkActionPending_ = true;
    emit linkActionPendingChanged();
    QMimeData mime;
    mime.setText(text);
    application_->requestClipboard(ClipboardItem(QPixmap(), &mime), true, target, this,
        [this, generation, boardId, itemId, target, pasteMarkdown, autoPaste] {
            if (generation != linkActionGeneration_ || !application_) return;
            invalidateLinkAction();
            setStatus({});
            const QScopedValueRollback<bool> publishing(publicationHide_, true);
            hidePanel();
            if (pasteMarkdown) {
                if (autoPaste) application_->pasteToTarget(target);
                if (auto *board = application_->board(boardId)) board->moveItemByNameToFirst(itemId);
            }
        },
        [this, generation] {
            if (generation != linkActionGeneration_) return;
            invalidateLinkAction();
            setStatus(tr("链接操作已取消，请重试"));
        },
        [this, generation] {
            if (generation != linkActionGeneration_) return;
            invalidateLinkAction();
            setStatus(tr("剪贴板暂时不可用，请重试"));
        });
    return true;
}

void QuickPanelHost::invalidateLinkAction() {
    ++linkActionGeneration_;
    if (!linkActionPending_) return;
    linkActionPending_ = false;
    emit linkActionPendingChanged();
}
