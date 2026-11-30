// input: Safe display roles and stable-ID commands from QuickPanelHost.
// output: Bottom-panel surface, compact toolbar and type-specific clipboard cards.
// pos: Quick presentation only; original clipboard payloads remain in C++.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Effects

ApplicationWindow {
    id: root
    objectName: "quickPanel"
    title: "MyPaste — Qt Quick"
    visible: false
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    width: 1100
    height: 360
    minimumWidth: 1
    minimumHeight: 1
    color: "transparent"
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize
    font.weight: Font.Normal
    PanelTokens { id: tokens; dark: panel.dark; uiFontFamily: panel.uiFontFamily }
    readonly property var presentationTokens: tokens
    readonly property color ink: tokens.ink
    readonly property color muted: tokens.muted
    readonly property color accent: tokens.accent
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: accent
    onClosing: function(close) { close.accepted = false; panel.hidePanel() }
    Shortcut { sequence: "Escape"; onActivated: panel.hidePanel() }
    Loader {
        anchors.fill: panelSurface
        active: GraphicsInfo.api !== GraphicsInfo.Software
        sourceComponent: RectangularShadow {
            radius: tokens.panelRadius
            blur: 6
            offset: Qt.vector2d(0, 2)
            color: "#30000000"
        }
    }
    Rectangle {
        id: panelSurface
        objectName: "panelSurface"
        anchors.fill: parent
        anchors.margins: Math.min(tokens.shadowInset, root.width / 8, root.height / 8)
        radius: Math.min(tokens.panelRadius, width / 2, height / 2)
        color: tokens.surface
        border.width: 1
        border.color: tokens.surfaceBorder
    }
    ColumnLayout {
        anchors.fill: panelSurface
        anchors.margins: Math.min(tokens.panelPadding, panelSurface.width / 8, panelSurface.height / 8)
        spacing: tokens.groupGap
        PanelToolbar {
            id: toolbar
            Layout.fillWidth: true
            Layout.preferredHeight: tokens.toolbarHeight
            Layout.minimumHeight: 0
            tokens: root.presentationTokens
            navigationBoards: panel.navigationBoards
            selectedBoard: panel.selectedBoard
            onBoardSelected: function(boardId) { panel.selectBoard(boardId) }
            onSearchCommitted: function(text) { panel.setSearch(text) }
            onPasteRequested: function(plainText) {
                if (cards.currentItem) panel.pasteItem(cards.currentItem.stableId, plainText)
            }
            onMoveToCards: cards.forceActiveFocus()
            onHideRequested: panel.hidePanel()
        }
        ListView {
            id: cards
            objectName: "clipList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: ListView.Horizontal
            Layout.minimumHeight: 1
            spacing: tokens.groupGap
            clip: true
            model: panel.itemModel
            currentIndex: count > 0 ? 0 : -1
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
            Keys.onReturnPressed: function(event) {
                if (!toolbar.inputMethodComposing && currentItem) panel.pasteItem(currentItem.stableId, event.modifiers & Qt.ShiftModifier)
            }
            delegate: ClipboardCard {
                required property var model
                required property int index
                entry: model
                tokens: root.presentationTokens
                current: ListView.isCurrentItem
                keyboardFocused: cards.activeFocus
                width: Math.min(tokens.cardWidth, cards.width)
                height: Math.max(1, cards.height - (cards.height > 80 ? 10 : 0))
                Component.onCompleted: panel.preparePreview(stableId)
                onStableIdChanged: panel.preparePreview(stableId)
                onChosen: { cards.currentIndex = index; toolbar.forceSearchFocus() }
                onActivated: panel.pasteItem(stableId, false)
            }
            Label { anchors.centerIn: parent; visible: cards.count === 0; text: qsTr("暂无匹配条目"); color: root.muted; font.pixelSize: tokens.titleSize }
        }
        Label {
            Layout.fillWidth: true
            text: panel.status || qsTr("Enter 粘贴 · Shift+Enter 纯文本 · Esc 收起")
            color: panel.status ? tokens.error : root.muted
            font.pixelSize: tokens.smallSize
            wrapMode: Text.Wrap
            Accessible.role: Accessible.StaticText
        }
    }
}
