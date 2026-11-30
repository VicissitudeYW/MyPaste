// input: Host theme and an installed Quick-only font family.
// output: Shared dimensions, typography and base surface colors.
// pos: P02a presentation foundation; toolbar/type variants follow separately.
// update: Keep qml/README.md in sync.
import QtQuick

QtObject {
    property bool dark: false
    property string uiFontFamily: ""
    readonly property int shadowInset: 8
    readonly property int panelRadius: 28
    readonly property int panelPadding: 18
    readonly property int groupGap: 14
    readonly property int cardWidth: 238
    readonly property int cardRadius: 18
    readonly property int smallSize: 12
    readonly property int bodySize: 14
    readonly property int titleSize: 16
    readonly property int brandSize: 18
    readonly property real bodyLineHeight: 1.3
    readonly property color surface: dark ? "#f02b2b30" : "#edf2f2f5"
    readonly property color surfaceBorder: dark ? "#38ffffff" : "#cfffffff"
    readonly property color card: dark ? "#35353b" : "#ffffff"
    readonly property color cardBorder: dark ? "#5c5c65" : "#d7d7dd"
    readonly property color ink: dark ? "#f6f6f8" : "#26262c"
    readonly property color muted: dark ? "#bdbdc6" : "#60606c"
    readonly property color accent: dark ? "#62adff" : "#0076e8"
    readonly property color control: dark ? "#45454c" : "#e2e2e8"
    readonly property color error: dark ? "#ffb4b8" : "#a22735"
}
