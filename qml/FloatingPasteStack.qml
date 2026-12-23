import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Window {
    id: stack
    objectName: "floatingPasteStack"
    required property var host
    required property var tokens
    transientParent: null
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus
    title: qsTr("MyPaste 粘贴队列")
    color: "transparent"
    width: 334
    height: 238
    visible: false
    property bool positioned: false
    property bool dismissing: false
    readonly property bool hasError: !!host.statusIsError && !!host.status
    Connections {
        target: stack.tokens
        function onMotionEnabledChanged() {
            if (stack.tokens.motionEnabled) return
            opacityAnimation.stop()
            stack.opacity = stack.visible && !stack.dismissing ? 1 : 0
            if (stack.dismissing) stack.hide()
        }
    }
    function present() {
        const wasVisible = visible
        opacityAnimation.stop()
        dismissing = false
        const area = host.availableWorkArea
        if (area && area.width > 0 && area.height > 0) {
            if (!positioned || x + width < area.x || x > area.x + area.width || y < area.y || y > area.y + area.height - 32) {
                x = area.x + Math.max(0, area.width - width - 20)
                y = area.y + 20
                positioned = true
            }
        }
        if (!tokens.motionEnabled) {
            opacity = 1
            show()
            return
        }
        if (!wasVisible) opacity = 0
        show()
        if (opacity >= 0.999) {
            opacity = 1
            return
        }
        opacityAnimation.to = 1
        opacityAnimation.start()
    }
    function dismiss() {
        opacityAnimation.stop()
        dismissing = true
        if (!tokens.motionEnabled || !visible) {
            opacity = 0
            hide()
            return
        }
        opacityAnimation.to = 0
        opacityAnimation.start()
    }
    function dismissAndClear() {
        host.clearPasteStack()
        dismiss()
    }
    onClosing: function(event) {
        event.accepted = false
        dismissAndClear()
    }
    NumberAnimation {
        id: opacityAnimation
        target: stack
        property: "opacity"
        duration: stack.host.motionDuration
        easing.type: Easing.OutCubic
        onFinished: {
            if (stack.dismissing && stack.opacity <= 0.001) {
                stack.opacity = 0
                stack.hide()
            }
        }
    }
    component Action: PanelMotion.Action {
        id: action
        paletteTokens: stack.tokens
        implicitWidth: Math.max(26, implicitContentWidth + 14)
        implicitHeight: 27
        horizontalPadding: 5
        font.family: stack.tokens.uiFontFamily
        font.pixelSize: stack.tokens.smallSize
        opacity: enabled ? 1 : stack.tokens.disabledOpacity
        contentItem: Text {
            text: action.text
            font: action.font
            color: action.highlighted ? stack.tokens.highlightedText : stack.tokens.ink
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: PanelMotion.Surface {
            paletteTokens: stack.tokens
            pressed: action.down
            radius: 8
            fillColor: action.highlighted ? stack.tokens.accent : action.hovered ? stack.tokens.toolbarHover : stack.tokens.control
            outlineWidth: stack.tokens.highContrast ? 1 : 0
            border.color: stack.tokens.ink
        }
    }
    Rectangle {
        anchors.fill: parent
        objectName: "floatingStackSurface"
        color: stack.tokens.stackSurface
        radius: stack.tokens.stackRadius
        border.color: stack.tokens.stackSurfaceBorder
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: stack.tokens.stackPadding
            spacing: 7
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    objectName: "floatingStackTitle"
                    text: qsTr("粘贴队列  %1").arg(stack.host.pasteStackCount || 0)
                    color: stack.tokens.ink
                    font.family: stack.tokens.uiFontFamily
                    font.weight: Font.Medium
                    font.pixelSize: stack.tokens.titleSize
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.SizeAllCursor
                        onPressed: stack.startSystemMove()
                    }
                }
                Action {
                    objectName: "floatingCollect"
                    text: stack.host.pasteStackCollecting ? qsTr("停止收集") : qsTr("开始收集")
                    highlighted: !!stack.host.pasteStackCollecting
                    enabled: !stack.host.capturePaused
                    onClicked: stack.host.setPasteStackCollecting(!stack.host.pasteStackCollecting)
                }
                Action { text: "−"; Accessible.name: qsTr("隐藏并保留队列"); onClicked: stack.dismiss() }
                Action { text: "×"; Accessible.name: qsTr("关闭并清空队列"); onClicked: stack.dismissAndClear() }
            }
            Label {
                Layout.fillWidth: true
                text: stack.host.capturePaused ? stack.host.captureStatus : stack.hasError ? stack.host.status
                    : stack.host.pasteStackCollecting ? qsTr("继续复制，新内容将按顺序加入") : qsTr("拖出条目，或在目标窗口逐项粘贴")
                elide: Text.ElideRight
                textFormat: Text.PlainText
                color: stack.tokens.muted
                font.family: stack.tokens.uiFontFamily
                font.pixelSize: stack.tokens.smallSize
            }
            ListView {
                id: entries
                objectName: "floatingStackList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 1
                clip: true
                spacing: 3
                model: stack.host.pasteStackModel || null
                boundsBehavior: Flickable.StopAtBounds
                remove: Transition {
                    enabled: stack.tokens.motionEnabled
                    NumberAnimation { property: "opacity"; to: 0; duration: 90 }
                    NumberAnimation { property: "x"; to: -18; duration: 90; easing.type: Easing.OutCubic }
                }
                displaced: Transition {
                    enabled: stack.tokens.motionEnabled
                    NumberAnimation { property: "y"; duration: 130; easing.type: Easing.OutCubic }
                }
                delegate: Rectangle {
                    id: row
                    required property int index
                    required property string entryId
                    required property string name
                    required property string previewText
                    width: entries.width
                    height: stack.tokens.stackFloatingRowHeight
                    radius: stack.tokens.stackRowRadius
                    color: index === 0 ? stack.tokens.navigationSelected : stack.tokens.previewWell
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 3
                        Label {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: stack.tokens.ink
                            font.family: stack.tokens.uiFontFamily
                            verticalAlignment: Text.AlignVCenter
                            text: "  " + (row.index + 1) + "   " + (row.previewText || row.name).slice(0, 160).replace(/\s+/g, " ")
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.pixelSize: stack.tokens.bodySize
                            MouseArea {
                                id: dragHandle
                                anchors.fill: parent
                                cursorShape: Qt.OpenHandCursor
                                property point origin
                                property bool sent: false
                                onPressed: function(mouse) { origin = Qt.point(mouse.x, mouse.y); sent = false }
                                onPositionChanged: function(mouse) {
                                    if (!pressed || sent || Math.abs(mouse.x - origin.x) + Math.abs(mouse.y - origin.y) <= Qt.styleHints.startDragDistance) return
                                    sent = true
                                    const stableId = row.entryId
                                    Qt.callLater(function() {
                                        if (dragHandle && dragHandle.pressed && row.entryId === stableId)
                                            stack.host.startNativePasteStackEntryDrag(stableId, dragHandle)
                                    })
                                }
                            }
                        }
                        Action { text: "↑"; enabled: row.index > 0; Accessible.name: qsTr("上移"); onClicked: stack.host.movePasteStackEntry(row.index, row.index - 1) }
                        Action { text: "↓"; enabled: row.index + 1 < entries.count; Accessible.name: qsTr("下移"); onClicked: stack.host.movePasteStackEntry(row.index, row.index + 1) }
                    }
                }
                Label {
                    anchors.centerIn: parent
                    visible: entries.count === 0
                    text: stack.host.pasteStackCanUndo ? qsTr("已全部处理，可撤销") : qsTr("队列为空")
                    color: stack.tokens.muted
                    font.family: stack.tokens.uiFontFamily
                    font.pixelSize: stack.tokens.bodySize
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                Action {
                    text: [qsTr("跟随设置"), qsTr("纯文本"), qsTr("原格式")][stack.host.stackTextMode || 0]
                    onClicked: stack.host.stackTextMode = (stack.host.stackTextMode + 1) % 3
                }
                Action { text: qsTr("逆序"); enabled: entries.count > 1; onClicked: stack.host.reversePasteStack() }
                Action { text: qsTr("撤销"); enabled: !!stack.host.pasteStackCanUndo; onClicked: stack.host.undoPasteStackConsumption() }
                Action { text: qsTr("全部"); enabled: entries.count > 0 && !!stack.host.autoPasteEnabled; onClicked: stack.host.pasteAllFromStack() }
                Action {
                    objectName: "floatingNext"
                    Layout.fillWidth: true
                    highlighted: true
                    text: stack.host.autoPasteEnabled ? qsTr("贴下一项") : qsTr("复制下一项")
                    enabled: entries.count > 0
                    onClicked: stack.host.pasteNextFromStack()
                }
            }
        }
    }
}
