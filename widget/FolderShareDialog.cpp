// input: Frozen FolderShareService API, board names and explicit user actions.
// output: Plain-text sharing feedback with guarded edits and cancellation on close.
// pos: Shared modeless folder snapshot dialog, opened only on user action.
// update: Keep widget/README.md and translations/README.md in sync.
#include "FolderShareDialog.h"

#include "app/ClipboardApplication.h"
#include "app/FolderShareService.h"
#include "data/ContentType.h"
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

FolderShareDialog::FolderShareDialog(FolderShareService *service,
    const QMap<QString, QString> &boardTitles, const QString &sourceBoard,
    const QString &sourceItem, QWidget *parent)
    : QDialog(parent), service_(service) {
    setObjectName(QStringLiteral("folderShareDialog"));
    setWindowTitle(tr("Folder sharing"));
    setModal(false);
    resize(720, 570);
    auto *layout = new QVBoxLayout(this);
    auto *notice = new QLabel(tr("Anyone with access to the exchange folder can read shared content. The source profile UUID records provenance only. Imported snapshots become independent local copies."), this);
    notice->setObjectName(QStringLiteral("shareNotice"));
    notice->setTextFormat(Qt::PlainText);
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto *form = new QFormLayout;
    auto *folderRow = new QHBoxLayout;
    folder_ = new QLineEdit(this);
    folder_->setObjectName(QStringLiteral("shareFolderPath"));
    folder_->setClearButtonEnabled(true);
    folder_->setPlaceholderText(tr("Choose an exchange folder, or leave empty to disable sharing"));
    folderRow->addWidget(folder_, 1);
    browse_ = new QPushButton(tr("Browse…"), this);
    browse_->setObjectName(QStringLiteral("shareFolderBrowseButton"));
    browse_->setAccessibleName(tr("Choose exchange folder"));
    browse_->setAutoDefault(false);
    folderRow->addWidget(browse_);
    apply_ = new QPushButton(tr("Apply folder"), this);
    apply_->setObjectName(QStringLiteral("applyShareFolderButton"));
    apply_->setAutoDefault(false);
    folderRow->addWidget(apply_);
    auto *folderLabel = new QLabel(tr("Exchange folder"), this);
    folderLabel->setTextFormat(Qt::PlainText);
    folderLabel->setBuddy(folder_);
    form->addRow(folderLabel, folderRow);
    layout->addLayout(form);

    auto *publishRow = new QHBoxLayout;
    sourceNotice_ = new QLabel(this);
    sourceNotice_->setObjectName(QStringLiteral("shareSourceNotice"));
    sourceNotice_->setTextFormat(Qt::PlainText);
    sourceNotice_->setWordWrap(true);
    publishRow->addWidget(sourceNotice_, 1);
    publish_ = new QPushButton(tr("Publish selected snapshot"), this);
    publish_->setObjectName(QStringLiteral("publishSnapshotButton"));
    publish_->setAutoDefault(false);
    publishRow->addWidget(publish_);
    layout->addLayout(publishRow);

    auto *listHeading = new QHBoxLayout;
    auto *availableLabel = new QLabel(tr("Available snapshots"), this);
    availableLabel->setTextFormat(Qt::PlainText);
    listHeading->addWidget(availableLabel, 1);
    refresh_ = new QPushButton(tr("Refresh"), this);
    refresh_->setObjectName(QStringLiteral("refreshSnapshotsButton"));
    refresh_->setAutoDefault(false);
    listHeading->addWidget(refresh_);
    layout->addLayout(listHeading);
    available_ = new QListWidget(this);
    available_->setObjectName(QStringLiteral("availableSnapshots"));
    available_->setAccessibleName(tr("Available snapshots"));
    available_->setSelectionMode(QAbstractItemView::SingleSelection);
    available_->setWordWrap(true);
    availableLabel->setBuddy(available_);
    layout->addWidget(available_, 1);

    auto *importRow = new QHBoxLayout;
    auto *targetLabel = new QLabel(tr("Import into board"), this);
    targetLabel->setTextFormat(Qt::PlainText);
    importRow->addWidget(targetLabel);
    targetBoard_ = new QComboBox(this);
    targetBoard_->setObjectName(QStringLiteral("shareTargetBoard"));
    targetLabel->setBuddy(targetBoard_);
    importRow->addWidget(targetBoard_, 1);
    import_ = new QPushButton(tr("Import local copy"), this);
    import_->setObjectName(QStringLiteral("importSnapshotButton"));
    import_->setAutoDefault(false);
    importRow->addWidget(import_);
    layout->addLayout(importRow);

    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("shareStatus"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(status_);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setObjectName(QStringLiteral("shareCloseButton"));
    buttons->button(QDialogButtonBox::Close)->setAutoDefault(false);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, this, &FolderShareDialog::reject);
    connect(browse_, &QPushButton::clicked, this, &FolderShareDialog::browseFolder);
    connect(apply_, &QPushButton::clicked, this, &FolderShareDialog::applyFolder);
    connect(publish_, &QPushButton::clicked, this, &FolderShareDialog::publishSnapshot);
    connect(refresh_, &QPushButton::clicked, this, &FolderShareDialog::refreshSnapshots);
    connect(import_, &QPushButton::clicked, this, &FolderShareDialog::importSnapshot);
    connect(folder_, &QLineEdit::textChanged, this, [this] {
        localError_.clear();
        refreshState();
    });
    connect(available_, &QListWidget::currentRowChanged, this, &FolderShareDialog::refreshState);
    connect(targetBoard_, &QComboBox::currentIndexChanged, this, &FolderShareDialog::refreshState);
    if (service_) {
        connect(service_, &FolderShareService::stateChanged, this, &FolderShareDialog::refreshState);
        connect(service_, &FolderShareService::availableChanged, this, &FolderShareDialog::refreshAvailable);
        connect(service_, &FolderShareService::configurationChanged,
                this, &FolderShareDialog::refreshConfiguration);
        connect(service_, &QObject::destroyed, this, &FolderShareDialog::reject);
    }
    setContext(boardTitles, sourceBoard, sourceItem);
    refreshConfiguration();
    refreshAvailable();
}

