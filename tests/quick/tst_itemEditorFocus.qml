// input: Synthetic creation, plain/rich drafts and the real source item editor.
// output: Header geometry, bidirectional Tab navigation, draft preservation and Return/submit behavior.
// pos: Standalone hidden/offscreen contract for the Quick item editor.
import QtQuick
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 640
    height: 480
    font.family: fixtureFont.name
    font.pixelSize: tokens.bodySize
    palette.windowText: tokens.ink
    palette.text: tokens.ink
    palette.buttonText: tokens.ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: tokens.accent
    palette.highlightedText: tokens.highlightedText
    readonly property string boardId: "synthetic-editor-board"
    readonly property string plainItemId: "synthetic-plain-item"
    readonly property string richItemId: "synthetic-rich-item"
    readonly property string plainDraft: "Plain draft\nSecond line"
    readonly property string richDraft: "<p><b>Rich draft</b></p><p><i>Second line</i></p>"
    readonly property string plainRevision: "synthetic-plain-revision"
    readonly property string richRevision: "synthetic-rich-revision"

    FontLoader { id: fixtureFont; source: "file:///C:/Windows/Fonts/segoeui.ttf" }
    Panel.PanelTokens { id: tokens; uiFontFamily: fixtureFont.name; dark: false; motionEnabled: false }
    QtObject {
        id: fakeHost
        property string status: ""
        property int createCalls: 0
        property int editTextCalls: 0
        property int editRichCalls: 0
        readonly property int totalCalls: createCalls + editTextCalls + editRichCalls
        property var lastCall: null

        function itemEditorData(boardId, itemId) {
            if (itemId === fixture.richItemId)
                return {canEditRichText: true, canEditText: false,
                    html: fixture.richDraft, editRevision: fixture.richRevision}
            return {canEditRichText: false, canEditText: true,
                text: fixture.plainDraft, editRevision: fixture.plainRevision}
        }
        function createTextItem(boardId, text) {
            createCalls += 1
            lastCall = {boardId: boardId, text: text}
            return true
        }
        function editItemText(boardId, itemId, text, revision) {
            editTextCalls += 1
            lastCall = {boardId: boardId, itemId: itemId, text: text, revision: revision}
            return true
        }
        function editItemRichText(boardId, itemId, html, revision) {
            editRichCalls += 1
            lastCall = {boardId: boardId, itemId: itemId, html: html, revision: revision}
            return true
        }
    }
    Panel.PanelItemEditor {
        id: editor
        host: fakeHost
        tokens: tokens
        panelWidth: fixture.width
        panelHeight: fixture.height
        font.family: fixtureFont.name
        font.pixelSize: tokens.bodySize
    }
    TestCase {
        name: "ItemEditorFocus"
        when: windowShown

        function initTestCase() { tryCompare(fixtureFont, "status", FontLoader.Ready) }
        function init() {
            failOnWarning(/Binding loop detected/)
            fakeHost.createCalls = 0
            fakeHost.editTextCalls = 0
            fakeHost.editRichCalls = 0
            fakeHost.lastCall = null
        }
        function cleanup() {
            editor.close()
            tryCompare(editor, "visible", false)
            tryCompare(editor, "sourceBoardId", "")
        }
        function rows() {
            return [
                {tag: "new", operation: "create"},
                {tag: "plain", operation: "text"},
                {tag: "rich", operation: "richText"}
            ]
        }
        function openDraft(operation) {
            compare(editor.visible, false)
            if (operation === "create")
                editor.openNew(fixture.boardId, null)
            else
                editor.openText(fixture.boardId,
                    operation === "richText" ? fixture.richItemId : fixture.plainItemId, null)
            tryCompare(editor, "opened", true)
            const body = findChild(editor, "itemEditorBodyField")
            verify(body !== null)
            tryCompare(body, "activeFocus", true)
            compare(editor.operation, operation)
            compare(editor.sourceBoardId, fixture.boardId)
            if (operation === "create") {
                keyClick("n")
                keyClick("e")
                keyClick("w")
                compare(body.text, "new")
            } else if (operation === "text") {
                compare(body.text, fixture.plainDraft)
                compare(editor.editRevision, fixture.plainRevision)
            } else {
                compare(body.textFormat, TextEdit.RichText)
                compare(editor.editRevision, fixture.richRevision)
                compare(body.getFormattedText(0, body.length), editor.initialFormattedText)
            }
            verify(editor.canSubmit)
            return body
        }
        function verifyHeaderHeight() {
            const header = findChild(editor, "itemEditorHeader")
            verify(header !== null)
            const expectedHeaderHeight = editor.compact ? 28 : 32
            verify(Math.abs(header.height - expectedHeaderHeight) < 0.5,
                "editor header expanded to " + header.height)
        }
        function verifyHeaderGeometry() {
            verifyHeaderHeight()
            const scrollView = findChild(editor, "itemEditorScrollView")
            verify(scrollView !== null)
            const expectedHeaderHeight = editor.compact ? 28 : 32
            const bodyTop = scrollView.mapToItem(editor.background, 0, 0).y
            verify(Math.abs(bodyTop - (editor.padding + expectedHeaderHeight
                + editor.contentItem.spacing)) < 0.5,
                "editor body starts at " + bodyTop)
            verify(scrollView.height > 0)
        }
        function visualItem(item, name) {
            if (item.objectName === name) return item
            for (const child of item.children) {
                const found = visualItem(child, name)
                if (found !== null) return found
            }
            return null
        }
        function draftState(body) {
            return {text: body.text,
                plainText: body.getText(0, body.length).replace(/\u2029/g, "\n"),
                formattedText: body.getFormattedText(0, body.length)}
        }
        function compareDraft(body, expected) {
            const actual = draftState(body)
            compare(actual.text, expected.text)
            compare(actual.plainText, expected.plainText)
            compare(actual.formattedText, expected.formattedText)
            compare(fakeHost.totalCalls, 0)
        }
        function test_tabNavigationPreservesDraft_data() { return rows() }
        function test_tabNavigationPreservesDraft(data) {
            const body = openDraft(data.operation)
            verifyHeaderGeometry()
            const cancel = findChild(editor, "cancelItemEditorButton")
            const save = findChild(editor, "saveItemEditorButton")
            verify(cancel !== null && save !== null)
            verify(save.enabled)
            const original = draftState(body)
            const forward = [cancel, save, body]
            for (const target of forward) {
                keyClick(Qt.Key_Tab)
                tryCompare(target, "activeFocus", true)
                compareDraft(body, original)
            }
            const backward = [save, cancel, body]
            for (const target of backward) {
                keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
                tryCompare(target, "activeFocus", true)
                compareDraft(body, original)
            }
        }
        function test_richTextArrowKeysKeepEditingFocus() {
            const body = openDraft("richText")
            verifyHeaderGeometry()
            const original = draftState(body)
            body.cursorPosition = body.length
            const lastPosition = body.cursorPosition
            keyClick(Qt.Key_Up)
            tryCompare(body, "activeFocus", true)
            verify(body.cursorPosition < lastPosition)
            keyClick(Qt.Key_Down)
            tryCompare(body, "activeFocus", true)
            compare(body.cursorPosition, lastPosition)
            compareDraft(body, original)
        }
        function test_renameKeepsHeaderAndActionsVisible() {
            editor.openRename(fixture.boardId, fixture.plainItemId, "Rename test", null)
            tryCompare(editor, "opened", true)
            compare(editor.operation, "rename")
            verifyHeaderHeight()
            const title = findChild(editor, "itemEditorTitleField")
            const cancel = findChild(editor, "cancelItemEditorButton")
            const save = findChild(editor, "saveItemEditorButton")
            verify(title !== null && title.activeFocus)
            verify(title.visible && title.width > 0 && title.height > 0)
            verify(cancel !== null && cancel.visible && cancel.height > 0)
            verify(save !== null && save.visible && save.height > 0)
        }
        function test_formatEndpointsDownReturnsToDraft() {
            const body = openDraft("richText")
            verifyHeaderGeometry()
            const original = draftState(body)
            verify(editor.formattingAllowed)
            for (const name of ["itemEditorBoldButton", "itemEditorStrikeoutButton"]) {
                const button = visualItem(editor.contentItem, name)
                verify(button !== null)
                button.forceActiveFocus(Qt.TabFocusReason)
                tryCompare(button, "activeFocus", true)
                keyClick(Qt.Key_Down)
                tryCompare(body, "activeFocus", true)
                compareDraft(body, original)
            }
        }
        function test_returnEditsAndControlReturnSubmitsOnce_data() { return rows() }
        function test_returnEditsAndControlReturnSubmitsOnce(data) {
            const body = openDraft(data.operation)
            const original = draftState(body)
            const originalLength = body.length
            keyClick(Qt.Key_End, Qt.ControlModifier)
            compare(body.cursorPosition, originalLength)
            keyClick(Qt.Key_Return)
            tryCompare(body, "length", originalLength + 1)
            compare(draftState(body).plainText, original.plainText + "\n")
            compare(fakeHost.totalCalls, 0)
            compare(editor.opened, true)
            tryCompare(body, "activeFocus", true)
            keyClick("x")
            tryCompare(body, "length", originalLength + 2)
            const submitted = draftState(body)
            compare(submitted.plainText, original.plainText + "\nx")
            if (data.operation === "richText")
                verify(submitted.formattedText !== original.formattedText)
            compare(fakeHost.totalCalls, 0)
            keyClick(Qt.Key_Return, Qt.ControlModifier)
            tryCompare(editor, "visible", false)
            tryCompare(editor, "sourceBoardId", "")
            compare(fakeHost.totalCalls, 1)
            compare(fakeHost.createCalls, data.operation === "create" ? 1 : 0)
            compare(fakeHost.editTextCalls, data.operation === "text" ? 1 : 0)
            compare(fakeHost.editRichCalls, data.operation === "richText" ? 1 : 0)
            compare(fakeHost.lastCall.boardId, fixture.boardId)
            if (data.operation === "create") {
                compare(fakeHost.lastCall.text, submitted.text)
            } else if (data.operation === "text") {
                compare(fakeHost.lastCall.itemId, fixture.plainItemId)
                compare(fakeHost.lastCall.text, submitted.text)
                compare(fakeHost.lastCall.revision, fixture.plainRevision)
            } else {
                compare(fakeHost.lastCall.itemId, fixture.richItemId)
                compare(fakeHost.lastCall.html, submitted.formattedText)
                compare(fakeHost.lastCall.revision, fixture.richRevision)
            }
        }
    }
}
