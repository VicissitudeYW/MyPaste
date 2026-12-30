import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedDialog {
    id: root
    required property var paletteTokens
    required property var panelBridge
    required property real hostWidth
    required property real hostHeight
    signal closedFocusRequested()

    motionEnabled: paletteTokens.motionEnabled
    font.family: paletteTokens.uiFontFamily
    font.pixelSize: paletteTokens.bodySize
    objectName: "archivedBoardsDialog"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(360, hostWidth - 16)
    height: Math.min(implicitHeight, hostHeight - 16)
    padding: paletteTokens.formPadding
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property bool attempted: false
    onOpened: attempted = false
    onClosed: closedFocusRequested()

    background: Rectangle {
        objectName: "archivedBoardsSurface"
        color: root.paletteTokens.formSurface
        radius: root.paletteTokens.formRadius
        border.color: root.paletteTokens.formSurfaceBorder
    }

    contentItem: ColumnLayout {
        spacing: 10
        Label {
            text: qsTr("归档看板")
            color: root.paletteTokens.ink
            font.pixelSize: root.paletteTokens.titleSize
            font.weight: Font.Medium
        }
        ListView {
            id: archivedBoardsList
            objectName: "archivedBoardsList"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, Math.max(48, root.hostHeight - 160))
            Layout.minimumHeight: Math.min(count * 44, 44)
            clip: true
            model: root.panelBridge.archivedBoards
            spacing: 4
            delegate: RowLayout {
                required property var modelData
                width: archivedBoardsList.width
                height: 40
                spacing: 8
                Rectangle {
                    Layout.preferredWidth: 16
                    Layout.preferredHeight: 16
                    radius: 8
                    color: modelData.color
                    border.color: root.paletteTokens.cardBorder
                }
                Label {
                    objectName: "archivedBoardTitle:" + modelData.boardId
                    Layout.fillWidth: true
                    text: modelData.title
                    textFormat: Text.PlainText
                    color: root.paletteTokens.ink
                    elide: Text.ElideRight
                }
                PanelMotion.Action {
                    paletteTokens: root.paletteTokens
                    objectName: "restoreBoard:" + modelData.boardId
                    text: qsTr("恢复")
                    Layout.preferredHeight: 28
                    onClicked: {
                        root.attempted = true
                        root.panelBridge.restoreBoard(modelData.boardId)
                    }
                }
            }
        }
        Label {
            objectName: "archivedBoardsStatus"
            Layout.fillWidth: true
            visible: root.attempted && root.panelBridge.status.length > 0
            text: root.panelBridge.status
            textFormat: Text.PlainText
            color: root.paletteTokens.error
            font.pixelSize: root.paletteTokens.smallSize
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }

    Connections {
        target: root.panelBridge
        function onNavigationBoardsChanged() {
            if (root.visible && root.panelBridge.archivedBoards.length === 0)
                root.close()
        }
    }
}