void FolderShareDialog::showFor(FolderShareService *service,
    const QMap<QString, QString> &boardTitles, const QString &sourceBoard,
    const QString &sourceItem, QWidget *parent) {
    if (!service) return;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        auto *existing = qobject_cast<FolderShareDialog *>(widget);
        if (existing && existing->service_ == service) {
            if (!service->state().value(QStringLiteral("busy")).toBool())
                existing->setContext(boardTitles, sourceBoard, sourceItem);
            existing->show();
            existing->raise();
            existing->activateWindow();
            return;
        }
    }
    auto *dialog = new FolderShareDialog(service, boardTitles, sourceBoard, sourceItem, parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}

void FolderShareDialog::setContext(const QMap<QString, QString> &boardTitles,
                                 const QString &sourceBoard, const QString &sourceItem) {
    sourceBoard_ = sourceBoard;
    sourceItem_ = sourceItem;
    localError_.clear();
    const QString previousTarget = targetBoard_->currentData().toString();
    const QSignalBlocker block(targetBoard_);
    targetBoard_->clear();
    const auto *application = service_
        ? qobject_cast<ClipboardApplication *>(service_->parent()) : nullptr;
    const QStringList ids = application ? application->boardIds() : boardTitles.keys();
    for (const QString &id : ids)
        targetBoard_->addItem(boardTitles.value(id, id), id);
    int targetIndex = targetBoard_->findData(previousTarget);
    if (targetIndex < 0) targetIndex = targetBoard_->findData(sourceBoard_);
    if (targetIndex >= 0) targetBoard_->setCurrentIndex(targetIndex);
    sourceNotice_->setText(sourceBoard_.isEmpty() || sourceItem_.isEmpty()
        ? tr("Open an item's Share snapshot action to select content for publication.")
        : tr("Selected item from %1").arg(boardTitles.value(sourceBoard_, sourceBoard_)));
    refreshState();
}

void FolderShareDialog::refreshConfiguration() {
    const QSignalBlocker block(folder_);
    folder_->setText(service_ ? service_->folder() : QString());
    localError_.clear();
    refreshState();
}

