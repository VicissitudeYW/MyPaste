import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedDialog {
    id: root
    required property var paletteTokens
    required property var panelBridge
    required property var floatingStackItem
    required property real hostWidth
    required property real hostHeight
    required property bool shortPanel
    signal closedFocusRequested()

    motionEnabled: paletteTokens.motionEnabled
    objectName: "pasteStackDialog"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(520, hostWidth - 24)
    height: Math.min(430, hostHeight - 24)
    padding: shortPanel || narrow ? paletteTokens.stackCompactPadding : paletteTokens.stackPadding
    modal: true
    focus: true
    closePolicy: nativeEntryDragInProgress ? Popup.NoAutoClose
                                            : Popup.CloseOnEscape | Popup.CloseOnPressOutside

    readonly property bool narrow: width < 290
    property bool preserveQueueOnClose: false
    property bool nativeEntryDragInProgress: false

    function detach() {
        preserveQueueOnClose = true
        close()
        panelBridge.hidePanel()
        floatingStackItem.present()
    }

    function startEntryDrag(entryId, handle) {
        nativeEntryDragInProgress = true
        try {
            panelBridge.startNativePasteStackEntryDrag(entryId, handle)
        } finally {
            nativeEntryDragInProgress = false
        }
    }

    onAboutToShow: floatingStackItem.dismiss()
    onClosed: {
        if (!preserveQueueOnClose) panelBridge.clearPasteStack()
        preserveQueueOnClose = false
        closedFocusRequested()
    }

    background: Rectangle {
        objectName: "pasteStackDialogSurface"
        color: root.paletteTokens.stackSurface
        radius: root.paletteTokens.stackRadius
        border.color: root.paletteTokens.stackSurfaceBorder
    }

    component StackButton: PanelMotion.Action {
        paletteTokens: root.paletteTokens
        implicitWidth: Math.max(32, implicitContentWidth + leftPadding + rightPadding)
        implicitHeight: Math.max(28, implicitContentHeight + topPadding + bottomPadding)
        padding: 4
        horizontalPadding: 8
    }

    contentItem: ColumnLayout {
        spacing: root.shortPanel ? 4 : 8
        RowLayout {
            Layout.fillWidth: true
            Label {
                objectName: "pasteStackTitle"
                text: qsTr("Paste Stack（%1 项）").arg(root.panelBridge.pasteStackCount)
                color: root.paletteTokens.ink
                font.family: root.paletteTokens.uiFontFamily
                font.pixelSize: root.paletteTokens.titleSize
                font.weight: Font.Medium
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            StackButton {
                objectName: "reversePasteStackButton"
                text: qsTr("逆序")
                enabled: root.panelBridge.pasteStackCount > 1
                onClicked: root.panelBridge.reversePasteStack()
            }
            StackButton {
                objectName: "undoPasteStackButton"
                text: qsTr("撤销")
                enabled: root.panelBridge.pasteStackCanUndo
                onClicked: root.panelBridge.undoPasteStackConsumption()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            StackButton {
                objectName: "collectPasteStackButton"
                text: root.panelBridge.pasteStackCollecting ? qsTr("停止收集") : qsTr("开始收集")
                highlighted: root.panelBridge.pasteStackCollecting
                onClicked: {
                    if (root.panelBridge.pasteStackCollecting) {
                        root.panelBridge.setPasteStackCollecting(false)
                    } else if (root.panelBridge.setPasteStackCollecting(true)) {
                        root.detach()
                    }
                }
            }
            StackButton {
                objectName: "stackTextModeButton"
                text: [qsTr("跟随设置"), qsTr("纯文本"), qsTr("原格式")][root.panelBridge.stackTextMode || 0]
                onClicked: root.panelBridge.stackTextMode = (root.panelBridge.stackTextMode + 1) % 3
            }
            StackButton {
                objectName: "detachStackButton"
                text: qsTr("悬浮")
                onClicked: root.detach()
            }
        }
        ListView {
            id: pasteStackList
            objectName: "pasteStackList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: root.panelBridge.pasteStackModel
            currentIndex: count > 0 ? 0 : -1
            delegate: Rectangle {
                required property int index
                required property string entryId
                required property string name
                required property string previewText
                width: pasteStackList.width
                height: Math.max(48, rowLayout.implicitHeight + 8)
                radius: root.paletteTokens.stackRowRadius
                color: index === pasteStackList.currentIndex ? root.paletteTokens.navigationSelected : root.paletteTokens.control
                border.width: root.paletteTokens.highContrast && index === pasteStackList.currentIndex ? 2 : 1
                border.color: root.paletteTokens.highContrast && index === pasteStackList.currentIndex
                    ? root.paletteTokens.accent : root.paletteTokens.cardBorder
                RowLayout {
                    id: rowLayout
                    anchors.fill: parent
                    anchors.margins: 6
                    Rectangle {
                        visible: !!root.panelBridge.nativeItemDragEnabled
                        Layout.preferredWidth: 24
                        Layout.fillHeight: true
                        color: stackDragHandle.containsMouse ? root.paletteTokens.navigationSelected : "transparent"
                        radius: 4
                        border.width: root.paletteTokens.highContrast
                            ? (stackDragHandle.pressed ? 2 : stackDragHandle.containsMouse ? 1 : 0) : 0
                        border.color: root.paletteTokens.accent
                        Accessible.name: stackDragTip.text
                        PanelMotion.Hint {
                            id: stackDragTip
                            objectName: "pasteStackDragTip:" + entryId
                            paletteTokens: root.paletteTokens
                            requested: stackDragHandle.containsMouse && !stackDragHandle.pressed
                            delay: 600
                            text: qsTr("拖动条目到其他应用")
                        }
                        Text {
                            anchors.centerIn: parent
                            text: "⋮⋮"
                            color: root.paletteTokens.muted
                            font.family: root.paletteTokens.uiFontFamily
                        }
                        MouseArea {
                            id: stackDragHandle
                            objectName: "pasteStackDragHandle:" + entryId
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton
                            hoverEnabled: true
                            preventStealing: true
                            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                            property point pressPosition: Qt.point(0, 0)
                            property string pressedEntryId: ""
                            onPressed: function(mouse) {
                                pressPosition = Qt.point(mouse.x, mouse.y)
                                pressedEntryId = entryId
                            }
                            onReleased: pressedEntryId = ""
                            onCanceled: pressedEntryId = ""
                            onPositionChanged: function(mouse) {
                                if (!pressed || pressedEntryId.length === 0) return
                                const distance = Math.abs(mouse.x - pressPosition.x)
                                               + Math.abs(mouse.y - pressPosition.y)
                                if (distance <= Qt.styleHints.startDragDistance) return

                                const draggedEntryId = pressedEntryId
                                pressedEntryId = ""
                                // Leave MouseArea's event handler before handing off to QDrag.
                                Qt.callLater(function() {
                                    if (stackDragHandle.pressed && draggedEntryId === entryId)
                                        root.startEntryDrag(draggedEntryId, stackDragHandle)
                                })
                            }
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: name
                            textFormat: Text.PlainText
                            color: root.paletteTokens.ink
                            font.family: root.paletteTokens.uiFontFamily
                            elide: Text.ElideRight
                            Accessible.name: name
                        }
                        Text {
                            Layout.fillWidth: true
                            text: previewText
                            textFormat: Text.PlainText
                            color: root.paletteTokens.muted
                            font.family: root.paletteTokens.uiFontFamily
                            font.pixelSize: root.paletteTokens.smallSize
                            elide: Text.ElideRight
                            maximumLineCount: 1
                        }
                    }
                    StackButton {
                        objectName: "movePasteStackUpButton:" + entryId
                        text: "↑"
                        enabled: index > 0
                        Accessible.name: qsTr("上移")
                        onClicked: root.panelBridge.movePasteStackEntry(index, index - 1)
                    }
                    StackButton {
                        objectName: "movePasteStackDownButton:" + entryId
                        text: "↓"
                        enabled: index + 1 < root.panelBridge.pasteStackCount
                        Accessible.name: qsTr("下移")
                        onClicked: root.panelBridge.movePasteStackEntry(index, index + 1)
                    }
                }
            }
            Label {
                parent: pasteStackList
                anchors.centerIn: parent
                visible: pasteStackList.count === 0
                text: qsTr("Paste Stack 为空")
                color: root.paletteTokens.muted
            }
        }
        GridLayout {
            Layout.fillWidth: true
            columns: root.narrow ? 2 : 5
            rowSpacing: 4
            StackButton {
                objectName: "pasteNextFromStackButton"
                text: root.panelBridge.autoPasteEnabled ? qsTr("Paste Next") : qsTr("复制下一项")
                Layout.fillWidth: root.narrow
                enabled: root.panelBridge.pasteStackCount > 0
                onClicked: {
                    if (!root.panelBridge.pasteNextFromStack()) return
                    root.preserveQueueOnClose = true
                    root.close()
                }
            }
            StackButton {
                objectName: "pasteAllFromStackButton"
                text: qsTr("Paste All")
                Layout.fillWidth: root.narrow
                enabled: root.panelBridge.pasteStackCount > 0 && root.panelBridge.autoPasteEnabled
                onClicked: {
                    if (!root.panelBridge.pasteAllFromStack()) return
                    root.preserveQueueOnClose = true
                    root.close()
                }
            }
            Item {
                visible: !root.narrow
                Layout.fillWidth: true
            }
            StackButton {
                objectName: "clearPasteStackButton"
                text: qsTr("清空")
                Layout.fillWidth: root.narrow
                enabled: root.panelBridge.pasteStackCount > 0 || root.panelBridge.pasteStackCollecting
                onClicked: root.panelBridge.clearPasteStack()
            }
            StackButton {
                objectName: "closePasteStackButton"
                text: qsTr("关闭")
                Layout.fillWidth: root.narrow
                onClicked: root.close()
            }
        }
    }
}
