// input: Explicit system-enabled isolated profile and a selected application host.
// output: Cross-process native MIME readback and persisted synthetic history checks.
// pos: Windows test-build entry points, independent of desktop keyboard acceptance.
// update: Keep tests/windows/README.md and the P02 verification report in sync.
#pragma once
#include <QString>
#include <QStringList>
bool parseP02f5HistoryMarkerArguments(const QStringList &arguments, bool smokeEnabled,
                                     QString *marker, QString *error);
int runNativeClipboardSmoke(const QString &uiHost, const QString &historyMarker = {});
int runNativeClipboardReadback();
