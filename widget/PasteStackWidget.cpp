// input: ClipboardApplication queue commands and standard Qt Widgets controls.
// output: Queue controls, continuous clipboard collection requests and native entry drags.
// pos: Widget-layer view for the temporary Paste Stack queue.
// update: Keep this header comment current; directory documentation follows the Widgets host design.
#include "PasteStackWidget.h"

#include <QAbstractItemView>
#include <QCloseEvent>
#include <QDrag>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QListView>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <utility>

#include "app/ClipboardApplication.h"
#include "utils/RuntimeProfile.h"

namespace {

class PasteStackListView final : public QListView {
public:
    PasteStackListView(ClipboardApplication *application, QWidget *parent)
        : QListView(parent), application_(application) {
        if (RuntimeProfile::desktopIntegrationEnabled()
            && QGuiApplication::platformName() != QStringLiteral("offscreen")) {
            setDragDropMode(QAbstractItemView::DragOnly);
        }
    }

protected:
    void mousePressEvent(QMouseEvent *event) override {
        pressedEntryId_ = event->button() == Qt::LeftButton
            ? indexAt(event->position().toPoint()).data(PasteStackSession::EntryIdRole).toString()
            : QString();
        QListView::mousePressEvent(event);
    }

    void startDrag(Qt::DropActions) override {
        const QString entryId = std::exchange(pressedEntryId_, QString());
        if (entryId.isEmpty()) return;

        // QAbstractItemView still uses the view after startDrag returns.
        QMetaObject::invokeMethod(this, [this, entryId]() {
            if (!application_ || !isVisible() || !(QGuiApplication::mouseButtons() & Qt::LeftButton)) return;

            const QPointer<ClipboardApplication> application(application_);
            auto mime = application->beginPasteStackEntryDrag(entryId);
            if (!mime) return;

            // The platform may process events that destroy the view during exec().
            auto *drag = new QDrag(QGuiApplication::instance());
            drag->setMimeData(mime.release());
            const auto action = drag->exec(Qt::CopyAction, Qt::CopyAction);
            if (application) application->finishPasteStackEntryDrag(entryId, action);
        }, Qt::QueuedConnection);
    }

private:
    QPointer<ClipboardApplication> application_;
    QString pressedEntryId_;
};

} // namespace

