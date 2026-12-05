// input: Shared application boards, sealed client grants and private local JSON-RPC frames.
// output: Default-off MCP discovery and source-checked search, text and alias tools.
// pos: Application service; all authorization and board access stay on the GUI thread.
// update: Keep app/README.md and the isolated MCP contracts in sync.
#ifndef MPASTE_LOCAL_MCP_SERVICE_H
#define MPASTE_LOCAL_MCP_SERVICE_H

#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <memory>

class ClipboardApplication;

class LocalMcpService : public QObject {
    Q_OBJECT

public:
    explicit LocalMcpService(ClipboardApplication *application, QObject *parent = nullptr);
    ~LocalMcpService() override;

    bool isEnabled() const;
    bool isListening() const;
    QString lastError() const;
    QVariantList clients() const;
    bool setEnabled(bool enabled, QString *error = nullptr);
    QString addClient(const QString &label, const QStringList &tools,
                      const QStringList &boards, QString *error = nullptr);
    bool updateClient(const QString &id, const QString &label,
                      const QStringList &tools, const QStringList &boards,
                      QString *error = nullptr);
    bool revokeClient(const QString &id, QString *error = nullptr);
    QJsonObject bridgeConfiguration(const QString &id) const;

signals:
    void stateChanged();
    void clientsChanged();

private:
    class Private;
    std::unique_ptr<Private> d_;
};

#endif
