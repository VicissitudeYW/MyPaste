// input: Isolated test profile and optional compiled Quick host.
// output: Shared-application contracts and bounded real-main startup smoke entry points.
// pos: Test-only entry declarations; no system clipboard permission.
// update: Keep tests/quick/README.md and P02 verification in sync.
#pragma once
int runApplicationContracts();
void prepareApplicationContractFonts();
#ifdef MPASTE_ENABLE_QUICK_UI
class QApplication;
class ClipboardApplication;
class QuickPanelHost;
void startQuickHostSmoke(QApplication &,ClipboardApplication &,QuickPanelHost &);
#endif
