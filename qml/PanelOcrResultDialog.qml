// input: Source-bound OCR result state and explicit host recognition/copy commands.
// output: Selectable plain-text results, incremental search and retained copy feedback.
// pos: Quick OCR result dialog with compact-window support.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Dialog {
    id: dialog
    objectName: "ocrResultDialog"
    required property var host
    required property var tokens
    required property real panelWidth
    required property real panelHeight
    property string sourceBoardId: ""
    property string itemId: ""
    property Item returnFocusItem: null
    property int nextSearchPosition: 0
    property string searchFeedback: ""
    readonly property bool compact: panelHeight < 240
    readonly property var details: host.ocrResult || ({})
    readonly property bool resultMatches: sourceBoardId.length > 0 && itemId.length > 0
        && details.boardId === sourceBoardId && details.itemId === itemId
    readonly property bool pending: resultMatches && !!details.pending
    readonly property string recognizedText: resultMatches ? (details.text || "") : ""
    readonly property string errorText: resultMatches ? (details.error || "") : ""
    readonly property bool copyPending: resultMatches && !!details.copyPending
    readonly property string copyError: resultMatches ? (details.copyError || "") : ""
    readonly property bool copyFailed: copyError.length > 0
    readonly property string copyFeedback: copyPending ? qsTr("正在复制…")
        : copyError || (resultMatches && details.copied === true ? qsTr("已复制") : "")
    readonly property bool hasText: recognizedText.length > 0
    readonly property string statusText: pending ? qsTr("正在识别图片中的文字…")
        : errorText || (hasText ? "" : qsTr("图片中没有识别到文字"))
    signal restoreFocusRequested(var previousFocus)

    anchors.centerIn: parent
    width: Math.max(1, Math.min(620, panelWidth - 16))
    height: Math.max(1, Math.min(420, panelHeight - 16))
    padding: compact || width < 290 ? 8 : 14
    modal: true
    focus: true
    closePolicy: searchField.inputMethodComposing ? Popup.NoAutoClose : Popup.CloseOnEscape
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize

    function openForItem(boardId, stableId, previousFocus) {
        if (!boardId || !stableId || visible) return false
        sourceBoardId = boardId
        itemId = stableId
        returnFocusItem = previousFocus
        searchField.clear()
        nextSearchPosition = 0
        searchFeedback = ""
        host.requestItemOcr(boardId, stableId)
        open()
        return true
    }
    function findNext() {
        if (!hasText || searchField.inputMethodComposing || searchField.text.length === 0) return
        const escapedQuery = searchField.text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&")
        const matcher = new RegExp(escapedQuery, "ig")
        matcher.lastIndex = nextSearchPosition
        let match = matcher.exec(recognizedText)
        if (!match && nextSearchPosition > 0) {
            matcher.lastIndex = 0
            match = matcher.exec(recognizedText)
        }
        if (!match) {
            nextSearchPosition = 0
            resultBody.deselect()
            searchFeedback = qsTr("未找到匹配内容")
            return
        }
        nextSearchPosition = match.index + match[0].length
        searchFeedback = ""
        resultBody.select(match.index, nextSearchPosition)
        const matchRect = resultBody.positionToRectangle(match.index)
        const viewport = resultScroll.contentItem as Flickable
        if (viewport) {
            viewport.contentY = Math.max(0, Math.min(matchRect.y,
                viewport.contentHeight - viewport.height))
        }
    }
    onRecognizedTextChanged: {
        nextSearchPosition = 0
        searchFeedback = ""
    }
    onOpened: resultBody.forceActiveFocus()
    onClosed: {
        const previousFocus = returnFocusItem
        returnFocusItem = null
        host.clearOcrResult()
        sourceBoardId = ""
        itemId = ""
        searchField.clear()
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
                text: qsTr("图片文字识别")
                textFormat: Text.PlainText
                color: dialog.tokens.ink
                font.pixelSize: dialog.compact ? dialog.tokens.bodySize : dialog.tokens.titleSize
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            BusyIndicator {
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                visible: dialog.pending
                running: visible
                Accessible.name: qsTr("正在识别")
            }
            Button {
                id: closeButton
                objectName: "closeOcrResultButton"
                text: qsTr("关闭")
                Layout.preferredHeight: 28
                onClicked: dialog.close()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: dialog.hasText
            spacing: 6
            TextField {
                id: searchField
                objectName: "ocrResultSearchField"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredHeight: 28
                selectByMouse: true
                placeholderText: qsTr("查找识别文字")
                Accessible.name: qsTr("查找识别文字")
                color: dialog.tokens.ink
                placeholderTextColor: dialog.tokens.muted
                background: Rectangle {
                    radius: 6
                    color: dialog.tokens.searchBackground
                    border.color: searchField.activeFocus ? dialog.tokens.accent : dialog.tokens.cardBorder
                }
                onTextChanged: {
                    dialog.nextSearchPosition = 0
                    dialog.searchFeedback = ""
                    resultBody.deselect()
                }
                Keys.onReturnPressed: function(event) { event.accepted = true; dialog.findNext() }
                Keys.onEnterPressed: function(event) { event.accepted = true; dialog.findNext() }
            }
            Button {
                objectName: "findNextOcrResultButton"
                text: qsTr("下一处")
                Layout.preferredHeight: 28
                enabled: searchField.text.length > 0 && !searchField.inputMethodComposing
                onClicked: dialog.findNext()
            }
        }
        ScrollView {
            id: resultScroll
            objectName: "ocrResultScrollView"
            Layout.fillWidth: true
            Layout.fillHeight: true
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
                objectName: "ocrResultBody"
                text: dialog.recognizedText
                placeholderText: dialog.statusText
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                readOnly: true
                selectByMouse: true
                persistentSelection: true
                color: dialog.tokens.ink
                placeholderTextColor: dialog.errorText.length > 0 ? dialog.tokens.error : dialog.tokens.muted
                selectionColor: dialog.tokens.accent
                selectedTextColor: dialog.tokens.card
                background: null
                Accessible.name: qsTr("识别结果")
                Accessible.description: dialog.statusText
            }
        }
        Label {
            objectName: "ocrResultStatus"
            Layout.fillWidth: true
            visible: dialog.errorText.length > 0 && dialog.hasText
            text: dialog.errorText
            textFormat: Text.PlainText
            color: dialog.tokens.error
            font.pixelSize: dialog.tokens.smallSize
            wrapMode: Text.Wrap
            maximumLineCount: dialog.compact ? 1 : 2
            elide: Text.ElideRight
        }
        RowLayout {
            Layout.fillWidth: true
            visible: dialog.hasText
            spacing: 6
            Label {
                objectName: "ocrResultFeedback"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: dialog.searchFeedback || dialog.copyFeedback
                textFormat: Text.PlainText
                color: dialog.searchFeedback.length > 0 || dialog.copyFailed
                    ? dialog.tokens.error : dialog.tokens.muted
                font.pixelSize: dialog.tokens.smallSize
                elide: Text.ElideRight
            }
            Button {
                objectName: "copyOcrResultButton"
                text: dialog.copyPending ? qsTr("正在复制…") : qsTr("复制结果")
                Layout.preferredHeight: 28
                enabled: !dialog.pending && !dialog.copyPending
                onClicked: dialog.host.copyOcrResult()
            }
        }
    }
}
