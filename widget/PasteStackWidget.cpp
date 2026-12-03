// input: PasteStackSession queue model and standard Qt Widgets controls.
// output: Queue controls and requests to start or stop continuous clipboard collection.
// pos: Widget-layer view for the temporary Paste Stack queue.
// update: Keep this header comment current; directory documentation follows the Widgets host design.
#include "PasteStackWidget.h"

#include <QAbstractItemView>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QVBoxLayout>

#include "app/PasteStackSession.h"

PasteStackWidget::PasteStackWidget(PasteStackSession *session, QWidget *parent)
    : QDialog(parent), session_(session) {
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

    entriesView_ = new QListView(this);
    entriesView_->setSelectionMode(QAbstractItemView::SingleSelection);
    entriesView_->setModel(session_);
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
    emit clearRequested();
    QDialog::reject();
}

void PasteStackWidget::closeEvent(QCloseEvent *event) {
    emit clearRequested();
    QDialog::closeEvent(event);
}
