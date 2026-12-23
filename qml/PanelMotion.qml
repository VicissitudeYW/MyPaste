// input: Shared motion preference and control presentation targets.
// output: Interruptible paint-only transitions with synchronous reduced-motion endpoints.
// pos: Quick control surfaces and non-blocking popup reveals.
// update: Keep qml/README.md and tests/quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic

QtObject {
    component Tint: ColorAnimation {
        id: tint
        required property bool motionEnabled
        required property color destination
        property color value
        property bool ready: false
        target: tint
        property: "value"
        duration: 100
        easing.type: Easing.OutCubic
        function sync(animate) {
            stop()
            to = destination
            if (animate && value !== destination) start()
            else value = destination
        }
        onDestinationChanged: if (ready) sync(motionEnabled)
        onMotionEnabledChanged: if (ready && !motionEnabled) sync(false)
        Component.onCompleted: { sync(false); ready = true }
    }

    component Amount: NumberAnimation {
        id: amount
        required property bool motionEnabled
        required property real destination
        property real value
        property bool ready: false
        target: amount
        property: "value"
        duration: 100
        easing.type: Easing.OutCubic
        function sync(animate) {
            stop()
            to = destination
            if (animate && value !== destination) start()
            else value = destination
        }
        onDestinationChanged: if (ready) sync(motionEnabled)
        onMotionEnabledChanged: if (ready && !motionEnabled) sync(false)
        Component.onCompleted: { sync(false); ready = true }
    }

    component Surface: Rectangle {
        id: surface
        required property var paletteTokens
        required property color fillColor
        property real outlineWidth: 0
        property bool pressed: false
        readonly property bool motionEnabled: paletteTokens.motionEnabled && !paletteTokens.highContrast
        color: fillTint.value
        border.width: outline.value
        border.color: paletteTokens.accent
        scale: compression.value
        Tint {
            id: fillTint
            motionEnabled: surface.motionEnabled
            destination: surface.fillColor
        }
        Amount {
            id: outline
            motionEnabled: surface.motionEnabled
            destination: surface.outlineWidth
        }
        Amount {
            id: compression
            motionEnabled: surface.motionEnabled
            destination: motionEnabled && surface.pressed ? 0.96 : 1
            duration: surface.pressed ? 65 : 115
        }
    }

    component Field: Rectangle {
        id: field
        required property var paletteTokens
        required property bool focused
        radius: 6
        color: paletteTokens.searchBackground
        border.color: stroke.value
        Tint {
            id: stroke
            motionEnabled: field.paletteTokens.motionEnabled && !field.paletteTokens.highContrast
            destination: field.focused ? field.paletteTokens.accent : field.paletteTokens.cardBorder
        }
    }

    component Action: Button {
        id: action
        required property var paletteTokens
        hoverEnabled: true
        background: Surface {
            implicitWidth: 100
            implicitHeight: 40
            paletteTokens: action.paletteTokens
            pressed: action.down
            fillColor: action.checked || action.highlighted ? action.palette.dark
                : action.down ? action.palette.mid
                : action.hovered && !paletteTokens.highContrast ? Qt.tint(action.palette.button, paletteTokens.toolbarHover)
                : action.palette.button
            outlineWidth: action.visualFocus ? 2 : paletteTokens.highContrast ? 1 : 0
            border.color: action.visualFocus ? action.palette.highlight : action.palette.windowText
        }
    }

    component Reveal: NumberAnimation {
        id: transition
        required property var popup
        readonly property bool showing: popup.visible
        readonly property bool allowed: popup.motionEnabled
        property real value: 0
        target: transition
        property: "value"
        to: 1
        duration: 120
        easing.type: Easing.OutCubic
        onShowingChanged: {
            stop()
            if (!showing) value = 0
            else if (allowed) start()
            else value = 1
        }
        onAllowedChanged: if (!allowed && showing) {
            stop()
            value = 1
        }
    }

    component Hint: ToolTip {
        id: hint
        required property var paletteTokens
        required property bool requested
        readonly property bool motionEnabled: paletteTokens.motionEnabled && !paletteTokens.highContrast

        visible: requested || fade.value > 0
        opacity: fade.value
        implicitWidth: Math.min(320, implicitContentWidth + leftPadding + rightPadding)
        Amount {
            id: fade
            motionEnabled: hint.motionEnabled
            destination: hint.requested && hint.visible ? 1 : 0
            duration: hint.requested ? 120 : 90
        }
        padding: 8
        leftPadding: 10
        rightPadding: 10
        topPadding: 5
        bottomPadding: 5
        font.family: paletteTokens.uiFontFamily
        font.pixelSize: paletteTokens.smallSize
        font.weight: Font.Medium
        contentItem: Text {
            objectName: hint.objectName + "Text"
            text: hint.text
            textFormat: Text.PlainText
            font: hint.font
            color: hint.paletteTokens.tooltipInk
            wrapMode: Text.Wrap
        }
        background: Rectangle {
            radius: 8
            color: hint.paletteTokens.tooltipSurface
            border.width: hint.paletteTokens.highContrast ? 1 : 0.75
            border.color: hint.paletteTokens.tooltipBorder
        }
    }

    component AnimatedPopup: Popup {
        id: animatedPopup
        required property bool motionEnabled
        opacity: reveal.value
        Reveal { id: reveal; popup: animatedPopup }
    }

    component AnimatedDialog: Dialog {
        id: animatedDialog
        required property bool motionEnabled
        opacity: reveal.value
        Reveal { id: reveal; popup: animatedDialog }
    }

    component AnimatedMenu: Menu {
        id: animatedMenu
        required property bool motionEnabled
        opacity: reveal.value
        Reveal { id: reveal; popup: animatedMenu }
    }
}
