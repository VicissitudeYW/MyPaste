// input: Frozen FolderShareService API, board names and explicit user actions.
// output: Local saved-source selection, plain-text version feedback and guarded update actions.
// pos: Shared modeless folder snapshot dialog, opened only on user action.
// update: Keep widget/README.md and translations/README.md in sync.
#include "FolderShareDialog.h"

#include "app/ClipboardApplication.h"
#include "app/ClipboardBoardSession.h"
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
    resize(900, 740);
    auto *layout = new QVBoxLayout(this);
    auto *notice = new QLabel(tr("Anyone with access to the exchange folder can read or replace shared packages. Profile and lineage UUIDs are logical identities under this directory trust. Every update requires an explicit action. Data already imported by another profile cannot be revoked."), this);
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

    auto *sourceForm = new QFormLayout;
    sourceBoardBox_ = new QComboBox(this);
    sourceBoardBox_->setObjectName(QStringLiteral("shareSourceBoard"));
    auto *sourceBoardLabel = new QLabel(tr("Local source board"), this);
    sourceBoardLabel->setBuddy(sourceBoardBox_);
    sourceForm->addRow(sourceBoardLabel, sourceBoardBox_);
    sourceItemBox_ = new QComboBox(this);
    sourceItemBox_->setObjectName(QStringLiteral("shareSourceItem"));
    auto *sourceItemLabel = new QLabel(tr("Local source item"), this);
    sourceItemLabel->setBuddy(sourceItemBox_);
    sourceForm->addRow(sourceItemLabel, sourceItemBox_);
    layout->addLayout(sourceForm);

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
    publishLinked_ = new QPushButton(tr("Publish and link selected item"), this);
    publishLinked_->setObjectName(QStringLiteral("publishLinkedRootButton"));
    publishLinked_->setAutoDefault(false);
    publishRow->addWidget(publishLinked_);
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
    importLinked_ = new QPushButton(tr("Import and link"), this);
    importLinked_->setObjectName(QStringLiteral("importAndLinkButton"));
    importLinked_->setAutoDefault(false);
    importRow->addWidget(importLinked_);
    layout->addLayout(importRow);

    auto *linkedRow = new QHBoxLayout;
    auto *linkedLabel = new QLabel(tr("Local linked item"), this);
    linkedLabel->setTextFormat(Qt::PlainText);
    linkedItem_ = new QComboBox(this);
    linkedItem_->setObjectName(QStringLiteral("linkedShareTarget"));
    linkedLabel->setBuddy(linkedItem_);
    linkedRow->addWidget(linkedLabel);
    linkedRow->addWidget(linkedItem_, 1);
    publishUpdate_ = new QPushButton(tr("Publish update"), this);
    publishUpdate_->setObjectName(QStringLiteral("publishLinkedUpdateButton"));
    publishUpdate_->setAutoDefault(false);
    linkedRow->addWidget(publishUpdate_);
    applyUpdate_ = new QPushButton(tr("Apply selected version"), this);
    applyUpdate_->setObjectName(QStringLiteral("applyLinkedUpdateButton"));
    applyUpdate_->setAutoDefault(false);
    linkedRow->addWidget(applyUpdate_);
    layout->addLayout(linkedRow);
    relationNotice_ = new QLabel(this);
    relationNotice_->setObjectName(QStringLiteral("shareRelationNotice"));
    relationNotice_->setTextFormat(Qt::PlainText);
    relationNotice_->setWordWrap(true);
    relationNotice_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(relationNotice_);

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
    connect(publishLinked_, &QPushButton::clicked, this, &FolderShareDialog::publishLinkedRoot);
    connect(importLinked_, &QPushButton::clicked, this, &FolderShareDialog::importAndLink);
    connect(publishUpdate_, &QPushButton::clicked, this, &FolderShareDialog::publishUpdate);
    connect(applyUpdate_, &QPushButton::clicked, this, &FolderShareDialog::applyUpdate);
    connect(linkedItem_, &QComboBox::currentIndexChanged, this, &FolderShareDialog::refreshState);
    connect(sourceBoardBox_, &QComboBox::currentIndexChanged, this, &FolderShareDialog::refreshSourceItems);
    connect(sourceItemBox_, &QComboBox::currentIndexChanged, this, [this] {
        sourceItem_ = sourceItemBox_->currentData().toString();
        refreshState();
    });
    connect(folder_, &QLineEdit::textChanged, this, [this] {
        localError_.clear();
        refreshState();
    });
    connect(available_, &QListWidget::currentRowChanged, this, &FolderShareDialog::refreshState);
    connect(targetBoard_, &QComboBox::currentIndexChanged, this, &FolderShareDialog::refreshState);
    if (service_) {
        connect(service_, &FolderShareService::stateChanged, this, [this] {
            refreshRelations();
            refreshState();
        });
        connect(service_, &FolderShareService::availableChanged, this, &FolderShareDialog::refreshAvailable);
        connect(service_, &FolderShareService::configurationChanged,
                this, &FolderShareDialog::refreshConfiguration);
        connect(service_, &QObject::destroyed, this, &FolderShareDialog::reject);
        const auto *application = qobject_cast<ClipboardApplication *>(service_->parent());
        if (application) {
            for (const QString &id : application->boardIds()) {
                auto *board = application->board(id);
                if (!board) continue;
                connect(board->service(), &ClipboardBoardService::indexReady, this, [this, id] {
                    if (sourceBoardBox_->currentData().toString() == id) refreshSourceItems();
                });
                connect(board, &ClipboardBoardSession::localPersistenceChanged, this, [this, id] {
                    if (sourceBoardBox_->currentData().toString() == id) refreshSourceItems();
                });
            }
        }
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
    const QSignalBlocker sourceBlock(sourceBoardBox_);
    targetBoard_->clear();
    sourceBoardBox_->clear();
    sourceBoardBox_->addItem(tr("Select a board"), QString());
    const auto *application = service_
        ? qobject_cast<ClipboardApplication *>(service_->parent()) : nullptr;
    const QStringList ids = application ? application->boardIds() : boardTitles.keys();
    for (const QString &id : ids) {
        targetBoard_->addItem(boardTitles.value(id, id), id);
        sourceBoardBox_->addItem(boardTitles.value(id, id), id);
    }
    sourceBoardBox_->setCurrentIndex(qMax(0, sourceBoardBox_->findData(sourceBoard_)));
    int targetIndex = targetBoard_->findData(previousTarget);
    if (targetIndex < 0) targetIndex = targetBoard_->findData(sourceBoard_);
    if (targetIndex >= 0) targetBoard_->setCurrentIndex(targetIndex);
    refreshSourceItems();
}

