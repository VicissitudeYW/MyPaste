// input: QuickPanelVisibilityPolicy.h.
// output: Deterministic delayed-hide decisions for one Quick panel display cycle.
// pos: Quick host policy implementation.
// update: Keep quick/README.md in sync.
#include "QuickPanelVisibilityPolicy.h"

namespace QuickPanelVisibilityPolicy {
bool shouldHideAfterInactive(bool activatedThisShow, bool applicationActive) {
    return activatedThisShow && !applicationActive;
}

bool isCurrentShowCycle(quint64 capturedCycle, quint64 currentCycle) {
    return capturedCycle == currentCycle;
}
}
