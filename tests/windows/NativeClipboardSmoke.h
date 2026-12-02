// input: Explicit system-enabled isolated profile and a selected application host.
// output: Cross-process native MIME readback and persisted synthetic history checks.
// pos: Windows test-build entry points, independent of desktop keyboard acceptance.
// update: Keep tests/windows/README.md and the P02 verification report in sync.
#pragma once
#include <QString>
int runNativeClipboardSmoke(const QString &uiHost);
int runNativeClipboardReadback();
