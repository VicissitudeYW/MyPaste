// input: Safe display roles and stable-ID commands from QuickPanelHost.
// output: Minimal P02 host for dual-view, IME and publication verification.
// pos: Quick presentation only; Paste visual parity is P03/P04.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: root
    objectName: "quickPanel"
    title: "MyPaste — Qt Quick"
    visible: false
    width: 1100
    height: 360
    minimumWidth: 320
    minimumHeight: 300
    color: panel.dark ? "#202128" : "#f3f3f7"
    readonly property color ink: panel.dark ? "#f4f4f8" : "#242633"
    readonly property color muted: panel.dark ? "#b7b9c7" : "#5b6071"
    readonly property color accent: panel.dark ? "#a5b3ff" : "#4959bb"
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: ink
    palette.base: panel.dark ? "#2a2d36" : "#ffffff"
    palette.button: panel.dark ? "#333642" : "#e3e6f2"
    palette.highlight: accent
    onClosing: function(close) { close.accepted = false; panel.hidePanel() }
    Shortcut { sequence: "Escape"; onActivated: panel.hidePanel() }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Label { text: "MyPaste"; font.pixelSize: 20; font.bold: true; color: root.ink }
            Repeater {
                model: panel.boardIds
                Button {
                    required property string modelData
                    text: modelData
                    checkable: true
                    checked: panel.selectedBoard === modelData
                    onClicked: panel.selectBoard(modelData)
                    Accessible.name: text
                }
            }
            Item { Layout.fillWidth: true }
            TextField {
                id: search
                objectName: "searchField"
                Layout.preferredWidth: Math.min(root.width * 0.32, 320)
                Layout.minimumWidth: 110
                placeholderText: qsTr("搜索已载入条目")
                placeholderTextColor: root.muted
                selectByMouse: true
                focus: true
                Accessible.name: qsTr("搜索剪贴板")
                function commitSearch() { if (!inputMethodComposing) panel.setSearch(text) }
                onTextChanged: commitSearch()
                onInputMethodComposingChanged: if (!inputMethodComposing) Qt.callLater(commitSearch)
                function pasteFromKey(event) {
                    event.accepted = !inputMethodComposing
                    if (event.accepted && cards.currentItem)
                        panel.pasteItem(cards.currentItem.stableId, (event.modifiers & Qt.ShiftModifier) !== 0)
                }
                Keys.onReturnPressed: function(event) { pasteFromKey(event) }
                Keys.onEnterPressed: function(event) { pasteFromKey(event) }
                Keys.onDownPressed: cards.forceActiveFocus()
            }
            Button { text: qsTr("收起"); onClicked: panel.hidePanel() }
        }
        ListView {
            id: cards
            objectName: "clipList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: ListView.Horizontal
            spacing: 12
            clip: true
            model: panel.itemModel
            currentIndex: count > 0 ? 0 : -1
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
            Keys.onReturnPressed: function(event) {
                if (!search.inputMethodComposing && currentItem) panel.pasteItem(currentItem.stableId, event.modifiers & Qt.ShiftModifier)
            }
            delegate: Rectangle {
                id: card
                required property var model
                required property int index
                readonly property string stableId: model.itemId
                width: 238
                height: cards.height - 14
                radius: 10
                color: panel.dark ? "#2c2e39" : "#ffffff"
                border.width: ListView.isCurrentItem ? 2 : 1
                border.color: ListView.isCurrentItem ? root.accent : panel.dark ? "#555a6d" : "#c5c9d7"
                Component.onCompleted: panel.preparePreview(stableId)
                onStableIdChanged: panel.preparePreview(stableId)
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        Image { source: model.iconUrl; visible: source.toString().length > 0; sourceSize: Qt.size(24,24); Layout.preferredWidth: 24; Layout.preferredHeight: 24 }
                        Label { text: model.sourceApp || qsTr("剪贴板"); color: root.muted; font.pixelSize: 12; elide: Text.ElideRight; Layout.fillWidth: true }
                        Label { text: model.pinned ? qsTr("置顶") : ""; color: root.accent; font.pixelSize: 12 }
                    }
                    Label {
                        text: model["alias"] || model.title || qsTr("条目")
                        color: root.ink
                        font.pixelSize: 16
                        font.bold: true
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
                    }
                    Label {
                        text: model.previewText
                        visible: model.imageUrl.length === 0
                        textFormat: Text.PlainText
                        color: root.ink
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                        maximumLineCount: 6
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Layout.fillHeight: visible
                    }
                    Label { text: Qt.formatDateTime(model.copiedAt, "MM-dd hh:mm"); color: root.muted; font.pixelSize: 12 }
                }
                TapHandler {
                    onTapped: { cards.currentIndex = card.index; search.forceActiveFocus() }
                    onDoubleTapped: panel.pasteItem(card.stableId, false)
                }
                Accessible.name: model["alias"] || model.previewText
                Accessible.role: Accessible.ListItem
            }
            Label { anchors.centerIn: parent; visible: cards.count === 0; text: qsTr("暂无匹配条目"); color: root.muted; font.pixelSize: 16 }
        }
        Label {
            Layout.fillWidth: true
            text: panel.status || qsTr("Enter 粘贴 · Shift+Enter 纯文本 · Esc 收起")
            color: panel.status ? (panel.dark ? "#ffb4b8" : "#a22735") : root.muted
            font.pixelSize: 12
            wrapMode: Text.Wrap
            Accessible.role: Accessible.StaticText
        }
    }
}
