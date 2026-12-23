import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedPopup {
    id: settings
    objectName: "motionSettings"
    required property var host
    required property var tokens
    required property bool motionSupported
    property Item returnFocusItem: null
    signal restoreFocusRequested(var previousFocus)
    readonly property int currentStyle: host.panelAnimationStyle ?? 1
    readonly property int milliseconds: host.motionDuration ?? 180
    readonly property bool interactions: host.interactionMotion !== false
    readonly property bool canPreview: motionSupported && currentStyle !== 0 && visible
    property bool saveFailed: false
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize
    motionEnabled: tokens.motionEnabled
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    anchors.centerIn: parent
    width: Math.max(1, Math.min(416, parent.width - 16))
    height: Math.max(1, Math.min(body.implicitHeight + 2 * padding, parent.height - 16))
    padding: Math.min(tokens.formRelaxedPadding, width / 12, parent.height / 10)
    background: Rectangle {
        objectName: "motionSettingsSurface"
        radius: settings.tokens.formRadius
        color: settings.tokens.formSurface
        border.color: settings.tokens.formSurfaceBorder
    }
    function save(style, duration, feedback, replay) {
        saveFailed = !host.setPanelMotion(style, duration, feedback)
        if (saveFailed) Qt.callLater(function() { settings.reveal(notice) })
        if (!saveFailed && replay && canPreview) preview.restart()
    }
    function reveal(control) {
        const top = control.mapToItem(body, 0, 0).y
        viewport.contentY = Math.max(0, Math.min(top, Math.max(viewport.contentY, top + control.height - viewport.height)))
    }
    onOpened: {
        saveFailed = false
        viewport.contentY = 0
        done.forceActiveFocus(Qt.PopupFocusReason)
    }
    onClosed: {
        const previous = returnFocusItem
        returnFocusItem = null
        restoreFocusRequested(previous)
    }
    onCanPreviewChanged: if (!canPreview && preview) {
        preview.stop()
        sample.opacity = 1
    }

    component Option: Button {
        id: choice
        property bool selected: false
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        implicitWidth: 64
        implicitHeight: 30
        padding: 4
        hoverEnabled: true
        opacity: enabled ? 1 : settings.tokens.disabledOpacity
        Accessible.checked: selected
        contentItem: Text {
            text: choice.text
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.family: settings.tokens.uiFontFamily
            font.pixelSize: settings.tokens.bodySize
            font.weight: choice.selected ? Font.DemiBold : Font.Medium
            color: choice.selected && settings.tokens.highContrast
                ? settings.tokens.highlightedText : settings.tokens.ink
        }
        background: PanelMotion.Surface {
            paletteTokens: settings.tokens
            radius: 9
            pressed: choice.down
            fillColor: choice.selected ? (settings.tokens.highContrast ? settings.tokens.accent
                : Qt.tint(settings.tokens.card, Qt.alpha(settings.tokens.accent, 0.16)))
                : choice.down ? settings.tokens.toolbarPressed
                : choice.hovered ? settings.tokens.toolbarHover : settings.tokens.previewWell
            outlineWidth: choice.visualFocus ? 2 : choice.selected || settings.tokens.highContrast ? 1 : 0
            border.color: choice.visualFocus ? settings.tokens.ink : settings.tokens.accent
        }
        onActiveFocusChanged: if (activeFocus) settings.reveal(choice)
    }
    component Caption: Label {
        Layout.fillWidth: true
        color: settings.tokens.muted
        font.family: settings.tokens.uiFontFamily
        font.pixelSize: settings.tokens.smallSize
        elide: Text.ElideRight
    }
    contentItem: Flickable {
        id: viewport
        clip: true
        contentWidth: width
        contentHeight: body.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: PanelScrollBar {
            motionEnabled: settings.motionEnabled
            policy: viewport.contentHeight > viewport.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
        }
        ColumnLayout {
            id: body
            width: Math.max(1, viewport.width - (viewport.contentHeight > viewport.height ? 12 : 0))
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Caption {
                    text: qsTr("动效设置")
                    font.pixelSize: settings.tokens.brandSize
                    font.weight: Font.DemiBold
                    color: settings.tokens.ink
                }
                Option {
                    id: done
                    objectName: "motionDone"
                    Layout.fillWidth: false
                    text: qsTr("完成")
                    onClicked: settings.close()
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 48
                    color: settings.tokens.previewWell
                    radius: 10
                    clip: true
                    Row {
                        id: sample
                        objectName: "motionPreviewSample"
                        anchors.centerIn: parent
                        spacing: 5
                        scale: settings.currentStyle === 3 ? 0.96 + 0.04 * opacity : 1
                        transformOrigin: Item.Bottom
                        transform: Translate { y: settings.currentStyle === 2 ? 8 * (1 - sample.opacity) : 0 }
                        Repeater {
                            model: [settings.tokens.accent, "#ec9147", "#43a584"]
                            delegate: Rectangle {
                                required property color modelData
                                radius: 5
                                width: 41
                                height: 30
                                color: settings.tokens.card
                                border.color: settings.tokens.cardBorder
                                Rectangle {
                                    x: 4; y: 4; width: 33; height: 8; radius: 2
                                    color: settings.tokens.highContrast ? settings.tokens.accent : parent.modelData
                                }
                                Rectangle { x: 5; y: 17; width: 24; height: 2; color: settings.tokens.muted }
                                Rectangle { x: 5; y: 22; width: 14; height: 2; color: settings.tokens.muted }
                            }
                        }
                        SequentialAnimation {
                            id: preview
                            NumberAnimation { target: sample; property: "opacity"; to: 0; duration: settings.milliseconds; easing.type: Easing.OutCubic }
                            PauseAnimation { duration: 90 }
                            NumberAnimation { target: sample; property: "opacity"; to: 1; duration: settings.milliseconds; easing.type: Easing.OutCubic }
                        }
                    }
                }
                Option {
                    objectName: "motionReplay"
                    Layout.fillWidth: false
                    enabled: settings.canPreview
                    text: qsTr("预览")
                    onClicked: preview.restart()
                }
            }
            Caption { text: qsTr("面板显示与隐藏") }
            GridLayout {
                Layout.fillWidth: true
                columns: body.width < 280 ? 2 : 4
                Repeater {
                    model: [qsTr("关闭"), qsTr("淡入淡出"), qsTr("轻滑"), qsTr("缩放")]
                    delegate: Option {
                        required property int index
                        required property string modelData
                        objectName: "motionStyle" + index
                        text: modelData
                        selected: index === settings.currentStyle
                        onClicked: settings.save(index, settings.milliseconds, settings.interactions, true)
                    }
                }
            }
            Caption { text: qsTr("动画时长 · %1 毫秒").arg(settings.milliseconds) }
            RowLayout {
                Layout.fillWidth: true
                enabled: settings.currentStyle !== 0
                Repeater {
                    model: [120, 180, 260]
                    delegate: Option {
                        required property int index
                        required property int modelData
                        objectName: "motionSpeed" + modelData
                        text: [qsTr("快捷"), qsTr("标准"), qsTr("舒缓")][index]
                        selected: settings.milliseconds === modelData
                        onClicked: settings.save(settings.currentStyle, modelData, settings.interactions, true)
                    }
                }
            }
            Switch {
                id: feedbackSwitch
                objectName: "motionInteractions"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                implicitHeight: 32
                text: qsTr("控件交互动效")
                hoverEnabled: true
                checked: settings.interactions
                enabled: settings.currentStyle !== 0
                opacity: enabled ? 1 : settings.tokens.disabledOpacity
                onActiveFocusChanged: if (activeFocus) settings.reveal(feedbackSwitch)
                onToggled: {
                    settings.save(settings.currentStyle, settings.milliseconds, checked, false)
                    if (settings.saveFailed) checked = Qt.binding(function() { return settings.interactions })
                }
                contentItem: Label {
                    rightPadding: 48
                    text: feedbackSwitch.text
                    elide: Text.ElideRight
                    color: settings.tokens.ink
                    font.pixelSize: settings.tokens.bodySize
                    verticalAlignment: Text.AlignVCenter
                }
                background: PanelMotion.Surface {
                    paletteTokens: settings.tokens
                    radius: 9
                    fillColor: feedbackSwitch.hovered ? settings.tokens.toolbarHover : "transparent"
                    outlineWidth: feedbackSwitch.visualFocus ? 2 : 0
                }
                indicator: PanelMotion.Surface {
                    paletteTokens: settings.tokens
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    width: 38
                    height: 22
                    radius: 11
                    pressed: feedbackSwitch.down
                    fillColor: feedbackSwitch.checked ? settings.tokens.accent : settings.tokens.control
                    outlineWidth: settings.tokens.highContrast ? 1 : 0
                    border.color: settings.tokens.ink
                    Rectangle {
                        x: thumbOffset.value
                        y: 3
                        width: 16
                        height: 16
                        radius: 8
                        color: settings.tokens.highContrast ? (feedbackSwitch.checked
                            ? settings.tokens.highlightedText : settings.tokens.ink) : "white"
                        PanelMotion.Amount {
                            id: thumbOffset
                            motionEnabled: settings.motionEnabled
                            destination: feedbackSwitch.checked ? 19 : 3
                        }
                    }
                }
            }
            Caption {
                id: notice
                visible: settings.saveFailed || !settings.motionSupported
                wrapMode: Text.Wrap
                elide: Text.ElideNone
                color: settings.saveFailed ? settings.tokens.error : settings.tokens.muted
                text: settings.saveFailed ? qsTr("设置未能保存，请重试。")
                    : qsTr("系统已减少动态效果，或当前使用软件渲染。偏好会保留，暂不播放动画。")
            }
        }
    }
}
