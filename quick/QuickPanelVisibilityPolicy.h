// input: Quick panel display-cycle state and Qt application activity.
// output: Pure decisions for whether a delayed inactive-state hide is still valid.
// pos: Quick host policy; keeps activation timing deterministic in contract tests.
// update: Keep quick/README.md in sync.
#pragma once

#include <QtGlobal>

namespace QuickPanelVisibilityPolicy {
bool shouldHideAfterInactive(bool activatedThisShow, bool applicationActive);
bool isCurrentShowCycle(quint64 capturedCycle, quint64 currentCycle);
}
