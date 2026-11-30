// input: Explicit startup arguments and compile-time Quick availability.
// output: Validated Widgets/Quick selection or a diagnostic before GUI startup.
// pos: QtCore-only application host selector declaration.
// update: Keep app/README.md and host-selection contracts in sync.
#pragma once
#include <QStringList>
QString selectUiHost(const QStringList &,bool,QString *);
