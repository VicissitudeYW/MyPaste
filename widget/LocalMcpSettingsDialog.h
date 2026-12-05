// input: Shared local MCP service and host-supplied board display names.
// output: Modeless local client grant management shared by Widgets and Quick.
// pos: Widget presentation of application-owned MCP permissions.
// update: Keep widget/README.md and translations/README.md in sync.
#pragma once

#include <QDialog>
#include <QMap>
#include <QPointer>

class LocalMcpService;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

class LocalMcpSettingsDialog final : public QDialog {
    Q_OBJECT
public:
    explicit LocalMcpSettingsDialog(LocalMcpService *service,
        const QMap<QString, QString> &boardTitles = {}, QWidget *parent = nullptr);
    static void showFor(LocalMcpService *service,
        const QMap<QString, QString> &boardTitles = {}, QWidget *parent = nullptr);

private:
    void refreshState();
    void refreshClients();
    void loadSelection();
    void newClient();
    void saveClient();
    void revokeClient();
    QStringList checkedValues(const QListWidget *list) const;

    QPointer<LocalMcpService> service_;
    QCheckBox *enabled_;
    QLabel *status_;
    QListWidget *clients_;
    QLineEdit *label_;
    QListWidget *tools_;
    QListWidget *boards_;
    QPlainTextEdit *configuration_;
    QPushButton *revoke_;
    QString selectedId_;
};
