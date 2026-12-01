// input: Existing query, board kind and load status; display-only tokens.
// output: Responsive empty/loading/search states and a clear-search intent.
// pos: Main-panel state presentation, no new capture or search capability.
// update: Keep qml/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: state
    required property var tokens
    property string query: ""
    property string boardKind: "history"
    property bool loading: false
    signal clearSearch()
    clip: true
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.max(1, Math.min(420, parent.width - 16))
        spacing: state.height > 120 ? 10 : 3
        Item {
            visible: state.height >= 150
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            PanelIcon {
                anchors.centerIn: parent
                visible: !state.loading || !tokens.motionEnabled
                name: state.query.length > 0 ? "search" : "clipboard"
                color: tokens.muted
                size: 32
            }
            BusyIndicator { anchors.centerIn: parent; width: 32; height: 32; visible: state.loading && tokens.motionEnabled; running: visible }
        }
        Label {
            objectName: "emptyTitle"
            text: state.loading ? qsTr("正在载入剪贴板") : state.query.length > 0 ? qsTr("没有找到匹配内容")
                : state.boardKind === "favorites" ? qsTr("还没有收藏内容")
                : state.boardKind === "board" ? qsTr("看板已创建") : qsTr("复制一些内容，从这里开始")
            textFormat: Text.PlainText
            color: tokens.ink
            font.pixelSize: state.height < 90 ? tokens.bodySize : tokens.titleSize
            font.weight: Font.Medium
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
            Accessible.role: Accessible.StaticText
        }
        Label {
            visible: state.height >= 120
            text: state.loading ? qsTr("历史记录准备好后会显示在这里") : state.query.length > 0 ? qsTr("试试其他关键词，或清除搜索")
                : state.boardKind === "favorites" ? qsTr("收藏的条目会显示在这里")
                : state.boardKind === "board" ? qsTr("内容归类功能将在后续支持") : qsTr("文字、图片、链接与文件，都可以随手收好")
            textFormat: Text.PlainText
            color: tokens.muted
            font.pixelSize: tokens.smallSize
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
        Button {
            objectName: "clearEmptySearch"
            visible: state.query.length > 0 && !state.loading && state.height >= 135
            text: qsTr("清除搜索")
            font.pixelSize: tokens.smallSize
            Layout.alignment: Qt.AlignHCenter
            implicitHeight: 30
            hoverEnabled: true
            onClicked: state.clearSearch()
            contentItem: Text { text: parent.text; textFormat: Text.PlainText; font: parent.font; color: tokens.ink; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            background: Rectangle { radius: 10; color: parent.down ? tokens.toolbarPressed : parent.hovered ? tokens.toolbarHover : tokens.control; border.width: parent.visualFocus ? 2 : 0; border.color: tokens.accent }
        }
    }
}
