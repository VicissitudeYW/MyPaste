// input: LocalMcpService public grant API and current application boards.
// output: Explicit client/tool/board grants, revocation and credential-free bridge configuration.
// pos: Shared modeless MCP settings dialog, opened only on user action.
// update: Keep widget/README.md and translations/README.md in sync.
#include "LocalMcpSettingsDialog.h"

#include "app/ClipboardApplication.h"
#include "app/LocalMcpService.h"
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace {
void addChoice(QListWidget *list, const QString &value, const QString &title) {
    auto *item = new QListWidgetItem(title, list);
    item->setData(Qt::UserRole, value);
    item->setToolTip(value);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(Qt::Unchecked);
}

void setCheckedValues(QListWidget *list, const QStringList &values) {
    for (int row = 0; row < list->count(); ++row) {
        auto *item = list->item(row);
        item->setCheckState(values.contains(item->data(Qt::UserRole).toString())
            ? Qt::Checked : Qt::Unchecked);
    }
}
}

LocalMcpSettingsDialog::LocalMcpSettingsDialog(LocalMcpService *service,
    const QMap<QString, QString> &boardTitles, QWidget *parent)
    : QDialog(parent), service_(service) {
    setObjectName(QStringLiteral("localMcpSettingsDialog"));
    setWindowTitle(tr("Local MCP"));
    resize(720, 600);
    auto *layout = new QVBoxLayout(this);
    enabled_ = new QCheckBox(tr("Enable local MCP access"), this);
    enabled_->setObjectName(QStringLiteral("mcpEnabled"));
    layout->addWidget(enabled_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("mcpStatus"));
    status_->setWordWrap(true);
    layout->addWidget(status_);
    auto *notice = new QLabel(tr("Authorized clients can send the text they read to their model provider. Select the tools and boards each client may access. New boards require another grant."), this);
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto *columns = new QHBoxLayout;
    auto *clientColumn = new QVBoxLayout;
    clientColumn->addWidget(new QLabel(tr("Clients"), this));
    clients_ = new QListWidget(this);
    clients_->setObjectName(QStringLiteral("mcpClients"));
    clientColumn->addWidget(clients_, 1);
    auto *create = new QPushButton(tr("New client"), this);
    create->setObjectName(QStringLiteral("mcpNewClient"));
    clientColumn->addWidget(create);
    columns->addLayout(clientColumn, 1);

    auto *editor = new QVBoxLayout;
    auto *form = new QFormLayout;
    label_ = new QLineEdit(this);
    label_->setObjectName(QStringLiteral("mcpClientLabel"));
    label_->setMaxLength(128);
    form->addRow(tr("Client name"), label_);
    tools_ = new QListWidget(this);
    tools_->setObjectName(QStringLiteral("mcpTools"));
    tools_->setMaximumHeight(100);
    addChoice(tools_, QStringLiteral("search_items"), tr("Search history"));
    addChoice(tools_, QStringLiteral("get_item_text"), tr("Read stored plain text"));
    addChoice(tools_, QStringLiteral("rename_item"), tr("Change item aliases"));
    form->addRow(tr("Allowed tools"), tools_);
    boards_ = new QListWidget(this);
    boards_->setObjectName(QStringLiteral("mcpBoards"));
    const auto *application = service ? qobject_cast<ClipboardApplication *>(service->parent()) : nullptr;
    const QStringList ids = application ? application->boardIds() : QStringList();
    for (const auto &id : ids) addChoice(boards_, id, boardTitles.value(id, id));
    form->addRow(tr("Allowed boards"), boards_);
    editor->addLayout(form);
    auto *actions = new QHBoxLayout;
    auto *save = new QPushButton(tr("Save grant"), this);
    save->setObjectName(QStringLiteral("mcpSaveGrant"));
    revoke_ = new QPushButton(tr("Revoke client"), this);
    revoke_->setObjectName(QStringLiteral("mcpRevokeClient"));
    actions->addWidget(save);
    actions->addWidget(revoke_);
    editor->addLayout(actions);
    editor->addWidget(new QLabel(tr("Bridge configuration"), this));
    configuration_ = new QPlainTextEdit(this);
    configuration_->setObjectName(QStringLiteral("mcpBridgeConfiguration"));
    configuration_->setReadOnly(true);
    configuration_->setMaximumBlockCount(64);
    editor->addWidget(configuration_, 1);
    columns->addLayout(editor, 2);
    layout->addLayout(columns, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(create, &QPushButton::clicked, this, &LocalMcpSettingsDialog::newClient);
    connect(save, &QPushButton::clicked, this, &LocalMcpSettingsDialog::saveClient);
    connect(revoke_, &QPushButton::clicked, this, &LocalMcpSettingsDialog::revokeClient);
    connect(clients_, &QListWidget::currentRowChanged, this, &LocalMcpSettingsDialog::loadSelection);
    connect(enabled_, &QCheckBox::toggled, this, [this](bool enabled) {
        if (!service_) return;
        QString error;
        if (!service_->setEnabled(enabled, &error)) {
            refreshState();
            status_->setText(error);
        }
    });
    if (service_) {
        connect(service_, &LocalMcpService::stateChanged, this, &LocalMcpSettingsDialog::refreshState);
        connect(service_, &LocalMcpService::clientsChanged, this, &LocalMcpSettingsDialog::refreshClients);
        connect(service_, &QObject::destroyed, this, &QDialog::reject);
    }
    refreshState();
    refreshClients();
}

void LocalMcpSettingsDialog::showFor(LocalMcpService *service,
    const QMap<QString, QString> &boardTitles, QWidget *parent) {
    if (!service) return;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        auto *existing = qobject_cast<LocalMcpSettingsDialog *>(widget);
        if (existing && existing->service_ == service) {
            existing->show();
            existing->raise();
            existing->activateWindow();
            return;
        }
    }
    auto *dialog = new LocalMcpSettingsDialog(service, boardTitles, parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}

void LocalMcpSettingsDialog::refreshState() {
    QSignalBlocker block(enabled_);
    enabled_->setChecked(service_ && service_->isEnabled());
    enabled_->setEnabled(bool(service_));
    if (!service_) status_->setText(tr("Service unavailable"));
    else if (!service_->lastError().isEmpty()) status_->setText(service_->lastError());
    else status_->setText(service_->isListening() ? tr("Listening for authorized local clients") : tr("Local MCP is disabled"));
}

void LocalMcpSettingsDialog::refreshClients() {
    QSignalBlocker block(clients_);
    clients_->clear();
    int selectedRow = -1;
    if (service_) {
        for (const QVariant &value : service_->clients()) {
            const QVariantMap client = value.toMap();
            auto *item = new QListWidgetItem(client.value(QStringLiteral("label")).toString(), clients_);
            item->setData(Qt::UserRole, client.value(QStringLiteral("id")));
            if (client.value(QStringLiteral("id")).toString() == selectedId_) selectedRow = clients_->count() - 1;
        }
    }
    clients_->setCurrentRow(selectedRow);
    if (selectedRow >= 0) loadSelection();
    else newClient();
}

void LocalMcpSettingsDialog::newClient() {
    selectedId_.clear();
    clients_->setCurrentRow(-1);
    label_->clear();
    setCheckedValues(tools_, {});
    setCheckedValues(boards_, {});
    configuration_->clear();
    revoke_->setEnabled(false);
}

void LocalMcpSettingsDialog::loadSelection() {
    const auto *item = clients_->currentItem();
    if (!item || !service_) return;
    selectedId_ = item->data(Qt::UserRole).toString();
    for (const QVariant &value : service_->clients()) {
        const QVariantMap client = value.toMap();
        if (client.value(QStringLiteral("id")).toString() != selectedId_) continue;
        label_->setText(client.value(QStringLiteral("label")).toString());
        setCheckedValues(tools_, client.value(QStringLiteral("tools")).toStringList());
        setCheckedValues(boards_, client.value(QStringLiteral("boards")).toStringList());
        configuration_->setPlainText(QString::fromUtf8(QJsonDocument(service_->bridgeConfiguration(selectedId_)).toJson()));
        revoke_->setEnabled(true);
        return;
    }
}

QStringList LocalMcpSettingsDialog::checkedValues(const QListWidget *list) const {
    QStringList result;
    for (int row = 0; row < list->count(); ++row) {
        const auto *item = list->item(row);
        if (item->checkState() == Qt::Checked) result.append(item->data(Qt::UserRole).toString());
    }
    return result;
}

void LocalMcpSettingsDialog::saveClient() {
    if (!service_) return;
    QString error;
    if (selectedId_.isEmpty()) {
        const QString id = service_->addClient(label_->text(), checkedValues(tools_), checkedValues(boards_), &error);
        if (!id.isEmpty()) selectedId_ = id;
    } else {
        service_->updateClient(selectedId_, label_->text(), checkedValues(tools_), checkedValues(boards_), &error);
    }
    if (!error.isEmpty()) status_->setText(error);
    else {
        refreshClients();
        refreshState();
    }
}

void LocalMcpSettingsDialog::revokeClient() {
    if (!service_ || selectedId_.isEmpty()) return;
    QString error;
    if (!service_->revokeClient(selectedId_, &error)) status_->setText(error);
    else {
        selectedId_.clear();
        refreshClients();
        refreshState();
    }
}