void FolderShareDialog::refreshAvailable() {
    const auto *selected = available_->currentItem();
    const QString selectedId = selected ? selected->data(Qt::UserRole).toString() : QString();
    const QSignalBlocker block(available_);
    available_->clear();
    if (service_) {
        for (const QVariant &value : service_->available()) {
            const QVariantMap snapshot = value.toMap();
            const QString id = snapshot.value(QStringLiteral("id")).toString();
            QString label = snapshot.value(QStringLiteral("label")).toString();
            if (label.isEmpty()) label = tr("Shared snapshot");
            const QDateTime sourceTime = snapshot.value(QStringLiteral("sourceTime")).toDateTime();
            const QString date = sourceTime.isValid()
                ? QLocale().toString(sourceTime.toLocalTime(), QLocale::ShortFormat)
                : tr("Unknown date");
            QString type;
            switch (snapshot.value(QStringLiteral("type")).toInt()) {
            case Text: type = tr("Text"); break;
            case RichText: type = tr("Rich text"); break;
            case Image: type = tr("Image"); break;
            default: type = tr("Snapshot"); break;
            }
            const QString bytes = QLocale().formattedDataSize(
                snapshot.value(QStringLiteral("payloadBytes")).toLongLong());
            const QString text = tr("%1\nSource profile %2 · %3 · %4 · %5").arg(label,
                snapshot.value(QStringLiteral("publisherId")).toString(), date, type, bytes);
            auto *item = new QListWidgetItem(text, available_);
            item->setData(Qt::UserRole, id);
            if (id == selectedId) available_->setCurrentItem(item);
        }
    }
    refreshState();
}

void FolderShareDialog::refreshState() {
    const QVariantMap state = service_ ? service_->state() : QVariantMap();
    const bool busy = state.value(QStringLiteral("busy")).toBool();
    const bool enabled = service_ && !busy;
    const bool folderChanged = service_ && folder_->text().trimmed() != service_->folder();
    const bool configured = service_ && !service_->folder().isEmpty() && !folderChanged;
    folder_->setEnabled(enabled);
    browse_->setEnabled(enabled);
    apply_->setEnabled(enabled && folderChanged);
    publish_->setEnabled(enabled && configured && !sourceBoard_.isEmpty() && !sourceItem_.isEmpty());
    refresh_->setEnabled(enabled && configured);
    available_->setEnabled(enabled && configured);
    targetBoard_->setEnabled(enabled && configured);
    import_->setEnabled(enabled && configured && available_->currentItem()
                        && targetBoard_->currentIndex() >= 0);
    if (!service_) status_->setText(tr("Service unavailable"));
    else if (!localError_.isEmpty()) status_->setText(localError_);
    else if (!state.value(QStringLiteral("error")).toString().isEmpty())
        status_->setText(state.value(QStringLiteral("error")).toString());
    else if (busy) {
        const QString operation = state.value(QStringLiteral("operation")).toString();
        status_->setText(operation == QStringLiteral("publish") ? tr("Publishing snapshot…")
            : operation == QStringLiteral("import") ? tr("Importing local copy…")
            : tr("Refreshing snapshots…"));
    } else if (folderChanged) status_->setText(tr("Apply the exchange folder before sharing."));
    else if (!state.value(QStringLiteral("message")).toString().isEmpty())
        status_->setText(state.value(QStringLiteral("message")).toString());
    else status_->setText(configured ? tr("Refresh to find snapshots in the exchange folder.")
                                    : tr("Folder sharing is disabled."));
}

void FolderShareDialog::applyFolder() {
    if (!service_ || service_->state().value(QStringLiteral("busy")).toBool()) return;
    localError_.clear();
    QString error;
    if (!service_->configureFolder(folder_->text().trimmed(), &error)) localError_ = error;
    else refreshConfiguration();
    refreshState();
}

void FolderShareDialog::browseFolder() {
    if (!service_ || service_->state().value(QStringLiteral("busy")).toBool()) return;
    const QString initial = folder_->text().isEmpty() ? QDir::homePath() : folder_->text();
    const QString selected = QFileDialog::getExistingDirectory(this, tr("Choose exchange folder"), initial);
    if (!selected.isEmpty()) folder_->setText(QDir::cleanPath(selected));
}

void FolderShareDialog::publishSnapshot() {
    if (!publish_->isEnabled() || !service_) return;
    localError_.clear();
    service_->requestPublish(sourceBoard_, sourceItem_);
    refreshState();
}

void FolderShareDialog::refreshSnapshots() {
    if (!refresh_->isEnabled() || !service_) return;
    localError_.clear();
    service_->requestRefresh();
    refreshState();
}

void FolderShareDialog::importSnapshot() {
    if (!import_->isEnabled() || !service_) return;
    const auto *item = available_->currentItem();
    if (!item) return;
    localError_.clear();
    service_->requestImport(item->data(Qt::UserRole).toString(), targetBoard_->currentData().toString());
    refreshState();
}

void FolderShareDialog::cancelWork() {
    if (service_ && service_->state().value(QStringLiteral("busy")).toBool()) service_->cancel();
}

void FolderShareDialog::reject() {
    cancelWork();
    QDialog::reject();
}

void FolderShareDialog::closeEvent(QCloseEvent *event) {
    cancelWork();
    QDialog::closeEvent(event);
}