void FolderShareDialog::refreshSourceItems() {
    const QString boardId = sourceBoardBox_->currentData().toString();
    const QString previousItem = boardId == sourceBoard_ ? sourceItem_ : QString();
    const QSignalBlocker block(sourceItemBox_);
    sourceItemBox_->clear();
    sourceItemBox_->addItem(tr("Select a saved text, rich text or image"), QString());
    const auto *application = service_
        ? qobject_cast<ClipboardApplication *>(service_->parent()) : nullptr;
    const auto *board = application ? application->board(boardId) : nullptr;
    if (board && board->service()->isIndexReady()) {
        for (const auto &meta : board->service()->indexedItemsMeta()) {
            if (meta.contentType != Text && meta.contentType != RichText && meta.contentType != Image) continue;
            QString label = meta.alias.isEmpty() ? meta.title : meta.alias;
            if (label.isEmpty()) label = meta.name;
            sourceItemBox_->addItem(label, meta.name);
        }
    }
    sourceItemBox_->setCurrentIndex(qMax(0, sourceItemBox_->findData(previousItem)));
    sourceBoard_ = boardId;
    sourceItem_ = sourceItemBox_->currentData().toString();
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
            item->setData(Qt::UserRole + 1, snapshot);
            if (snapshot.value(QStringLiteral("version")).toInt() == 2) {
                item->setText(text + QLatin1Char('\n') + tr("Lineage %1 · Parent %2").arg(
                    snapshot.value(QStringLiteral("lineageId")).toString(),
                    snapshot.value(QStringLiteral("parentVersionId")).toString().isEmpty()
                        ? tr("Root version") : snapshot.value(QStringLiteral("parentVersionId")).toString()));
            }
            if (id == selectedId) available_->setCurrentItem(item);
        }
    }
    refreshRelations();
    refreshState();
}

