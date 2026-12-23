// input: Source-bound OCR text, input-image snapshot, word geometry and host commands.
// output: Selectable text and image-linked UTF-16 search with retained copy feedback.
// pos: Quick OCR result dialog with compact image/text pages.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedDialog {
    id: dialog
    motionEnabled: dialog.tokens.motionEnabled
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
    property var searchMatches: []
    property int activeMatch: -1
    property bool imagePage: false
    readonly property bool compact: panelHeight < 240
    readonly property var details: host.ocrResult || ({})
    readonly property bool resultMatches: sourceBoardId.length > 0 && itemId.length > 0
        && details.boardId === sourceBoardId && details.itemId === itemId
    readonly property bool pending: resultMatches && !!details.pending
    readonly property string recognizedText: resultMatches ? (details.text || "") : ""
    readonly property string errorText: resultMatches ? (details.error || "") : ""
    readonly property string imageUrl: resultMatches ? (details.imageUrl || "") : ""
    readonly property var words: resultMatches ? (details.words || []) : []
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
    padding: compact || width < 290 ? tokens.formCompactPadding : tokens.formPadding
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
        clearSearchMatches()
        imagePage = false
        host.requestItemOcr(boardId, stableId)
        open()
        return true
    }
    function clearSearchMatches() {
        searchMatches = []
        activeMatch = -1
        nextSearchPosition = 0
        searchFeedback = ""
        if (resultBody) resultBody.deselect()
    }
    function revealActiveMatch() {
        if (activeMatch < 0 || activeMatch >= searchMatches.length) return
        const hit = searchMatches[activeMatch]
        resultBody.select(hit.start, hit.start + hit.length)
        const matchRect = resultBody.positionToRectangle(hit.start)
        const viewport = resultScroll.contentItem as Flickable
        if (viewport) {
            viewport.contentY = Math.max(0, Math.min(matchRect.y,
                viewport.contentHeight - viewport.height))
        }
    }
    function findNext() {
        if (!hasText || searchField.inputMethodComposing || searchField.text.length === 0) return
        if (searchMatches.length === 0) {
            const escapedQuery = searchField.text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&")
            const matcher = new RegExp(escapedQuery, "ig")
            const matches = []
            let match
            while ((match = matcher.exec(recognizedText)) !== null)
                matches.push({start: match.index, length: match[0].length})
            searchMatches = matches
        }
        if (searchMatches.length === 0) {
            searchFeedback = qsTr("未找到匹配内容")
            return
        }
        activeMatch = (activeMatch + 1) % searchMatches.length
        const hit = searchMatches[activeMatch]
        nextSearchPosition = hit.start + hit.length
        searchFeedback = ""
        revealActiveMatch()
    }
    onRecognizedTextChanged: clearSearchMatches()
    onCopyFeedbackChanged: {
        if (copyFeedback.length > 0) searchFeedback = ""
    }
    onSourceBoardIdChanged: {
        clearSearchMatches()
        imagePage = false
    }
    onItemIdChanged: {
        clearSearchMatches()
        imagePage = false
    }
    onCompactChanged: if (compact) imagePage = false
    onImagePageChanged: {
        if (!imagePage) Qt.callLater(function() {
            if (dialog.visible && !dialog.imagePage) dialog.revealActiveMatch()
        })
    }
    onOpened: resultBody.forceActiveFocus()
    onClosed: {
        const previousFocus = returnFocusItem
        returnFocusItem = null
        host.clearOcrResult()
        sourceBoardId = ""
        itemId = ""
        searchField.clear()
        clearSearchMatches()
        imagePage = false
        restoreFocusRequested(previousFocus)
    }

    background: Rectangle {
        objectName: "ocrResultSurface"
        color: dialog.tokens.formSurface
        radius: dialog.tokens.formRadius
        border.color: dialog.tokens.formSurfaceBorder
    }
    contentItem: ColumnLayout {
        spacing: dialog.compact ? 4 : 8
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: qsTr("图片文字识别")
                textFormat: Text.PlainText
                color: dialog.tokens.ink
                font.pixelSize: dialog.compact ? dialog.tokens.bodySize : dialog.tokens.titleSize
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            Item {
                objectName: "ocrPendingIndicator"
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                visible: dialog.pending
                PanelIcon {
                    objectName: "ocrPendingStaticIcon"
                    anchors.centerIn: parent
                    visible: dialog.pending && !dialog.tokens.motionEnabled
                    name: "image"
                    color: dialog.tokens.muted
                    size: 22
                    Accessible.name: qsTr("正在识别")
                }
                BusyIndicator {
                    objectName: "ocrPendingBusyIndicator"
                    anchors.fill: parent
                    visible: dialog.pending && dialog.tokens.motionEnabled
                    running: visible
                    Accessible.name: qsTr("正在识别")
                }
            }
            PanelMotion.Action {
                paletteTokens: dialog.tokens
                objectName: "refreshOcrResultButton"
                text: qsTr("重新识别")
                Layout.preferredHeight: 28
                leftPadding: dialog.compact ? 6 : 10
                rightPadding: dialog.compact ? 6 : 10
                enabled: dialog.resultMatches && !dialog.pending && !dialog.copyPending
                    && !searchField.inputMethodComposing
                onClicked: {
                    dialog.clearSearchMatches()
                    dialog.host.refreshItemOcr()
                }
            }
            PanelMotion.Action {
                id: closeButton
                paletteTokens: dialog.tokens
                objectName: "closeOcrResultButton"
                text: qsTr("关闭")
                Layout.preferredHeight: 28
                onClicked: dialog.close()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: dialog.hasText || dialog.compact
            spacing: 6
            TextField {
                id: searchField
                objectName: "ocrResultSearchField"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredHeight: 28
                visible: dialog.hasText
                selectByMouse: true
                placeholderText: qsTr("查找识别文字")
                Accessible.name: qsTr("查找识别文字")
                color: dialog.tokens.ink
                placeholderTextColor: dialog.tokens.muted
                background: PanelMotion.Field {
                    paletteTokens: dialog.tokens
                    focused: searchField.activeFocus
                }
                onTextChanged: dialog.clearSearchMatches()
                onInputMethodComposingChanged: dialog.clearSearchMatches()
                Keys.onReturnPressed: function(event) { event.accepted = true; dialog.findNext() }
                Keys.onEnterPressed: function(event) { event.accepted = true; dialog.findNext() }
            }
            PanelMotion.Action {
                paletteTokens: dialog.tokens
                objectName: "findNextOcrResultButton"
                text: qsTr("下一处")
                Layout.preferredHeight: 28
                visible: dialog.hasText
                enabled: searchField.text.length > 0 && !searchField.inputMethodComposing
                onClicked: dialog.findNext()
            }
            PanelMotion.Action {
                paletteTokens: dialog.tokens
                objectName: "ocrResultTextButton"
                text: qsTr("文字")
                visible: dialog.compact
                Layout.fillWidth: !dialog.hasText
                Layout.minimumWidth: 36
                Layout.preferredWidth: 40
                Layout.preferredHeight: 26
                leftPadding: 4
                rightPadding: 4
                checkable: true
                checked: !dialog.imagePage
                onClicked: dialog.imagePage = false
            }
            PanelMotion.Action {
                paletteTokens: dialog.tokens
                objectName: "ocrResultImageButton"
                text: qsTr("图片")
                visible: dialog.compact
                Layout.fillWidth: !dialog.hasText
                Layout.minimumWidth: 36
                Layout.preferredWidth: 40
                Layout.preferredHeight: 26
                leftPadding: 4
                rightPadding: 4
                checkable: true
                checked: dialog.imagePage
                onClicked: dialog.imagePage = true
            }
        }
        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            columns: dialog.compact ? 1 : 2
            columnSpacing: 8
            rowSpacing: 0
            PanelImagePreview {
                objectName: "ocrResultImagePreview"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 0
                Layout.preferredWidth: 1
                visible: !dialog.compact || dialog.imagePage
                tokens: dialog.tokens
                compact: dialog.compact
                previewActive: dialog.visible && dialog.resultMatches
                itemKey: dialog.sourceBoardId + "\n" + dialog.itemId
                originalImageUrl: dialog.imageUrl
                imageWidth: dialog.resultMatches ? (dialog.details.imageWidth || 0) : 0
                imageHeight: dialog.resultMatches ? (dialog.details.imageHeight || 0) : 0
                imageLoading: dialog.resultMatches && !!dialog.details.imageLoading
                imageError: dialog.resultMatches ? (dialog.details.imageError || "") : ""
                words: dialog.words
                searchMatches: dialog.searchMatches
                activeMatch: dialog.activeMatch
            }
            PanelScrollView {
                id: resultScroll
                motionEnabled: dialog.tokens.motionEnabled
                objectName: "ocrResultScrollView"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 0
                Layout.preferredWidth: 1
                visible: !dialog.compact || !dialog.imagePage
                clip: true
                contentWidth: availableWidth
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                background: PanelMotion.Field {
                    paletteTokens: dialog.tokens
                    focused: resultBody.activeFocus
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
                    selectedTextColor: dialog.tokens.highContrast ? dialog.tokens.highlightedText : dialog.tokens.card
                    background: null
                    Accessible.name: qsTr("识别结果")
                    Accessible.description: dialog.statusText
                }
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
            PanelMotion.Action {
                paletteTokens: dialog.tokens
                objectName: "copyOcrResultButton"
                text: dialog.copyPending ? qsTr("正在复制…") : qsTr("复制结果")
                Layout.preferredHeight: 28
                enabled: !dialog.pending && !dialog.copyPending
                onClicked: dialog.host.copyOcrResult()
            }
        }
    }
}
