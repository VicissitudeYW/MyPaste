// input: A fixed source board/item identity and explicit host editing commands.
// output: Local plain/rich text drafts committed with their opening MIME revision.
// pos: Quick item creation, alias and capability-checked text editing surface.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Dialog {
    id: editor
    objectName: "itemEditorDialog"
    required property var host
    required property var tokens
    required property real panelWidth
    required property real panelHeight
    property string operation: "create"
    property string sourceBoardId: ""
    property string itemId: ""
    property string errorText: ""
    property bool textEditingAllowed: true
    property string editRevision: ""
    property string initialFormattedText: ""
    property Item returnFocusItem: null
    readonly property bool renaming: operation === "rename"
    readonly property bool richTextEditing: operation === "richText"
    readonly property bool compact: panelHeight < 240
    readonly property bool inputMethodComposing: renaming
        ? editorTitle.inputMethodComposing : editorBody.inputMethodComposing
    readonly property bool canSubmit: !inputMethodComposing
        && (renaming || (textEditingAllowed && editorBody.length > 0))
    signal restoreFocusRequested(var previousFocus)

    anchors.centerIn: parent
    width: Math.max(1, Math.min(renaming ? 360 : 600, panelWidth - 16))
    height: Math.max(1, Math.min(renaming ? implicitHeight : 420, panelHeight - 16))
    padding: compact || width < 290 ? 8 : 14
    modal: true
    focus: true
    closePolicy: inputMethodComposing ? Popup.NoAutoClose : Popup.CloseOnEscape

    function openNew(boardId, previousFocus) {
        if (!boardId || visible) return
        operation = "create"
        sourceBoardId = boardId
        itemId = ""
        textEditingAllowed = true
        editRevision = ""
        initialFormattedText = ""
        returnFocusItem = previousFocus
        editorBody.text = ""
        errorText = ""
        open()
    }
    function openRename(boardId, stableId, currentAlias, previousFocus) {
        if (!boardId || !stableId || visible) return
        operation = "rename"
        sourceBoardId = boardId
        itemId = stableId
        textEditingAllowed = true
        editRevision = ""
        initialFormattedText = ""
        returnFocusItem = previousFocus
        editorTitle.text = currentAlias
        errorText = ""
        open()
    }
    function openText(boardId, stableId, previousFocus) {
        if (!boardId || !stableId || visible) return
        const details = host.itemEditorData(boardId, stableId)
        const richTextAllowed = !!details && !!details.canEditRichText
        operation = richTextAllowed ? "richText" : "text"
        sourceBoardId = boardId
        itemId = stableId
        textEditingAllowed = richTextAllowed || (!!details && !!details.canEditText)
        editRevision = textEditingAllowed ? (details.editRevision || "") : ""
        returnFocusItem = previousFocus
        editorBody.text = textEditingAllowed
            ? (richTextAllowed ? (details.html || "") : (details.text || "")) : ""
        initialFormattedText = richTextAllowed
            ? editorBody.getFormattedText(0, editorBody.length) : ""
        errorText = textEditingAllowed ? "" : (details && details.error ? details.error : host.status)
        open()
    }
    function submit() {
        if (!visible || !canSubmit) return
        let saved = false
        if (operation === "create")
            saved = !!host.createTextItem(sourceBoardId, editorBody.text)
        else if (renaming)
            saved = host.renameItem(sourceBoardId, itemId, editorTitle.text)
        else if (richTextEditing) {
            const formattedText = editorBody.getFormattedText(0, editorBody.length)
            if (formattedText === initialFormattedText) {
                close()
                return
            }
            saved = host.editItemRichText(sourceBoardId, itemId, formattedText, editRevision)
        } else
            saved = host.editItemText(sourceBoardId, itemId, editorBody.text, editRevision)
        if (saved)
            close()
        else
            errorText = host.status || qsTr("保存失败，请重试")
    }
    onOpened: {
        if (renaming) {
            editorTitle.forceActiveFocus()
            editorTitle.selectAll()
        } else {
            editorBody.forceActiveFocus()
            editorBody.cursorPosition = 0
        }
    }
    onClosed: {
        const previousFocus = returnFocusItem
        returnFocusItem = null
        editorTitle.clear()
        editorBody.clear()
        errorText = ""
        textEditingAllowed = true
        editRevision = ""
        initialFormattedText = ""
        operation = "create"
        sourceBoardId = ""
        itemId = ""
        restoreFocusRequested(previousFocus)
    }
    background: Rectangle {
        color: editor.tokens.card
        radius: 14
        border.color: editor.tokens.cardBorder
    }
    contentItem: ColumnLayout {
        spacing: editor.compact ? 4 : 8
        Label {
            Layout.fillWidth: true
            visible: !editor.compact
            text: editor.renaming ? qsTr("重命名")
                : editor.operation === "create" ? qsTr("新建文本") : qsTr("编辑正文")
            textFormat: Text.PlainText
            color: editor.tokens.ink
            font.pixelSize: editor.tokens.titleSize
            font.weight: Font.Medium
            elide: Text.ElideRight
        }
        TextField {
            id: editorTitle
            objectName: "itemEditorTitleField"
            Layout.fillWidth: true
            Layout.preferredHeight: editor.compact ? 28 : 36
            visible: editor.renaming
            maximumLength: 80
            selectByMouse: true
            placeholderText: qsTr("别名名称")
            Accessible.name: qsTr("别名名称")
            color: editor.tokens.ink
            placeholderTextColor: editor.tokens.muted
            background: Rectangle {
                radius: 6
                color: editor.tokens.searchBackground
                border.color: editorTitle.activeFocus ? editor.tokens.accent : editor.tokens.cardBorder
            }
            Keys.onReturnPressed: function(event) { event.accepted = true; editor.submit() }
            Keys.onEnterPressed: function(event) { event.accepted = true; editor.submit() }
            KeyNavigation.tab: cancelButton
        }
        Label {
            Layout.fillWidth: true
            visible: editor.renaming && !editor.compact
            text: qsTr("留空可清除别名")
            textFormat: Text.PlainText
            color: editor.tokens.muted
            font.pixelSize: editor.tokens.smallSize
            wrapMode: Text.Wrap
        }
        PanelScrollView {
            objectName: "itemEditorScrollView"
            motionEnabled: editor.tokens.motionEnabled
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            visible: !editor.renaming
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            background: Rectangle {
                radius: 6
                color: editor.tokens.searchBackground
                border.color: editorBody.activeFocus ? editor.tokens.accent : editor.tokens.cardBorder
            }
            TextArea {
                id: editorBody
                objectName: "itemEditorBodyField"
                textFormat: editor.richTextEditing ? TextEdit.RichText : TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                placeholderText: qsTr("输入文本")
                Accessible.name: qsTr("正文")
                readOnly: !editor.textEditingAllowed
                color: editor.tokens.ink
                placeholderTextColor: editor.tokens.muted
                background: null
                Keys.onPressed: function(event) {
                    if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                        && (event.modifiers & ~Qt.KeypadModifier) === Qt.ControlModifier) {
                        event.accepted = true
                        editor.submit()
                    }
                }
                KeyNavigation.priority: KeyNavigation.BeforeItem
                KeyNavigation.tab: cancelButton
                KeyNavigation.backtab: saveButton
            }
        }
        Label {
            objectName: "itemEditorStatus"
            Layout.fillWidth: true
            visible: editor.errorText.length > 0
            text: editor.errorText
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
            Button {
                id: cancelButton
                objectName: "cancelItemEditorButton"
                text: qsTr("取消")
                Layout.preferredHeight: 28
                KeyNavigation.backtab: editor.renaming ? editorTitle : editorBody
                onClicked: editor.close()
            }
            Button {
                id: saveButton
                objectName: "saveItemEditorButton"
                text: editor.operation === "create" ? qsTr("创建") : qsTr("保存")
                Layout.preferredHeight: 28
                enabled: editor.canSubmit
                onClicked: editor.submit()
            }
        }
    }
}
