// input: A fixed source identity, original color/version and shared host save commands.
// output: Local RGB/alpha drafts committed only by a successful guarded save.
// pos: Quick color editor for text HEX and native color MIME.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedDialog {
    id: editor
    motionEnabled: editor.tokens.motionEnabled
    objectName: "colorEditorDialog"
    required property var host
    required property var tokens
    required property real panelWidth
    required property real panelHeight
    property string sourceBoardId: ""
    property string itemId: ""
    property string editRevision: ""
    property string errorText: ""
    property bool editingAllowed: false
    property bool nativeColor: false
    property Item returnFocusItem: null
    readonly property bool compact: panelHeight < 240
    readonly property string rgbDigits: hexField.text.trim().replace(/^#/, "")
    readonly property bool rgbValid: /^#?[0-9a-fA-F]{6}$/.test(hexField.text.trim())
    readonly property real alphaValue: nativeColor ? Number(alphaField.text.trim()) : 255
    readonly property bool alphaValid: !nativeColor
        || (/^[0-9]{1,3}$/.test(alphaField.text.trim()) && alphaValue <= 255)
    readonly property bool inputMethodComposing: hexField.inputMethodComposing
        || (nativeColor && alphaField.inputMethodComposing)
    readonly property bool canSubmit: editingAllowed && rgbValid && alphaValid && !inputMethodComposing
    readonly property color draftColor: rgbValid && alphaValid
        ? Qt.rgba(parseInt(rgbDigits.slice(0, 2), 16) / 255,
                  parseInt(rgbDigits.slice(2, 4), 16) / 255,
                  parseInt(rgbDigits.slice(4, 6), 16) / 255, alphaValue / 255)
        : "transparent"
    readonly property string validationError: !editingAllowed ? ""
        : !rgbValid ? qsTr("请输入六位 HEX 色值")
        : !alphaValid ? qsTr("Alpha 必须为 0 到 255 的整数") : ""
    signal restoreFocusRequested(var previousFocus)
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize

    anchors.centerIn: parent
    width: Math.max(1, Math.min(360, panelWidth - 16))
    height: Math.max(1, Math.min(nativeColor ? 290 : 240, panelHeight - 16))
    padding: compact || width < 290 ? tokens.formCompactPadding : tokens.formPadding
    modal: true
    focus: true
    closePolicy: inputMethodComposing ? Popup.NoAutoClose : Popup.CloseOnEscape

    function openColor(boardId, stableId, previousFocus) {
        if (!boardId || !stableId || visible) return
        const details = host.itemColorEditorData(boardId, stableId)
        sourceBoardId = boardId
        itemId = stableId
        editRevision = details ? (details.editRevision || "") : ""
        editingAllowed = !!details && !!details.canEditColor
        nativeColor = !!details && !!details.nativeColor
        returnFocusItem = previousFocus
        hexField.text = editingAllowed ? details.rgbHex : ""
        alphaField.text = editingAllowed ? String(details.alpha) : "255"
        errorText = editingAllowed ? "" : (details && details.error ? details.error : host.status)
        open()
    }
    function submit() {
        if (!visible || !canSubmit) return
        const saved = host.editItemColor(sourceBoardId, itemId, hexField.text.trim(), alphaValue, editRevision)
        if (saved) close()
        else errorText = host.status || qsTr("保存失败，请重试")
    }
    function revealFocusedField() {
        if (!visible) return
        let field = null
        if (hexField.activeFocus) field = hexField
        else if (nativeColor && alphaField.activeFocus) field = alphaField
        const viewport = inputScroll.contentItem as Flickable
        if (!field || !viewport || viewport.height <= 0) return
        const top = field.mapToItem(viewport.contentItem, 0, 0).y
        const bottom = top + field.height
        let targetY = viewport.contentY
        if (top < targetY || field.height > viewport.height)
            targetY = top
        else if (bottom > targetY + viewport.height)
            targetY = bottom - viewport.height
        viewport.contentY = Math.max(0, Math.min(targetY,
            Math.max(0, viewport.contentHeight - viewport.height)))
    }
    function handleSubmitKey(event) {
        if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            && (event.modifiers & ~Qt.KeypadModifier) === Qt.ControlModifier) {
            event.accepted = true
            submit()
        }
    }
    onOpened: {
        hexField.forceActiveFocus()
        hexField.selectAll()
    }
    onClosed: {
        const previousFocus = returnFocusItem
        returnFocusItem = null
        editingAllowed = false
        hexField.clear()
        alphaField.clear()
        errorText = ""
        editRevision = ""
        nativeColor = false
        sourceBoardId = ""
        itemId = ""
        restoreFocusRequested(previousFocus)
    }
    background: Rectangle {
        objectName: "colorEditorSurface"
        color: editor.tokens.formSurface
        radius: editor.tokens.formRadius
        border.color: editor.tokens.formSurfaceBorder
    }
    contentItem: ColumnLayout {
        spacing: editor.compact ? 4 : 8
        Label {
            Layout.fillWidth: true
            visible: !editor.compact
            text: qsTr("编辑颜色")
            textFormat: Text.PlainText
            color: editor.tokens.ink
            font.pixelSize: editor.tokens.titleSize
            font.weight: Font.Medium
        }
        PanelScrollView {
            id: inputScroll
            objectName: "colorEditorScrollView"
            motionEnabled: editor.tokens.motionEnabled
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            onAvailableHeightChanged: Qt.callLater(editor.revealFocusedField)
            onContentHeightChanged: Qt.callLater(editor.revealFocusedField)
            ColumnLayout {
                width: inputScroll.availableWidth
                spacing: editor.compact ? 4 : 8
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: editor.compact ? 20 : 40
                    color: editor.tokens.searchBackground
                    border.color: editor.tokens.cardBorder
                    Rectangle {
                        objectName: "colorEditorSwatch"
                        anchors.fill: parent
                        anchors.margins: 1
                        color: editor.draftColor
                    }
                }
                Label {
                    text: qsTr("HEX 色值")
                    textFormat: Text.PlainText
                    color: editor.tokens.ink
                    font.pixelSize: editor.tokens.smallSize
                }
                TextField {
                    id: hexField
                    objectName: "colorEditorHexField"
                    Layout.fillWidth: true
                    Layout.preferredHeight: editor.compact ? 28 : 36
                    maximumLength: 7
                    selectByMouse: true
                    readOnly: !editor.editingAllowed
                    placeholderText: "#RRGGBB"
                    Accessible.name: qsTr("HEX 色值")
                    color: editor.tokens.ink
                    placeholderTextColor: editor.tokens.muted
                    background: PanelMotion.Field {
                        paletteTokens: editor.tokens
                        focused: hexField.activeFocus
                    }
                    onTextChanged: editor.errorText = ""
                    onActiveFocusChanged: if (activeFocus) Qt.callLater(editor.revealFocusedField)
                    Keys.onPressed: function(event) { editor.handleSubmitKey(event) }
                    KeyNavigation.tab: editor.nativeColor ? alphaField : cancelButton
                    KeyNavigation.backtab: saveButton
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: editor.nativeColor
                    Label {
                        text: qsTr("Alpha")
                        textFormat: Text.PlainText
                        color: editor.tokens.ink
                        font.pixelSize: editor.tokens.smallSize
                    }
                    TextField {
                        id: alphaField
                        objectName: "colorEditorAlphaField"
                        Layout.fillWidth: true
                        Layout.preferredHeight: editor.compact ? 28 : 36
                        maximumLength: 3
                        selectByMouse: true
                        readOnly: !editor.editingAllowed
                        Accessible.name: qsTr("Alpha")
                        color: editor.tokens.ink
                        background: PanelMotion.Field {
                            paletteTokens: editor.tokens
                            focused: alphaField.activeFocus
                        }
                        onTextChanged: editor.errorText = ""
                        onActiveFocusChanged: if (activeFocus) Qt.callLater(editor.revealFocusedField)
                        Keys.onPressed: function(event) { editor.handleSubmitKey(event) }
                        KeyNavigation.tab: cancelButton
                        KeyNavigation.backtab: hexField
                    }
                }
            }
        }
        Label {
            objectName: "colorEditorStatus"
            Layout.fillWidth: true
            text: editor.errorText || editor.validationError
            visible: text.length > 0
            textFormat: Text.PlainText
            color: editor.tokens.error
            font.pixelSize: editor.tokens.smallSize
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            Accessible.role: Accessible.StaticText
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            PanelMotion.Action {
                id: cancelButton
                paletteTokens: editor.tokens
                objectName: "cancelColorEditorButton"
                text: qsTr("取消")
                Layout.preferredHeight: 28
                KeyNavigation.backtab: editor.nativeColor ? alphaField : hexField
                onClicked: editor.close()
            }
            PanelMotion.Action {
                id: saveButton
                paletteTokens: editor.tokens
                objectName: "saveColorEditorButton"
                text: qsTr("保存")
                Layout.preferredHeight: 28
                enabled: editor.canSubmit
                onClicked: editor.submit()
            }
        }
    }
}
