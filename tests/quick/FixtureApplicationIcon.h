// input: A synthetic source application identity used by Quick visual fixtures.
// output: A test-only application icon resolved from the host platform or bundled resources.
// pos: Quick contract fixture support.
// update: Keep tests/quick/README.md and the matching visual slice report in sync.
#pragma once

#include <QPixmap>
#include <QString>

QPixmap fixtureApplicationIcon(const QString &sourceApp);
