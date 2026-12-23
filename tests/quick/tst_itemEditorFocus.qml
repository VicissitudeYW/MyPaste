// input: Synthetic creation, plain/rich drafts and the real source item editor.
// output: Header geometry, format tooltips, Tab navigation, draft preservation and Return/submit behavior.
// pos: Standalone hidden/offscreen contract for the Quick item editor.
import QtQuick
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 640
    height: 480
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
    Panel.PanelTokens { id: tokens; uiFontFamily: fixtureFont.name; dark: false; regularLayout: true; motionEnabled: false }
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
            fixture.height = 480
            tokens.dark = false
            tokens.regularLayout = true
            tokens.contrastPalette = ({})
            tokens.motionEnabled = false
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
            compare(editor.font.family, tokens.uiFontFamily)
            compare(editor.font.pixelSize, tokens.bodySize)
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
        function verifyBodySurface(referenceStyle) {
            const scrollView = findChild(editor, "itemEditorScrollView")
            verify(scrollView !== null)
            const expectedBody = referenceStyle ? tokens.richTextEditorBody : tokens.card
            const expectedBorder = referenceStyle
                ? tokens.richTextEditorBodyBorder : tokens.cardBorder
            verify(Qt.colorEqual(scrollView.background.color, expectedBody),
                "editor body color was " + scrollView.background.color)
            verify(Qt.colorEqual(scrollView.background.border.color, expectedBorder),
                "editor body border was " + scrollView.background.border.color)
        }
        function test_editorBodySurfaceUsesLightReferenceStyle_data() { return rows() }
        function test_editorBodySurfaceUsesLightReferenceStyle(data) {
            const body = openDraft(data.operation)
            verifyBodySurface(true)
            const original = draftState(body)
            body.select(0, 2)
            compare(body.selectedText, body.getText(0, 2))
            verify(Qt.colorEqual(body.selectionColor, "#c2e2ff"))
            verify(Qt.colorEqual(body.selectedTextColor, tokens.ink))
            const cursor = visualItem(body, "itemEditorBodyCursor")
            verify(cursor !== null)
            verify(Qt.colorEqual(cursor.color, "#0088ff"))
            verify(cursor.width > 0 && cursor.height > 0)
            compareDraft(body, original)
        }
        function test_editorBodySurfaceFallsBackOutsideLightReferenceStyle_data() {
            return [
                {tag: "dark", dark: true, compact: false},
                {tag: "compact", dark: false, compact: true},
                {tag: "high-contrast", dark: false, compact: false, highContrast: true}
            ]
        }
        function test_editorBodySurfaceFallsBackOutsideLightReferenceStyle(data) {
            tokens.dark = data.dark
            if (data.highContrast) {
                tokens.contrastPalette = {active: true, window: "#000000", windowText: "#ffffff",
                    highlight: "#ffff00", highlightedText: "#000000"}
            }
            fixture.height = data.compact ? 220 : 480
            const body = openDraft("text")
            compare(editor.compact, data.compact)
            verifyBodySurface(false)
            verifyDefaultSelection(body)
        }
        function verifyDefaultSelection(field) {
            verify(Qt.colorEqual(field.selectionColor, field.palette.highlight))
            verify(Qt.colorEqual(field.selectedTextColor, field.palette.highlightedText))
            compare(field.cursorDelegate, null)
        }
        function test_themeChangePreservesSelectionAndRestoresCursor() {
            const body = openDraft("richText")
            body.select(1, 4)
            const selection = body.selectedText
            tokens.dark = true
            verifyDefaultSelection(body)
            compare(body.selectedText, selection)
            tokens.dark = false
            verify(Qt.colorEqual(body.selectionColor, "#c2e2ff"))
            verify(visualItem(body, "itemEditorBodyCursor") !== null)
            compare(body.selectedText, selection)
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
        function test_formatTipsPreserveSelectionAndFocus_data() {
            return [
                {tag: "light", dark: false, highContrast: false},
                {tag: "dark", dark: true, highContrast: false},
                {tag: "high-contrast", dark: false, highContrast: true}
            ]
        }
        function test_formatTipsPreserveSelectionAndFocus(data) {
            tokens.dark = data.dark
            if (data.highContrast) {
                tokens.contrastPalette = {active: true, window: "#000000", windowText: "#ffffff",
                    highlight: "#ffff00", highlightedText: "#000000"}
            }
            tokens.motionEnabled = true
            const body = openDraft("richText")
            body.select(1, 4)
            const selection = body.selectedText
            const original = draftState(body)
            for (const [name, label] of [["Bold", "粗体"], ["Italic", "斜体"],
                                          ["Underline", "下划线"], ["Strikeout", "删除线"]]) {
                const button = visualItem(editor.contentItem, "itemEditor" + name + "Button")
                verify(button !== null && button.visible)
                const tip = findChild(button, button.objectName + "Tip")
                verify(tip !== null)
                compare(tip.delay, 0)
                compare(tip.text, label)
                compare(tip.font.family, tokens.uiFontFamily)
                verify(Qt.colorEqual(tip.background.color, tokens.tooltipSurface))
                verify(Qt.colorEqual(tip.background.border.color, tokens.tooltipBorder))
                verify(Qt.colorEqual(tip.contentItem.color, tokens.tooltipInk))
                compare(tip.motionEnabled, !data.highContrast)
                mouseMove(button, button.width / 2, button.height / 2)
                tryCompare(tip, "visible", true)
                if (data.highContrast) {
                    compare(tip.opacity, 1)
                } else {
                    tryVerify(function() { return tip.opacity > 0 && tip.opacity < 1 }, 115)
                    if (name === "Bold") {
                        tokens.motionEnabled = false
                        compare(tip.opacity, 1)
                        tokens.motionEnabled = true
                    }
                    tryCompare(tip, "opacity", 1, 250)
                }
                verify(body.activeFocus)
                mouseMove(body, 8, 8)
                if (!data.highContrast) {
                    tryVerify(function() { return tip.opacity > 0 && tip.opacity < 1 }, 85)
                    if (name === "Bold") {
                        const interrupted = tip.opacity
                        mouseMove(button, button.width / 2, button.height / 2)
                        verify(tip.opacity > 0 && tip.opacity < 1)
                        verify(Math.abs(tip.opacity - interrupted) < 0.2)
                        tryCompare(tip, "opacity", 1, 250)
                        mouseMove(body, 8, 8)
                        tokens.motionEnabled = false
                        compare(tip.visible, false)
                        tokens.motionEnabled = true
                    }
                }
                tryCompare(tip, "visible", false, 200)
                verify(body.activeFocus)
                compare(body.selectedText, selection)
                compareDraft(body, original)
            }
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
            verifyDefaultSelection(title)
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