PasteStackWidget::PasteStackWidget(ClipboardApplication *application, QWidget *parent)
    : QDialog(parent), application_(application), session_(application ? application->pasteStack() : nullptr) {
    setWindowTitle(tr("Paste Stack"));
    setAttribute(Qt::WA_DeleteOnClose, false);
    resize(420, 520);

    auto *layout = new QVBoxLayout(this);
    auto *collectionLayout = new QHBoxLayout;
    countLabel_ = new QLabel(this);
    collectionLayout->addWidget(countLabel_, 1);
    collectButton_ = new QPushButton(this);
    collectButton_->setAutoDefault(false);
    collectionLayout->addWidget(collectButton_);
    layout->addLayout(collectionLayout);

    entriesView_ = new PasteStackListView(application, this);
    entriesView_->setSelectionMode(QAbstractItemView::SingleSelection);
    entriesView_->setModel(session_);
    if (entriesView_->dragEnabled()) entriesView_->setToolTip(tr("Drag an item to another app"));
    layout->addWidget(entriesView_, 1);

    auto *orderLayout = new QHBoxLayout;
    moveUpButton_ = new QPushButton(tr("Move Up"), this);
    moveDownButton_ = new QPushButton(tr("Move Down"), this);
    auto *reverseButton = new QPushButton(tr("Reverse"), this);
    undoButton_ = new QPushButton(tr("Undo"), this);
    orderLayout->addWidget(moveUpButton_);
    orderLayout->addWidget(moveDownButton_);
    orderLayout->addWidget(reverseButton);
    orderLayout->addWidget(undoButton_);
    layout->addLayout(orderLayout);

    auto *actionLayout = new QHBoxLayout;
    pasteNextButton_ = new QPushButton(tr("Paste Next"), this);
    pasteAllButton_ = new QPushButton(tr("Paste All"), this);
    clearButton_ = new QPushButton(tr("Clear"), this);
    auto *closeButton = new QPushButton(tr("Close"), this);
    actionLayout->addWidget(pasteNextButton_);
    actionLayout->addWidget(pasteAllButton_);
    actionLayout->addWidget(clearButton_);
    actionLayout->addWidget(closeButton);
    layout->addLayout(actionLayout);

    statusLabel_ = new QLabel(this);
    statusLabel_->setWordWrap(true);
    layout->addWidget(statusLabel_);

    connect(collectButton_, &QPushButton::clicked, this, [this]() {
        emit collectingRequested(!collecting_);
    });
    connect(moveUpButton_, &QPushButton::clicked, this, [this]() {
        const int row = entriesView_->currentIndex().row();
        if (session_ && row > 0 && session_->moveEntry(row, row - 1)) {
            entriesView_->setCurrentIndex(session_->index(row - 1, 0));
        }
    });
    connect(moveDownButton_, &QPushButton::clicked, this, [this]() {
        const int row = entriesView_->currentIndex().row();
        if (session_ && row >= 0 && row + 1 < session_->count()
            && session_->moveEntry(row, row + 1)) {
            entriesView_->setCurrentIndex(session_->index(row + 1, 0));
        }
    });
    connect(reverseButton, &QPushButton::clicked, this, [this]() {
        if (session_) {
            session_->reverseOrder();
        }
    });
    connect(undoButton_, &QPushButton::clicked, this, [this]() {
        if (session_) {
            session_->undoLastConsume();
        }
    });
    connect(pasteNextButton_, &QPushButton::clicked, this, [this]() {
        const QString entryId = selectedEntryId();
        if (!entryId.isEmpty()) {
            emit pasteEntryRequested(entryId);
        }
    });
    connect(pasteAllButton_, &QPushButton::clicked, this, &PasteStackWidget::pasteAllRequested);
    connect(clearButton_, &QPushButton::clicked, this, &PasteStackWidget::clearRequested);
    connect(closeButton, &QPushButton::clicked, this, &PasteStackWidget::close);
    connect(entriesView_->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this]() { updateControls(); });
    if (session_) {
        connect(session_, &PasteStackSession::countChanged, this, [this]() {
            countLabel_->setText(tr("%1 items").arg(session_ ? session_->count() : 0));
            updateControls();
        });
        connect(session_, &PasteStackSession::canUndoChanged, this,
                &PasteStackWidget::updateControls);
        connect(session_, &QAbstractItemModel::rowsRemoved, this,
                [this]() { updateControls(); });
        connect(session_, &QAbstractItemModel::rowsInserted, this,
                [this]() { updateControls(); });
        connect(session_, &QAbstractItemModel::modelReset, this,
                [this]() { updateControls(); });
    }
    countLabel_->setText(tr("%1 items").arg(session_ ? session_->count() : 0));
    setCollecting(false);
}

QString PasteStackWidget::selectedEntryId() const {
    if (!session_ || session_->count() == 0) {
        return {};
    }
    const int selectedRow = entriesView_->currentIndex().row();
    const int row = selectedRow >= 0 ? selectedRow : 0;
    return session_->entryIdAt(row);
}

void PasteStackWidget::setCollecting(bool collecting) {
    collecting_ = collecting;
    collectButton_->setText(collecting_ ? tr("Stop Collecting") : tr("Start Collecting"));
    updateControls();
}

void PasteStackWidget::setPasteAllEnabled(bool enabled) {
    pasteAllAvailable_ = enabled;
    updateControls();
}

void PasteStackWidget::setPasteNextLabel(const QString &label) {
    pasteNextButton_->setText(label);
}

void PasteStackWidget::setStatusText(const QString &text) {
    statusLabel_->setText(text);
}

void PasteStackWidget::updateControls() {
    const int count = session_ ? session_->count() : 0;
    const int row = entriesView_ ? entriesView_->currentIndex().row() : -1;
    moveUpButton_->setEnabled(row > 0);
    moveDownButton_->setEnabled(row >= 0 && row + 1 < count);
    pasteNextButton_->setEnabled(count > 0);
    pasteAllButton_->setEnabled(pasteAllAvailable_ && count > 0);
    clearButton_->setEnabled(count > 0 || collecting_);
    undoButton_->setEnabled(session_ && session_->canUndo());
}

void PasteStackWidget::reject() {
    if (application_ && application_->isPasteStackEntryDragInProgress()) return;
    emit clearRequested();
    QDialog::reject();
}

void PasteStackWidget::closeEvent(QCloseEvent *event) {
    emit clearRequested();
    QDialog::closeEvent(event);
}
