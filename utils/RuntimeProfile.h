// input: Explicit command-line arguments before Qt application/service startup.
// output: Opt-in test paths, clipboard/manual-desktop permissions and isolated IPC identity.
// pos: QtCore-only startup boundary shared by the entry point and settings.
// update: Keep utils/README.md and profile regression coverage in sync.
#ifndef MPASTE_RUNTIMEPROFILE_H
#define MPASTE_RUNTIMEPROFILE_H

#include <QString>
#include <QStringList>

namespace RuntimeProfile {
bool configure(const QStringList &arguments, QString *error);
bool isTest();
bool isInteractive();
bool desktopIntegrationEnabled();
bool systemClipboardEnabled();
QString rootDir();
QString dataDir();
QString logDir();
QString settingsFile();
QString instanceId();
}

#endif
