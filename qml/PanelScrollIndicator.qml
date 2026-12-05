// input: ScrollIndicator activity and the shared motion preference.
// output: Basic indicator visuals with a preference-aware delayed fade.
// pos: Reusable Quick indicator for existing filter popup lists.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic as Basic

Basic.ScrollIndicator {
    id: control
    property bool motionEnabled: false

    function updateOpacity() {
        if (!contentItem || !fade) return
        fade.stop()
        if (active)
            contentItem.opacity = 0.75
        else if (motionEnabled)
            fade.restart()
        else
            contentItem.opacity = 0
    }
    onActiveChanged: updateOpacity()
    onMotionEnabledChanged: {
        if (!motionEnabled && fade) {
            fade.stop()
            if (contentItem) contentItem.opacity = active ? 0.75 : 0
        }
    }
    Component.onCompleted: {
        fade.stop()
        contentItem.transitions = []
        contentItem.states = []
        contentItem.opacity = active ? 0.75 : 0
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