void FolderShareDialog::refreshRelations() {
    const QVariantMap previous = linkedItem_->currentData().toMap();
    const QSignalBlocker block(linkedItem_);
    linkedItem_->clear();
    if (!service_) return;
    for (const QVariant &value : service_->relations()) {
        const QVariantMap relation = value.toMap();
        if (relation.value(QStringLiteral("exchange")).toString() != service_->folder()) continue;
        const QString board = relation.value(QStringLiteral("board")).toString();
        const QString item = relation.value(QStringLiteral("item")).toString();
        const int boardIndex = targetBoard_->findData(board);
        const QString title = boardIndex < 0 ? board : targetBoard_->itemText(boardIndex);
        linkedItem_->addItem(title + QStringLiteral(" · ") + item, relation);
        if ((previous.value(QStringLiteral("board")).toString() == board
                && previous.value(QStringLiteral("item")).toString() == item)
            || (previous.isEmpty() && sourceBoard_ == board && sourceItem_ == item))
            linkedItem_->setCurrentIndex(linkedItem_->count() - 1);
    }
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
    sourceBoardBox_->setEnabled(enabled);
    const auto *application = service_
        ? qobject_cast<ClipboardApplication *>(service_->parent()) : nullptr;
    const auto *source = application ? application->board(sourceBoard_) : nullptr;
    const bool sourceReady = source && source->service()->isIndexReady();
    sourceItemBox_->setEnabled(enabled && sourceReady);
    sourceNotice_->setText(source && !sourceReady ? tr("History is still loading. Retry shortly.")
        : sourceItem_.isEmpty() ? tr("Select a saved text, rich text or image")
        : tr("Selected item from %1").arg(sourceBoardBox_->currentText()));
    publish_->setEnabled(enabled && configured && sourceReady && !sourceItem_.isEmpty());
    publishLinked_->setEnabled(publish_->isEnabled());
    refresh_->setEnabled(enabled && configured);
    available_->setEnabled(enabled && configured);
    targetBoard_->setEnabled(enabled && configured);
    import_->setEnabled(enabled && configured && available_->currentItem()
                        && targetBoard_->currentIndex() >= 0);
    const QVariantMap selected = available_->currentItem()
        ? available_->currentItem()->data(Qt::UserRole + 1).toMap() : QVariantMap();
    const bool linkedVersion = selected.value(QStringLiteral("version")).toInt() == 2;
    importLinked_->setEnabled(import_->isEnabled() && linkedVersion);
    const QVariantMap relation = linkedItem_->currentData().toMap();
    linkedItem_->setEnabled(enabled && configured && linkedItem_->count() > 0);
    publishUpdate_->setEnabled(enabled && configured && !relation.isEmpty());
    const bool direct = linkedVersion && !relation.isEmpty()
        && selected.value(QStringLiteral("originPublisherId")) == relation.value(QStringLiteral("origin"))
        && selected.value(QStringLiteral("lineageId")) == relation.value(QStringLiteral("lineage"))
        && (selected.value(QStringLiteral("parentVersionId")) == relation.value(QStringLiteral("version"))
            || selected.value(QStringLiteral("id")) == relation.value(QStringLiteral("version")));
    applyUpdate_->setEnabled(enabled && configured && direct);
    relationNotice_->setText(relation.isEmpty()
        ? tr("Refresh to load local relations. Select an item before publishing a linked root.")
        : tr("Origin %1\nLineage %2\nBaseline %3\nOnly its direct successor can update this item. Local content changes produce a conflict; import a separate copy to keep both.")
            .arg(relation.value(QStringLiteral("origin")).toString(), relation.value(QStringLiteral("lineage")).toString(),
                 relation.value(QStringLiteral("version")).toString()));
    publishLinked_->setToolTip(tr("Create a new linked root from the selected item."));
    importLinked_->setToolTip(tr("Choose a linked version and target board to create a stable local relation."));
    applyUpdate_->setToolTip(direct ? tr("Apply the selected version after verifying the local MIME baseline.")
        : tr("Select the matching direct successor and its local linked item."));
    if (!service_) status_->setText(tr("Service unavailable"));
    else if (!localError_.isEmpty()) status_->setText(localError_);
    else if (!state.value(QStringLiteral("error")).toString().isEmpty())
        status_->setText(state.value(QStringLiteral("error")).toString());
    else if (busy) {
        const QString operation = state.value(QStringLiteral("operation")).toString();
        status_->setText(operation == QStringLiteral("publish") ? tr("Publishing snapshot…")
            : operation == QStringLiteral("import") ? tr("Importing local copy…")
            : operation == QStringLiteral("refresh") ? tr("Refreshing snapshots…")
            : tr("Processing linked version…"));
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
    refreshSourceItems();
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

void FolderShareDialog::publishLinkedRoot() {
    if (!service_ || !publishLinked_->isEnabled()) return;
    localError_.clear();
    service_->requestPublishLinkedRoot(sourceBoard_, sourceItem_);
}

void FolderShareDialog::importAndLink() {
    if (!service_ || !importLinked_->isEnabled() || !available_->currentItem()) return;
    localError_.clear();
    service_->requestImportAndLink(available_->currentItem()->data(Qt::UserRole).toString(),
                                   targetBoard_->currentData().toString());
}

void FolderShareDialog::publishUpdate() {
    if (!service_ || !publishUpdate_->isEnabled()) return;
    localError_.clear();
    const QVariantMap relation = linkedItem_->currentData().toMap();
    service_->requestPublishUpdate(relation.value(QStringLiteral("board")).toString(),
                                    relation.value(QStringLiteral("item")).toString());
}

void FolderShareDialog::applyUpdate() {
    if (!service_ || !applyUpdate_->isEnabled() || !available_->currentItem()) return;
    localError_.clear();
    const QVariantMap relation = linkedItem_->currentData().toMap();
    service_->requestApplyUpdate(available_->currentItem()->data(Qt::UserRole).toString(),
        relation.value(QStringLiteral("board")).toString(), relation.value(QStringLiteral("item")).toString());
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
