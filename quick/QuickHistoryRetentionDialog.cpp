#include "QuickPanelHost.h"
#include "app/ClipboardApplication.h"
#include "widget/AuroraChrome.h"
#include "widget/HistoryRetentionSettingsWidget.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QQuickWindow>
#include <QScreen>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {
class RetentionDialog final : public QDialog {
public:
    RetentionDialog(QuickPanelHost *host, QObject *tokens, const QString &title)
        : QDialog(nullptr, Qt::Dialog | Qt::FramelessWindowHint), tokens_(tokens) {
        setObjectName(QStringLiteral("historyRetentionDialog"));
        setWindowTitle(title);
        setAttribute(Qt::WA_DeleteOnClose);
        setAttribute(Qt::WA_TranslucentBackground);
        QFont body = font();
        body.setFamily(host->uiFontFamily());
        body.setPixelSize(tokens_->property("bodySize").toInt());
        setFont(body);

        auto *layout = new QVBoxLayout(this);
        const int padding = tokens_->property("formRelaxedPadding").toInt();
        layout->setContentsMargins(padding, padding, padding, padding);
        layout->setSpacing(12);
        auto *header = new QHBoxLayout;
        title_ = new QLabel(title, this);
        title_->setObjectName(QStringLiteral("historyRetentionTitle"));
        title_->setAttribute(Qt::WA_TransparentForMouseEvents);
        title_->setWordWrap(true);
        QFont heading = body;
        heading.setPixelSize(tokens_->property("brandSize").toInt());
        heading.setWeight(QFont::DemiBold);
        title_->setFont(heading);
        auto *closeButton = new AuroraChrome::CloseButton(this,
            QCoreApplication::translate("QPlatformTheme", "Close"));
        closeButton->setFixedSize(32, 32);
        closeButton->setFocusPolicy(Qt::StrongFocus);
        connect(closeButton, &QToolButton::clicked, this, &QDialog::reject);
        header->addWidget(title_, 1);
        header->addWidget(closeButton);
        layout->addLayout(header);

        scroll_ = new QScrollArea(this);
        scroll_->setObjectName(QStringLiteral("historyRetentionScroll"));
        scroll_->setWidgetResizable(true);
        scroll_->setFrameShape(QFrame::NoFrame);
        auto *content = new HistoryRetentionSettingsWidget(scroll_,
            HistoryRetentionSettingsWidget::LayoutMode::Standalone);
        refreshAppearance();
        scroll_->setWidget(content);
        content->setAutoFillBackground(false);
        scroll_->viewport()->setAutoFillBackground(false);
        layout->addWidget(scroll_);
        ensurePolished();
        content->installEventFilter(this);
        connect(host, &QuickPanelHost::appearanceChanged, this, &RetentionDialog::refreshAppearance,
                Qt::QueuedConnection);
        connect(host, &QuickPanelHost::motionPreferencesChanged, this, &RetentionDialog::settleMotion);
        auto *value = content->findChild<QSpinBox *>(QStringLiteral("historyRetentionValue"));
        auto *unit = content->findChild<QComboBox *>(QStringLiteral("historyRetentionUnit"));
        if (value->isEnabled()) value->setFocus(Qt::OtherFocusReason);
        else unit->setFocus(Qt::OtherFocusReason);

        winId();
        if (windowHandle()) windowHandle()->setTransientParent(host->window());
        auto *screen = host->window()->screen();
        if (screen) {
            fitToArea(screen->availableGeometry());
            connect(screen, &QScreen::availableGeometryChanged, this, &RetentionDialog::fitToArea);
        }
        if (tokens_->property("motionEnabled").toBool()) {
            auto *animation = new QPropertyAnimation(this, "windowOpacity", this);
            animation->setDuration(qMin(140, host->motionDuration()));
            animation->setEasingCurve(QEasingCurve::OutCubic);
            animation->setStartValue(0.0);
            animation->setEndValue(1.0);
            animation->start(QAbstractAnimation::DeleteWhenStopped);
        }
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::LayoutRequest && watched == scroll_->widget() && isVisible() && screen())
            fitToArea(screen()->availableGeometry());
        return QDialog::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(color("formSurfaceBorder"));
        painter.setBrush(color("formSurface"));
        const qreal radius = tokens_->property("formRadius").toReal();
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && event->position().y() <= title_->geometry().bottom() + 6
            && windowHandle() && windowHandle()->startSystemMove()) {
            event->accept();
            return;
        }
        QDialog::mousePressEvent(event);
    }

