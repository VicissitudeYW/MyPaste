// input: An explicit isolated Windows profile and a test-enabled application.
// output: Synthetic manual samples/settings, and a separately invoked startup clipboard seed.
// pos: Test-only manual acceptance preparation; no production startup dependency.
// update: Keep tests/windows/README.md and tools/windows/manual.ps1 in sync.
#ifndef MPASTE_MANUALPASTEPROFILE_H
#define MPASTE_MANUALPASTEPROFILE_H
#include <QString>
namespace ManualPasteProfile {
bool prepare(QString *error);
bool publishStartupSeed(QString *error);
}
#endif
