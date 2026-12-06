// input: Source-bound local writing state and explicit retry, cancel and copy commands.
// output: Selectable plain-text result, local-processing notice and retained copy feedback.
// pos: Quick local writing result dialog with compact-panel support.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Dialog {
    id: dialog
    objectName: "writingResultDialog"
    required property var host
    required property var tokens
    required property real panelWidth
    required property real panelHeight
    property string sourceBoardId: ""
    property string itemId: ""
    property Item returnFocusItem: null
    readonly property bool compact: panelHeight < 240
    readonly property var details: host.writingResult || ({})
    readonly property bool resultMatches: sourceBoardId.length > 0 && itemId.length > 0
        && details.boardId === sourceBoardId && details.itemId === itemId
    readonly property bool pending: resultMatches && !!details.pending
    readonly property string polishedText: resultMatches ? (details.text || "") : ""
    readonly property string errorText: resultMatches ? (details.error || "") : ""
    readonly property bool hasText: polishedText.length > 0
    readonly property bool copyPending: resultMatches && !!details.copyPending
    readonly property string copyError: resultMatches ? (details.copyError || "") : ""
    readonly property bool truncated: resultMatches && !!details.truncated
    readonly property string statusText: pending ? (details.phase || qsTr("正在本地润色…"))
        : errorText || (truncated ? qsTr("结果达到长度上限，请核对完整性")
            : hasText ? "" : qsTr("尚无润色结果"))
    readonly property string copyFeedback: copyPending ? qsTr("正在复制…")
        : copyError || (resultMatches && details.copied === true ? qsTr("已复制") : "")
    signal restoreFocusRequested(var previousFocus)

    anchors.centerIn: parent
    width: Math.max(1, Math.min(620, panelWidth - 16))
    height: Math.max(1, Math.min(420, panelHeight - 16))
    padding: compact || width < 290 ? 8 : 14
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize

    function openForItem(boardId, stableId, previousFocus) {
        if (!boardId || !stableId || visible) return false
        sourceBoardId = boardId
        itemId = stableId
        returnFocusItem = previousFocus
        host.requestItemRewrite(boardId, stableId)
        open()
        return true
    }
    onOpened: resultBody.forceActiveFocus()
    onClosed: {
        const previousFocus = returnFocusItem
        returnFocusItem = null
        host.clearWritingResult()
        sourceBoardId = ""
        itemId = ""
        restoreFocusRequested(previousFocus)
    }

    background: Rectangle {
        color: dialog.tokens.card
        radius: 14
        border.color: dialog.tokens.cardBorder
    }
    contentItem: ColumnLayout {
        spacing: dialog.compact ? 4 : 8
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: qsTr("本地润色")
                textFormat: Text.PlainText
                color: dialog.tokens.ink
                font.pixelSize: dialog.compact ? dialog.tokens.bodySize : dialog.tokens.titleSize
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            Item {
                objectName: "writingPendingIndicator"
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                visible: dialog.pending
                PanelIcon {
                    objectName: "writingPendingStaticIcon"
                    anchors.centerIn: parent
                    visible: dialog.pending && !dialog.tokens.motionEnabled
                    name: "file"
                    color: dialog.tokens.muted
                    size: 22
                    Accessible.name: qsTr("正在本地润色")
                }
                BusyIndicator {
                    objectName: "writingPendingBusyIndicator"
                    anchors.fill: parent
                    visible: dialog.pending && dialog.tokens.motionEnabled
                    running: visible
                    Accessible.name: qsTr("正在本地润色")
                }
            }
            Button {
                objectName: "closeWritingResultButton"
                text: dialog.pending ? qsTr("取消") : qsTr("关闭")
                Layout.preferredHeight: 28
                onClicked: dialog.close()
            }
        }
        Label {
            objectName: "writingPrivacyNotice"
            Layout.fillWidth: true
            text: qsTr("仅在本机处理所选文本")
            textFormat: Text.PlainText
            color: dialog.tokens.muted
            font.pixelSize: dialog.tokens.smallSize
            elide: Text.ElideRight
        }
        PanelScrollView {
            objectName: "writingResultScrollView"
            motionEnabled: dialog.tokens.motionEnabled
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 0
            Layout.minimumHeight: 0
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            background: Rectangle {
                radius: 6
                color: dialog.tokens.searchBackground
                border.color: resultBody.activeFocus ? dialog.tokens.accent : dialog.tokens.cardBorder
            }
            TextArea {
                id: resultBody
                objectName: "writingResultBody"
                text: dialog.polishedText
                placeholderText: dialog.statusText
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                readOnly: true
                selectByMouse: true
                persistentSelection: true
                color: dialog.tokens.ink
                placeholderTextColor: dialog.errorText.length > 0 ? dialog.tokens.error : dialog.tokens.muted
                selectionColor: dialog.tokens.accent
                selectedTextColor: dialog.tokens.highContrast ? dialog.tokens.highlightedText : dialog.tokens.card
                background: null
                Accessible.name: qsTr("润色结果")
                Accessible.description: dialog.statusText
            }
        }
        Label {
            objectName: "writingResultStatus"
            Layout.fillWidth: true
            visible: dialog.hasText && dialog.statusText.length > 0
            text: dialog.statusText
            textFormat: Text.PlainText
            color: dialog.errorText.length > 0 || dialog.truncated
                ? dialog.tokens.error : dialog.tokens.muted
            font.pixelSize: dialog.tokens.smallSize
            wrapMode: Text.Wrap
            maximumLineCount: dialog.compact ? 1 : 2
            elide: Text.ElideRight
        }
        Label {
            objectName: "writingResultFeedback"
            Layout.fillWidth: true
            visible: dialog.copyFeedback.length > 0
            text: dialog.copyFeedback
            textFormat: Text.PlainText
            color: dialog.copyError.length > 0 ? dialog.tokens.error : dialog.tokens.muted
            font.pixelSize: dialog.tokens.smallSize
            elide: Text.ElideRight
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Button {
                objectName: "writingSettingsButton"
                text: qsTr("设置")
                Layout.preferredHeight: 28
                leftPadding: dialog.compact ? 6 : 10
                rightPadding: dialog.compact ? 6 : 10
                onClicked: dialog.host.openLocalWritingSettings()
            }
            Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
            Button {
                objectName: "retryWritingResultButton"
                text: qsTr("重试")
                Layout.preferredHeight: 28
                leftPadding: dialog.compact ? 6 : 10
                rightPadding: dialog.compact ? 6 : 10
                enabled: !dialog.pending && !dialog.copyPending
                    && dialog.sourceBoardId.length > 0 && dialog.itemId.length > 0
                onClicked: dialog.host.requestItemRewrite(dialog.sourceBoardId, dialog.itemId)
            }
            Button {
                objectName: "copyWritingResultButton"
                text: dialog.copyPending ? qsTr("正在复制…") : qsTr("复制结果")
                Layout.preferredHeight: 28
                leftPadding: dialog.compact ? 6 : 10
                rightPadding: dialog.compact ? 6 : 10
                enabled: dialog.hasText && !dialog.pending && !dialog.copyPending
                    && dialog.errorText.length === 0
                onClicked: dialog.host.copyWritingResult()
            }
        }
    }
}