private:
    void fitToArea(const QRect &area) {
        if (area.isEmpty()) return;
        const int targetWidth = qMin(452, qMax(1, area.width() - 16));
        const auto margins = layout()->contentsMargins();
        const int inside = qMax(1, targetWidth - margins.left() - margins.right());
        const int headerHeight = qMax(32, title_->heightForWidth(qMax(1, inside - 40)));
        const auto *content = scroll_->widget();
        const int bodyHeight = qMax(content->minimumSizeHint().height(), content->heightForWidth(inside));
        const int desired = margins.top() + margins.bottom() + headerHeight + layout()->spacing()
            + bodyHeight + tokens_->property("formCompactPadding").toInt();
        const auto center = isVisible() ? frameGeometry().center() : area.center();
        resize(targetWidth, qMin(qMax(1, area.height() - 16), desired));
        QRect centered(QPoint(), size());
        centered.moveCenter(center);
        move(qBound(area.left(), centered.left(), qMax(area.left(), area.right() - width() + 1)),
             qBound(area.top(), centered.top(), qMax(area.top(), area.bottom() - height() + 1)));
        if (auto *focused = content->focusWidget()) scroll_->ensureWidgetVisible(focused);
    }

    QColor color(const char *role) const { return tokens_->property(role).value<QColor>(); }

    void settleMotion() {
        if (tokens_->property("motionEnabled").toBool()) return;
        if (auto *animation = findChild<QPropertyAnimation *>(QString(), Qt::FindDirectChildrenOnly)) {
            animation->stop();
            setWindowOpacity(1);
        }
    }

    void refreshAppearance() {
        const bool contrast = tokens_->property("highContrast").toBool();
        const QString edge = contrast ? color("ink").name() : color("cardBorder").name();
        const QString arrow = color("ink").lightness() > 128 ? QStringLiteral("_light") : QString();
        setStyleSheet(QStringLiteral(
            "QLabel, QSpinBox, QComboBox, QPushButton { font-size: %9px; }"
            "QLabel#historyRetentionTitle { font-size: %10px; font-weight: 600; }"
            "QLabel { color: %1; background: transparent; }"
            "QLabel#historyRetentionNotice, QLabel#historyRetentionStatus { color: %2; font-size: %3px; }"
            "QScrollArea#historyRetentionScroll { border: none; background: transparent; }"
            "QSpinBox, QComboBox, QToolButton#auroraClose, QPushButton {"
            " background: %4; color: %1; border: 1px solid %5; border-radius: 9px; padding: 0 8px; }"
            "QSpinBox, QComboBox { padding-right: 24px; selection-background-color: %7; selection-color: %8; }"
            "QSpinBox::up-button, QSpinBox::down-button, QComboBox::drop-down {"
            " width: 22px; border: none; background: transparent; }"
            "QSpinBox::up-arrow { image: url(:/resources/resources/spin_up%11.svg); width: 10px; height: 6px; }"
            "QSpinBox::down-arrow, QComboBox::down-arrow { image: url(:/resources/resources/spin_down%11.svg); width: 10px; height: 6px; }"
            "QComboBox QAbstractItemView, QMessageBox { background: %6; color: %1;"
            " selection-background-color: %7; selection-color: %8; }"
            "QToolButton#auroraClose { border-radius: 16px; padding: 0; }"
            "QPushButton { min-width: 66px; min-height: 30px; }"
            "QPushButton#historyRetentionSave { background: %7; color: %8; border-color: %7; font-weight: 600; }"
            "QToolButton#auroraClose:hover, QSpinBox:hover, QComboBox:hover, QPushButton:hover { border-color: %7; }"
            "QPushButton#historyRetentionSave:hover { border-color: %1; }"
            "QSpinBox:focus, QComboBox:focus, QToolButton#auroraClose:focus, QPushButton:focus { border: 2px solid %7; }"
            "QPushButton#historyRetentionSave:focus { border: 2px solid %1; }"
            "QToolButton#auroraClose:pressed, QPushButton:pressed, QPushButton#historyRetentionSave:pressed {"
            " background: %1; color: %6; }"
            "QSpinBox:disabled, QComboBox:disabled, QPushButton#historyRetentionSave:disabled {"
            " background: %6; color: %2; border-color: %5; }")
            .arg(color("ink").name(), color("muted").name(), tokens_->property("smallSize").toString(),
                 color("previewWell").name(), edge, color("formSurface").name(), color("accent").name(),
                 color("highlightedText").name(), tokens_->property("bodySize").toString(),
                 tokens_->property("brandSize").toString(), arrow));
        settleMotion();
        update();
    }

    QObject *tokens_;
    QLabel *title_;
    QScrollArea *scroll_;
};
}

bool QuickPanelHost::activateHistoryRetentionSettings() {
    if (!historyRetentionDialog_ || !historyRetentionDialog_->isVisible()) return false;
    if (auto *content = historyRetentionDialog_->findChild<HistoryRetentionSettingsWidget *>())
        content->activateSettingsWindow();
    return true;
}

void QuickPanelHost::openHistoryRetentionSettings() {
    if (activateHistoryRetentionSettings() || !window_) return;
    auto *tokens = window_->property("presentationTokens").value<QObject *>();
    if (!tokens) return;
    if (historyRetentionDialog_) delete historyRetentionDialog_.data();
    hidePanel();
    completeAnimatedHide();
    ++showCycle_;
    invalidateLinkAction();
    if (application_) application_->cancelPublication();
    historyRetentionDialog_ = new RetentionDialog(this, tokens, tr("History retention"));
    historyRetentionDialog_->show();
    activateHistoryRetentionSettings();
}
