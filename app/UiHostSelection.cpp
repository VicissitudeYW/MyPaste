// input: Explicit startup arguments and compile-time Quick availability.
// output: Validated host choice before settings, logger, IPC or GUI startup.
// pos: QtCore-only startup selector.
// update: Keep app/README.md in sync.
#include "UiHostSelection.h"
QString selectUiHost(const QStringList &arguments,bool quick,QString *error) {
    if(error) error->clear();
    QString selected="widgets"; bool seen=false;
    const auto fail=[&](const QString &message) { if(error) *error=message; return QString(); };
    for(int i=1;i<arguments.size();++i) {
        const auto &arg=arguments[i];
        if(arg=="--ui") return fail("Use --ui=widgets or --ui=quick");
        if(!arg.startsWith("--ui=")) continue;
        if(seen) return fail("--ui can only be specified once");
        seen=true; selected=arg.mid(5);
        if(selected!="widgets" && selected!="quick") return fail("Unknown UI host: "+selected);
    }
    if(selected=="quick" && !quick) return fail("Qt Quick UI is not built; use --ui=widgets or build with MPASTE_ENABLE_QUICK_UI=ON");
    if(selected=="quick" && (arguments.contains("--fixture-smoke") || arguments.contains("--prepare-manual-profile")))
        return fail("Widgets fixture/preparation does not accept --ui=quick");
    return selected;
}
