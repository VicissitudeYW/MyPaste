// input: Host theme and an installed Quick-only font family.
// output: Shared dimensions, typography and base surface colors.
// pos: Quick presentation foundation, toolbar and type-card palette.
// update: Keep qml/README.md in sync.
import QtQuick

QtObject {
    property bool dark: false
    property string uiFontFamily: ""
    property bool motionEnabled: false
    readonly property int shadowInset: 8
    readonly property int panelRadius: 28
    readonly property int panelPadding: 18
    readonly property int groupGap: 14
    readonly property int cardWidth: 238
    readonly property int cardMinimumWidth: 184
    readonly property int cardRadius: 18
    readonly property int cardSectionGap: 8
    readonly property int cardContentGap: 10
    readonly property int smallSize: 12
    readonly property int bodySize: 14
    readonly property int titleSize: 16
    readonly property int brandSize: 18
    // Local visual comparison values, not measurements of proprietary UI.
    readonly property int toolbarHeight: 36
    readonly property int toolbarPillHeight: 32
    readonly property int toolbarIconSize: 18
    readonly property int toolbarGap: 8
    readonly property int searchMaximumWidth: 280
    readonly property real bodyLineHeight: 1.3
    readonly property real disabledOpacity: 0.4
    readonly property color surface: dark ? "#f02b2b30" : "#edf2f2f5"
    readonly property color surfaceBorder: dark ? "#38ffffff" : "#cfffffff"
    readonly property color card: dark ? "#35353b" : "#ffffff"
    readonly property color cardBorder: dark ? "#5c5c65" : "#d7d7dd"
    readonly property color note: dark ? "#3c392f" : "#fff4d0"
    readonly property color richNote: dark ? "#35313e" : "#f3effc"
    readonly property color wechatCard: dark ? "#185A38" : "#D9F4E1"
    readonly property color wechatInk: dark ? "#F4F8F5" : "#173823"
    readonly property color wechatMuted: dark ? "#DCEBE0" : "#315B40"
    readonly property color cardHover: dark ? "#12ffffff" : "#08000000"
    readonly property color previewWell: dark ? "#25252b" : "#ebedf0"
    readonly property color ink: dark ? "#f6f6f8" : "#26262c"
    readonly property color muted: dark ? "#bdbdc6" : "#60606c"
    readonly property color accent: dark ? "#62adff" : "#0076e8"
    readonly property color control: dark ? "#45454c" : "#e2e2e8"
    readonly property color navigationSelected: dark ? "#20ffffff" : "#14000000"
    readonly property color toolbarHover: dark ? "#14ffffff" : "#0b000000"
    readonly property color toolbarPressed: dark ? "#30ffffff" : "#24000000"
    readonly property color searchBackground: dark ? "#2cffffff" : "#80ffffff"
    readonly property color error: dark ? "#ffb4b8" : "#a22735"
}
