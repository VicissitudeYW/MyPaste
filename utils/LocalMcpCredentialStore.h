// input: RuntimeProfile identity and one complete MCP authorization document.
// output: Private credential storage and the shared local IPC server name.
// pos: QtCore-only persistence boundary shared by the app and stdio bridge.
// update: Keep utils/README.md and mcp/README.md in sync.
#ifndef MPASTE_LOCALMCPCREDENTIALSTORE_H
#define MPASTE_LOCALMCPCREDENTIALSTORE_H

#include <QJsonObject>
#include <QString>

namespace LocalMcpCredentialStore {
QString storagePath();
QString serverName();
bool load(QJsonObject *document, QString *error = nullptr);
bool save(const QJsonObject &document, QString *error = nullptr);
}

#endif
