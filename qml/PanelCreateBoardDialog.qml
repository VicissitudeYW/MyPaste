import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedDialog {
    id: root
    required property var paletteTokens
    required property var panelBridge
    required property Item anchorToolbar
    required property real hostWidth
    required property real hostHeight
    required property bool shortPanel
    signal openArchivedRequested()
    signal closedFocusRequested()

    motionEnabled: paletteTokens.motionEnabled
    font.family: paletteTokens.uiFontFamily
    font.pixelSize: paletteTokens.bodySize
    objectName: "createBoardDialog"
    parent: Overlay.overlay
    x: parent ? Math.max(8, Math.min(hostWidth - width - 8,
        anchorToolbar.mapToItem(parent, anchorToolbar.width, 0).x - width)) : 8
    y: parent ? Math.max(8, Math.min(hostHeight - height - 8,
        anchorToolbar.mapToItem(parent, 0, anchorToolbar.height).y + 4)) : 8
    width: Math.min(340, hostWidth - 16)
    height: Math.min(implicitHeight, hostHeight - 16)
    padding: shortPanel ? paletteTokens.formCompactPadding : paletteTokens.formPadding
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape

    property string selectedColor: panelBridge.boardPalette[0]
    property bool attempted: false
    property string editingBoardId: ""
    readonly property bool editing: editingBoardId.length > 0

    function focusTitleField() { boardTitle.forceActiveFocus() }

    function openForBoard(boardId) {
        const board = panelBridge.navigationBoards.find(function(value) { return value.boardId === boardId })
        if (!board || board.kind !== "board") return
        editingBoardId = boardId
        open()
    }

    function submit() {
        if (boardTitle.inputMethodComposing || boardTitle.text.trim().length === 0) return
        attempted = true
        const saved = editing
            ? panelBridge.updateBoardMetadata(editingBoardId, boardTitle.text, selectedColor)
            : panelBridge.createBoard(boardTitle.text, selectedColor)
        if (saved) close()
    }

    onOpened: {
        const board = editing
            ? panelBridge.navigationBoards.find(function(value) { return value.boardId === editingBoardId })
            : null
        boardTitle.text = board ? board.title : ""
        selectedColor = board ? board.color : panelBridge.boardPalette[0]
        attempted = false
        boardTitle.forceActiveFocus()
    }
    onClosed: { editingBoardId = ""; closedFocusRequested() }

    background: Rectangle {
        objectName: "createBoardSurface"
        color: root.paletteTokens.formSurface
        radius: root.paletteTokens.formRadius
        border.color: root.paletteTokens.formSurfaceBorder
    }

    contentItem: ColumnLayout {
        spacing: root.shortPanel ? 4 : 10
        Label {
            visible: !root.shortPanel
            text: root.editing ? qsTr("编辑看板") : qsTr("新建看板")
            color: root.paletteTokens.ink
            font.pixelSize: root.paletteTokens.titleSize
            font.weight: Font.Medium
        }
        TextField {
            id: boardTitle
            objectName: "boardTitleField"
            Layout.fillWidth: true
            Layout.preferredHeight: root.shortPanel ? 28 : 36
            maximumLength: 40
            selectByMouse: true
            placeholderText: qsTr("看板名称")
            Accessible.name: qsTr("看板名称")
            color: root.paletteTokens.ink
            placeholderTextColor: root.paletteTokens.muted
            background: PanelMotion.Field {
                paletteTokens: root.paletteTokens
                focused: boardTitle.activeFocus
            }
            Keys.onReturnPressed: function(event) { event.accepted = true; root.submit() }
            Keys.onEnterPressed: function(event) { event.accepted = true; root.submit() }
        }
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 4
            Repeater {
                model: root.panelBridge.boardPalette
                delegate: Button {
                    id: swatch
                    required property string modelData
                    required property int index
                    objectName: "boardColor:" + index
                    width: 24; height: 24
                    focusPolicy: Qt.TabFocus
                    checkable: true
                    autoExclusive: true
                    checked: root.selectedColor === modelData
                    Accessible.name: qsTr("看板颜色 %1").arg(modelData)
                    background: PanelMotion.Surface {
                        paletteTokens: root.paletteTokens
                        pressed: swatch.down
                        radius: 12
                        fillColor: swatch.modelData
                        outlineWidth: swatch.checked || swatch.visualFocus ? 2 : 0
                        border.color: root.paletteTokens.ink
                        Rectangle {
                            objectName: "boardColorKeyboardFocusRing:" + swatch.index
                            anchors.fill: parent
                            anchors.margins: 4
                            radius: Math.max(0, parent.radius - 4)
                            color: "transparent"
                            border.width: 1
                            border.color: "#15151b"
                            visible: swatch.checked && swatch.visualFocus
                        }
                    }
                    contentItem: Item {
                        Rectangle {
                            anchors.centerIn: parent
                            width: 6; height: 6; radius: 3
                            color: "#15151b"
                            visible: swatch.checked
                        }
                    }
                    onClicked: root.selectedColor = modelData
                }
            }
        }
        Label {
            objectName: "createBoardStatus"
            Layout.fillWidth: true
            visible: root.attempted && root.panelBridge.status.length > 0
            text: root.panelBridge.status
            textFormat: Text.PlainText
            color: root.paletteTokens.error
            font.pixelSize: root.paletteTokens.smallSize
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            Accessible.role: Accessible.StaticText
        }
        PanelMotion.Action {
            paletteTokens: root.paletteTokens
            objectName: "openArchivedBoardsButton"
            Layout.fillWidth: true
            visible: !root.editing && root.panelBridge.archivedBoards.length > 0
            text: qsTr("归档看板")
            Layout.preferredHeight: 28
            onClicked: root.openArchivedRequested()
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            PanelMotion.Action {
                paletteTokens: root.paletteTokens
                objectName: "cancelCreateBoardButton"
                text: qsTr("取消")
                Layout.preferredHeight: 28
                onClicked: root.close()
            }
            PanelMotion.Action {
                paletteTokens: root.paletteTokens
                objectName: "confirmCreateBoardButton"
                text: root.editing ? qsTr("保存") : qsTr("创建")
                Layout.preferredHeight: 28
                enabled: boardTitle.text.trim().length > 0 && !boardTitle.inputMethodComposing
                onClicked: root.submit()
            }
        }
    }
}
