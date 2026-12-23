// input: Locally available link URL, title, description, favicon and optional cover URL.
// output: A text-first link preview with copy and external-open actions.
// pos: Expanded Quick link preview surface.
// update: Keep qml/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: preview
    required property var tokens
    property string url: ""
    property string title: ""
    property string description: ""
    property string coverUrl: ""
    property string faviconUrl: ""
    property string domain: ""
    function localImage(value) {
        return value.startsWith("image://clipboard/") || value.startsWith("data:image/png;base64,") ? value : ""
    }
    signal actionRequested(string action)

    implicitHeight: content.implicitHeight
    implicitWidth: content.implicitWidth

    ColumnLayout {
        id: content
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Image {
                visible: source.toString().length > 0
                source: preview.localImage(preview.faviconUrl)
                sourceSize.width: 20
                sourceSize.height: 20
                Layout.preferredWidth: visible ? 20 : 0
                Layout.preferredHeight: visible ? 20 : 0
                fillMode: Image.PreserveAspectFit
            }
            Label {
                objectName: "linkPreviewTitle"
                Layout.fillWidth: true
                text: preview.title || qsTr("链接预览")
                textFormat: Text.PlainText
                color: preview.tokens.ink
                font.pixelSize: preview.tokens.titleSize
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
        }
        Label {
            objectName: "linkPreviewDomain"
            Layout.fillWidth: true
            visible: preview.domain.length > 0
            text: preview.domain
            textFormat: Text.PlainText
            color: preview.tokens.muted
            elide: Text.ElideRight
        }
        Label {
            objectName: "linkPreviewAddress"
            Layout.fillWidth: true
            text: preview.url
            color: preview.tokens.accent
            elide: Text.ElideMiddle
            wrapMode: Text.WrapAnywhere
            textFormat: Text.PlainText
            Accessible.name: qsTr("完整链接")
        }
        Image {
            objectName: "linkPreviewCover"
            visible: source.toString().length > 0
            source: preview.localImage(preview.coverUrl)
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? 150 : 0
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
        }
        Label {
            objectName: "linkPreviewDescription"
            Layout.fillWidth: true
            visible: preview.description.length > 0
            text: preview.description
            color: preview.tokens.muted
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            textFormat: Text.PlainText
        }
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                objectName: "linkPreviewActions"
                model: [
                    { label: qsTr("复制链接"), action: "copyUrl" },
                    { label: qsTr("复制标题"), action: "copyTitle" },
                    { label: qsTr("复制 Markdown"), action: "copyMarkdown" },
                    { label: qsTr("复制净化链接"), action: "copyClean" },
                    { label: qsTr("外部打开"), action: "openExternal" }
                ]
                delegate: PanelMotion.Action {
                    required property var modelData
                    paletteTokens: preview.tokens
                    enabled: modelData.action !== "copyTitle" || preview.title.trim().length > 0
                    objectName: "linkPreviewAction_" + modelData.action
                    text: modelData.label
                    onClicked: preview.actionRequested(modelData.action)
                }
            }
        }
    }
}
