// input: A fixed source identity, host editing commands and parent-local work-area/anchor geometry.
// output: Local plain/rich text drafts committed with their opening MIME revision.
// pos: Quick item creation, alias and capability-checked text editing surface.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedDialog {
    id: editor
    motionEnabled: editor.tokens.motionEnabled
    font.family: editor.tokens.uiFontFamily
    font.pixelSize: editor.tokens.bodySize
    objectName: "itemEditorDialog"
    required property var host
    required property var tokens
    required property real panelWidth
    required property real panelHeight
    property bool separateTextWindow: false
    property rect availableWorkArea: Qt.rect(0, 0, panelWidth, panelHeight)
    property point anchorPoint: Qt.point(panelWidth / 2, panelHeight / 2)
    property string operation: "create"
    property string sourceBoardId: ""
    property string itemId: ""
    property string errorText: ""
    property bool textEditingAllowed: true
    property string editRevision: ""
    property string initialFormattedText: ""
    property Item returnFocusItem: null
    // Keep the chosen popup surface through closing and the operation reset.
    property bool textWindowActive: false
    readonly property bool renaming: operation === "rename"
    readonly property bool richTextEditing: operation === "richText"
    readonly property bool compact: resolvedPopupHeight < (renaming ? 128 : 240)
    readonly property bool pasteReferenceStyle: tokens.lightReferenceLayout && !compact
    readonly property bool editorBodyReferenceStyle: pasteReferenceStyle && !renaming
    readonly property color bubbleSurface: richTextEditing && pasteReferenceStyle
        ? tokens.richTextEditorBubble : tokens.floatingSurface
    readonly property color bubbleBorder: richTextEditing && pasteReferenceStyle
        ? tokens.richTextEditorBubbleBorder : tokens.floatingBorder
    readonly property bool inputMethodComposing: renaming
        ? editorTitle.inputMethodComposing : editorBody.inputMethodComposing
    readonly property bool canSubmit: !inputMethodComposing
        && (renaming || (textEditingAllowed && editorBody.length > 0))
    readonly property var formatSelection: editorBody["cursorSelection"] || null
    readonly property bool richTextToolsAvailable: richTextEditing && formatSelection !== null
    readonly property bool formattingAllowed: richTextToolsAvailable
        && textEditingAllowed && !inputMethodComposing
    readonly property rect popupWorkArea: textWindowActive
        && availableWorkArea.width > 0 && availableWorkArea.height > 0
        ? availableWorkArea : Qt.rect(0, 0, Math.max(1, panelWidth), Math.max(1, panelHeight))
    readonly property real workAreaMargin: Math.max(0, Math.min(tokens.floatingMargin,
        (Math.min(popupWorkArea.width, popupWorkArea.height) - 1) / 2))
    // Geometry must not depend on Dialog's content-derived implicit size.
    readonly property real resolvedPopupWidth: Math.max(1, Math.min(renaming ? 360 : 600,
        popupWorkArea.width - workAreaMargin * 2))
    readonly property real resolvedPopupHeight: Math.max(1, Math.min(renaming ? 144 : 420,
        popupWorkArea.height - workAreaMargin * 2))
    readonly property real contentInset: compact || resolvedPopupWidth < 290
        ? 8 : tokens.floatingPadding
    readonly property real bubbleRadius: renaming ? 14
        : compact ? 18 : tokens.floatingRadius
    readonly property real arrowHeight: textWindowActive
        ? Math.min(compact ? 10 : 14, resolvedPopupHeight / 12) : 0
    readonly property real arrowHalfWidth: Math.min(14, resolvedPopupWidth / 4)
    readonly property real arrowInset: Math.min(resolvedPopupWidth / 2, bubbleRadius + arrowHalfWidth)
    readonly property real arrowCenter: Math.max(arrowInset,
        Math.min(resolvedPopupWidth - arrowInset, anchorPoint.x - x))
    signal restoreFocusRequested(var previousFocus)

    title: renaming ? qsTr("重命名")
        : operation === "create" ? qsTr("新建文本") : qsTr("编辑正文")
    header: null
    footer: null
    popupType: textWindowActive ? Popup.Window : Popup.Item
    margins: -1
    implicitWidth: resolvedPopupWidth
    implicitHeight: resolvedPopupHeight
    width: resolvedPopupWidth
    height: resolvedPopupHeight
    x: Math.max(popupWorkArea.x + workAreaMargin,
        Math.min((textWindowActive ? anchorPoint.x : panelWidth / 2) - resolvedPopupWidth / 2,
            popupWorkArea.x + popupWorkArea.width - resolvedPopupWidth - workAreaMargin))
    y: Math.max(popupWorkArea.y + workAreaMargin,
        Math.min(textWindowActive ? anchorPoint.y - resolvedPopupHeight - 4
            : (panelHeight - resolvedPopupHeight) / 2,
            popupWorkArea.y + popupWorkArea.height - resolvedPopupHeight - workAreaMargin))
    padding: contentInset
    bottomPadding: contentInset + arrowHeight
    modal: true
    dim: !(richTextEditing && pasteReferenceStyle)
    focus: true
    closePolicy: inputMethodComposing ? Popup.NoAutoClose : Popup.CloseOnEscape

    function openNew(boardId, previousFocus) {
        if (!boardId || visible) return
        operation = "create"
        textWindowActive = separateTextWindow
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
        textWindowActive = false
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
        textWindowActive = separateTextWindow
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
    function setTextFormat(attribute, enabled) {
        if (!formattingAllowed) return
        const start = editorBody.selectionStart
        const end = editorBody.selectionEnd
        const backwards = end > start && editorBody.cursorPosition === start
        formatSelection.font[attribute] = enabled
        editorBody.forceActiveFocus()
        if (start === end)
            editorBody.cursorPosition = start
        else
            editorBody.select(backwards ? end : start, backwards ? start : end)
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
    background: Item {
        Rectangle {
            id: bubble
            objectName: "itemEditorBubble"
            width: parent.width
            height: Math.max(0, parent.height - editor.arrowHeight)
            radius: editor.bubbleRadius
            color: editor.bubbleSurface
            border.color: editor.bubbleBorder
        }
        Canvas {
            objectName: "itemEditorArrow"
            visible: editor.textWindowActive
            x: editor.arrowCenter - editor.arrowHalfWidth
            y: bubble.height - 1
            width: editor.arrowHalfWidth * 2
            height: editor.arrowHeight + 1
            property color fillColor: editor.bubbleSurface
            property color strokeColor: editor.bubbleBorder
            onFillColorChanged: requestPaint()
            onStrokeColorChanged: requestPaint()
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                const context = getContext("2d")
                context.clearRect(0, 0, width, height)
                context.beginPath()
                context.moveTo(0, 0)
                context.lineTo(width / 2, height - 0.5)
                context.lineTo(width, 0)
                context.closePath()
                context.fillStyle = fillColor
                context.fill()
                context.beginPath()
                context.moveTo(0.5, 0)
                context.lineTo(width / 2, height - 0.5)
                context.lineTo(width - 0.5, 0)
                context.strokeStyle = strokeColor
                context.lineWidth = 1
                context.stroke()
            }
        }
    }
    contentItem: ColumnLayout {
        spacing: editor.compact ? 4 : 8
        RowLayout {
            objectName: "itemEditorHeader"
            Layout.fillWidth: true
            // The toolbar is a fixed header. Without this explicit constraint
            // the layout's default fillHeight lets the center spacer absorb
            // the dialog's spare height and pushes the editor body down.
            Layout.fillHeight: false
            Layout.preferredHeight: editor.compact ? 28 : 32
            spacing: editor.resolvedPopupWidth < 290 ? 4 : 8
            Button {
                id: cancelButton
                hoverEnabled: true
                objectName: "cancelItemEditorButton"
                text: qsTr("取消")
                implicitWidth: editor.resolvedPopupWidth < 290 ? 48 : 68
                implicitHeight: editor.compact ? 28 : 32
                leftPadding: 8
                rightPadding: 8
                font.pixelSize: editor.tokens.bodySize
                contentItem: Text {
                    text: cancelButton.text
                    font: cancelButton.font
                    color: editor.tokens.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: PanelMotion.Surface {
                    paletteTokens: editor.tokens
                    pressed: cancelButton.down
                    radius: height / 2
                    fillColor: cancelButton.down ? editor.tokens.toolbarPressed
                        : cancelButton.hovered ? editor.tokens.toolbarHover
                        : editor.tokens.navigationSelected
                    outlineWidth: cancelButton.visualFocus ? 2 : 0
                    border.color: editor.tokens.accent
                }
                // Handle the draft cycle before KeyNavigation's automatic reverse links.
                Keys.priority: Keys.BeforeItem
                Keys.onTabPressed: function(event) {
                    event.accepted = true
                    const input = editor.renaming ? editorTitle : editorBody
                    const target = saveButton.enabled ? saveButton : input
                    target.forceActiveFocus(Qt.TabFocusReason)
                }
                Keys.onBacktabPressed: function(event) {
                    event.accepted = true
                    const input = editor.renaming ? editorTitle : editorBody
                    input.forceActiveFocus(Qt.BacktabFocusReason)
                }
                Keys.onUpPressed: function(event) {
                    event.accepted = editor.formattingAllowed
                    if (event.accepted)
                        formatButtons.itemAt(0).forceActiveFocus(Qt.TabFocusReason)
                }
                onClicked: editor.close()
            }
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                implicitHeight: editor.compact ? 28 : 32
                Label {
                    anchors.centerIn: parent
                    width: parent.width
                    visible: !editor.richTextToolsAvailable && !editor.compact
                    text: editor.title
                    textFormat: Text.PlainText
                    horizontalAlignment: Text.AlignHCenter
                    color: editor.tokens.ink
                    font.pixelSize: editor.tokens.titleSize
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                }
                Row {
                    anchors.centerIn: parent
                    spacing: 2
                    visible: editor.richTextToolsAvailable
                    enabled: editor.formattingAllowed
                    Repeater {
                        id: formatButtons
                        model: [
                            {attribute: "bold", label: qsTr("粗体"), glyph: "B", name: "itemEditorBoldButton"},
                            {attribute: "italic", label: qsTr("斜体"), glyph: "I", name: "itemEditorItalicButton"},
                            {attribute: "underline", label: qsTr("下划线"), glyph: "U", name: "itemEditorUnderlineButton"},
                            {attribute: "strikeout", label: qsTr("删除线"), glyph: "S", name: "itemEditorStrikeoutButton"}
                        ]
                        ToolButton {
                            id: formatButton
                            hoverEnabled: true
                            required property var modelData
                            required property int index
                            objectName: modelData.name
                            text: modelData.glyph
                            width: editor.resolvedPopupWidth < 290 ? 24 : 32
                            height: editor.compact ? 28 : 32
                            padding: 0
                            checkable: true
                            checked: editor.formatSelection
                                ? editor.formatSelection.font[modelData.attribute] : false
                            opacity: enabled ? 1 : editor.tokens.disabledOpacity
                            font.pixelSize: editor.resolvedPopupWidth < 290 ? 16 : 18
                            font.bold: modelData.attribute === "bold"
                            font.italic: modelData.attribute === "italic"
                            font.underline: modelData.attribute === "underline"
                            font.strikeout: modelData.attribute === "strikeout"
                            Accessible.name: modelData.label
                            PanelMotion.Hint {
                                objectName: formatButton.objectName + "Tip"
                                paletteTokens: editor.tokens
                                requested: formatButton.hovered && !formatButton.down
                                text: formatButton.modelData.label
                            }
                            contentItem: Text {
                                text: formatButton.text
                                font: formatButton.font
                                color: labelTint.value
                                PanelMotion.Tint {
                                    id: labelTint
                                    motionEnabled: editor.tokens.motionEnabled
                                    destination: formatButton.checked ? editor.tokens.accent : editor.tokens.ink
                                }
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: PanelMotion.Surface {
                                paletteTokens: editor.tokens
                                pressed: formatButton.down
                                readonly property bool referenceStyle: editor.tokens.lightReferenceLayout
                                    && !editor.compact
                                width: referenceStyle ? Math.min(parent.width, parent.height) : parent.width
                                height: referenceStyle ? Math.min(parent.width, parent.height) : parent.height
                                anchors.centerIn: parent
                                fillColor: formatButton.down || (!referenceStyle && formatButton.checked)
                                    ? editor.tokens.toolbarPressed
                                    : formatButton.hovered ? editor.tokens.toolbarHover : "transparent"
                                radius: referenceStyle ? width / 2 : 7
                                outlineWidth: formatButton.visualFocus ? 2 : 0
                                border.color: editor.tokens.accent
                            }
                            KeyNavigation.priority: KeyNavigation.BeforeItem
                            KeyNavigation.tab: index < 3 ? formatButtons.itemAt(index + 1) : saveButton
                            KeyNavigation.backtab: index > 0 ? formatButtons.itemAt(index - 1) : cancelButton
                            KeyNavigation.left: index > 0 ? formatButtons.itemAt(index - 1) : cancelButton
                            KeyNavigation.right: index < 3 ? formatButtons.itemAt(index + 1) : saveButton
                            Keys.onDownPressed: function(event) {
                                event.accepted = true
                                editorBody.forceActiveFocus(Qt.TabFocusReason)
                            }
                            onClicked: editor.setTextFormat(modelData.attribute, checked)
                        }
                    }
                }
            }
            Button {
                id: saveButton
                hoverEnabled: true
                objectName: "saveItemEditorButton"
                text: editor.operation === "create" ? qsTr("创建") : qsTr("保存")
                implicitWidth: editor.resolvedPopupWidth < 290 ? 48 : 68
                implicitHeight: editor.compact ? 28 : 32
                leftPadding: 8
                rightPadding: 8
                font.pixelSize: editor.tokens.bodySize
                enabled: editor.canSubmit
                opacity: enabled ? 1 : editor.tokens.disabledOpacity
                contentItem: Text {
                    text: saveButton.text
                    font: saveButton.font
                    color: editor.tokens.highlightedText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: PanelMotion.Surface {
                    paletteTokens: editor.tokens
                    pressed: saveButton.down
                    radius: height / 2
                    fillColor: editor.tokens.highContrast ? editor.tokens.accent
                        : saveButton.down ? Qt.darker(editor.tokens.accent, 1.18)
                        : saveButton.hovered ? Qt.darker(editor.tokens.accent, 1.08) : editor.tokens.accent
                    outlineWidth: saveButton.visualFocus ? 2 : 0
                    border.color: editor.tokens.ink
                }
                Keys.priority: Keys.BeforeItem
                Keys.onTabPressed: function(event) {
                    event.accepted = true
                    const input = editor.renaming ? editorTitle : editorBody
                    input.forceActiveFocus(Qt.TabFocusReason)
                }
                Keys.onBacktabPressed: function(event) {
                    event.accepted = true
                    cancelButton.forceActiveFocus(Qt.BacktabFocusReason)
                }
                Keys.onUpPressed: function(event) {
                    event.accepted = editor.formattingAllowed
                    if (event.accepted)
                        formatButtons.itemAt(3).forceActiveFocus(Qt.TabFocusReason)
                }
                onClicked: editor.submit()
            }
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
            background: PanelMotion.Field {
                paletteTokens: editor.tokens
                focused: editorTitle.activeFocus
            }
            Keys.onReturnPressed: function(event) { event.accepted = true; editor.submit() }
            Keys.onEnterPressed: function(event) { event.accepted = true; editor.submit() }
            KeyNavigation.tab: cancelButton
            KeyNavigation.backtab: saveButton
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
                radius: editor.compact ? 10 : editor.tokens.floatingInnerRadius
                color: editor.editorBodyReferenceStyle
                    ? editor.tokens.richTextEditorBody : editor.tokens.card
                border.color: editor.editorBodyReferenceStyle
                    ? editor.tokens.richTextEditorBodyBorder : editor.tokens.cardBorder
            }
            TextArea {
                id: editorBody
                objectName: "itemEditorBodyField"
                textFormat: editor.richTextEditing ? TextEdit.RichText : TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                persistentSelection: true
                padding: editor.compact ? 8 : 14
                font.pixelSize: editor.compact ? editor.tokens.bodySize : editor.tokens.titleSize
                placeholderText: qsTr("输入文本")
                Accessible.name: qsTr("正文")
                readOnly: !editor.textEditingAllowed
                color: editor.tokens.ink
                placeholderTextColor: editor.tokens.muted
                selectionColor: editor.editorBodyReferenceStyle ? editor.tokens.editorSelection : palette.highlight
                selectedTextColor: editor.editorBodyReferenceStyle ? editor.tokens.ink : palette.highlightedText
                cursorDelegate: editor.editorBodyReferenceStyle ? bodyCursor : null
                Component {
                    id: bodyCursor
                    Rectangle {
                        id: caret
                        objectName: "itemEditorBodyCursor"
                        width: 2
                        color: editor.tokens.editorCursor
                        readonly property bool active: editorBody.activeFocus && editorBody.cursorVisible
                            && !editorBody.readOnly
                        property bool lit: true
                        opacity: active && lit ? 1 : 0
                        Timer {
                            id: blink
                            interval: Math.max(1, Application.styleHints.cursorFlashTime / 2)
                            running: caret.active && Application.styleHints.cursorFlashTime > 0
                            repeat: true
                            onTriggered: caret.lit = !caret.lit
                            onRunningChanged: caret.lit = true
                        }
                        Connections {
                            target: editorBody
                            function onCursorPositionChanged() {
                                caret.lit = true
                                if (blink.running) blink.restart()
                            }
                        }
                    }
                }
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
    }
}
