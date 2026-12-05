// input: ScrollBar activity/policy and the shared motion preference.
// output: Basic scrollbar visuals with a preference-aware delayed fade.
// pos: Reusable Quick scrollbar retaining Basic geometry and interaction.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic as Basic

Basic.ScrollBar {
    id: control
    property bool motionEnabled: false
    readonly property bool thumbActive: policy === Basic.ScrollBar.AlwaysOn
        || (active && size < 1.0)

    // Keep Basic's thumb, palette, high-contrast background and input handling.
    // An independently controlled group can be stopped during its pause or fade.
    function updateOpacity() {
        if (!contentItem || !fade) return
        fade.stop()
        if (thumbActive)
            contentItem.opacity = 0.75
        else if (motionEnabled)
            fade.restart()
        else
            contentItem.opacity = 0
    }
    onThumbActiveChanged: updateOpacity()
    onMotionEnabledChanged: {
        if (!motionEnabled && fade) {
            fade.stop()
            if (contentItem) contentItem.opacity = thumbActive ? 0.75 : 0
        }
    }
    Component.onCompleted: {
        fade.stop()
        contentItem.transitions = []
        contentItem.states = []
        contentItem.opacity = thumbActive ? 0.75 : 0
    }

    SequentialAnimation {
        id: fade
        PauseAnimation { duration: 450 }
        NumberAnimation {
            target: control.contentItem
            property: "opacity"
            to: 0
            duration: 200
        }
    }
}
