// input: Safe display roles and stable-ID commands from QuickPanelHost.
// output: Bottom-panel surface, P02b compact toolbar and shared typography.
// pos: Quick presentation only; type-card parity follows in P02c.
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
            delegate: Rectangle {
                id: card
                required property var model
                required property int index
                readonly property string stableId: model.itemId
                width: tokens.cardWidth
                height: Math.max(1, cards.height - (cards.height > 80 ? 10 : 0))
                radius: tokens.cardRadius
                clip: true
                color: tokens.card
                border.width: ListView.isCurrentItem ? 2 : 1
                border.color: ListView.isCurrentItem ? root.accent : tokens.cardBorder
                Component.onCompleted: panel.preparePreview(stableId)
                onStableIdChanged: panel.preparePreview(stableId)
                Flickable {
                    id: cardViewport
                    anchors.fill: parent
                    anchors.margins: Math.min(14, card.width / 8, card.height / 8)
                    clip: true
                    contentWidth: width
                    contentHeight: cardContent.height
                    flickableDirection: Flickable.VerticalFlick
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    ColumnLayout {
                    id: cardContent
                    width: cardViewport.width
                    height: Math.max(implicitHeight, cardViewport.height)
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        Image { source: model.iconUrl; visible: source.toString().length > 0; sourceSize: Qt.size(24,24); Layout.preferredWidth: 24; Layout.preferredHeight: 24 }
                        Label { text: model.sourceApp || qsTr("剪贴板"); color: root.muted; font.pixelSize: tokens.smallSize; elide: Text.ElideRight; Layout.fillWidth: true }
                        Label { text: model.pinned ? qsTr("置顶") : ""; color: root.accent; font.pixelSize: tokens.smallSize }
                    }
                    Label {
                        text: model["alias"] || model.title || qsTr("条目")
                        color: root.ink
                        font.pixelSize: tokens.titleSize
                        font.weight: Font.Medium
                        maximumLineCount: 1
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Image {
                        source: model.imageUrl
                        visible: source.toString().length > 0
                        cache: false
                        asynchronous: true
                        fillMode: Image.PreserveAspectFit
                        sourceSize: Qt.size(440,260)
                        Layout.fillWidth: true
                        Layout.fillHeight: visible
                        Layout.minimumHeight: visible ? 72 : 0
                        Layout.preferredHeight: visible ? 100 : 0
                    }
                    Label {
                        text: model.previewText
                        visible: model.imageUrl.length === 0
                        textFormat: Text.PlainText
                        color: root.ink
                        font.pixelSize: tokens.bodySize
                        lineHeight: tokens.bodyLineHeight
                        wrapMode: Text.Wrap
                        maximumLineCount: 6
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Layout.fillHeight: visible
                        Layout.minimumHeight: implicitHeight
                    }
                    Label { text: Qt.formatDateTime(model.copiedAt, "MM-dd hh:mm"); color: root.muted; font.pixelSize: tokens.smallSize }
                    }
                }
                TapHandler {
                    onTapped: { cards.currentIndex = card.index; toolbar.forceSearchFocus() }
                    onDoubleTapped: panel.pasteItem(card.stableId, false)
                }
                Accessible.name: model["alias"] || model.previewText
                Accessible.role: Accessible.ListItem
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
