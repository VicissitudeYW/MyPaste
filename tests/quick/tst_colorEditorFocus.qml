// input: A synthetic native color, real source components and a fixed short viewport.
// output: Keyboard focus visibility through valid and invalid HEX states without saving.
// pos: Standalone hidden/offscreen contract for the Quick color editor.
import QtQuick
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 268
    height: 168
    font.family: fixtureFont.name
    font.pixelSize: tokens.bodySize
    palette.windowText: tokens.ink
    palette.text: tokens.ink
    palette.buttonText: tokens.ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: tokens.accent
    palette.highlightedText: tokens.highlightedText
    FontLoader { id: fixtureFont; source: "file:///C:/Windows/Fonts/segoeui.ttf" }
    Panel.PanelTokens { id: tokens; uiFontFamily: fixtureFont.name; dark: false; motionEnabled: false }
    QtObject {
        id: fakeHost
        property string status: ""
        property int saveCalls: 0
        function itemColorEditorData(boardId, itemId) {
            return {canEditColor: true, nativeColor: true, rgbHex: "#2468ac", alpha: 128, editRevision: ""}
        }
        function editItemColor(boardId, itemId, rgbHex, alpha, revision) {
            saveCalls += 1
            return false
        }
    }
    Panel.PanelColorEditor {
        id: editor
        host: fakeHost
        tokens: tokens
        panelWidth: fixture.width
        panelHeight: fixture.height
        font.family: fixtureFont.name
        font.pixelSize: tokens.bodySize
    }
    TestCase {
        name: "ColorEditorFocus"
        when: windowShown
        function initTestCase() { tryCompare(fixtureFont, "status", FontLoader.Ready) }
        function cleanup() { editor.close(); compare(fakeHost.saveCalls, 0) }
        function observe(label, field) {
            const viewport = findChild(editor, "colorEditorScrollView").contentItem
            const top = field.mapToItem(viewport.contentItem, 0, 0).y
            const record = {label: label, activeFocus: field.activeFocus,
                rootWidth: fixture.width, rootHeight: fixture.height,
                dialogWidth: editor.width, dialogHeight: editor.height,
                viewportHeight: viewport.height, contentHeight: viewport.contentHeight,
                contentY: viewport.contentY, fieldTop: top, fieldBottom: top + field.height,
                statusVisible: findChild(editor, "colorEditorStatus").visible,
                saveCalls: fakeHost.saveCalls}
            record.fullyVisible = top >= viewport.contentY - 1
                && top + field.height <= viewport.contentY + viewport.height + 1
            console.log("P04T_OBSERVATION " + JSON.stringify(record))
            return record
        }
        function test_shortWindowFieldsFollowKeyboardFocus() {
            failOnWarning(/Binding loop detected/)
            editor.openColor("synthetic-board", "synthetic-color", null)
            tryCompare(editor, "opened", true)
            const hex = findChild(editor, "colorEditorHexField")
            const alpha = findChild(editor, "colorEditorAlphaField")
            tryCompare(hex, "activeFocus", true)
            wait(30)
            const records = [observe("valid-hex", hex)]
            keyClick(Qt.Key_Tab)
            tryCompare(alpha, "activeFocus", true)
            wait(30)
            records.push(observe("valid-alpha", alpha))
            keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
            tryCompare(hex, "activeFocus", true)
            wait(30)
            records.push(observe("valid-back-hex", hex))
            hex.selectAll()
            keyClick(Qt.Key_Backspace)
            keyClick(Qt.Key_B)
            tryCompare(editor, "rgbValid", false)
            tryCompare(findChild(editor, "colorEditorStatus"), "visible", true)
            wait(30)
            records.push(observe("invalid-hex", hex))
            keyClick(Qt.Key_Tab)
            tryCompare(alpha, "activeFocus", true)
            wait(30)
            records.push(observe("invalid-alpha", alpha))
            keyClick(Qt.Key_Backtab, Qt.ShiftModifier)
            tryCompare(hex, "activeFocus", true)
            wait(30)
            records.push(observe("invalid-back-hex", hex))
            hex.text = "#2468ac"
            keyClick(Qt.Key_Tab)
            tryCompare(alpha, "activeFocus", true)
            alpha.selectAll()
            keyClick(Qt.Key_Backspace)
            keyClick(Qt.Key_A)
            tryCompare(editor, "alphaValid", false)
            wait(30)
            records.push(observe("held-alpha-validation", alpha))
            fixture.height = 220
            wait(30)
            fixture.height = 168
            wait(30)
            records.push(observe("held-alpha-shrink", alpha))
            editor.close()
            tryCompare(editor, "opened", false)
            editor.openColor("synthetic-board", "synthetic-color", null)
            tryCompare(editor, "opened", true)
            tryCompare(hex, "activeFocus", true)
            wait(30)
            records.push(observe("reopened-hex", hex))
            compare(fakeHost.saveCalls, 0)
            for (const record of records)
                verify(record.activeFocus && record.fullyVisible, JSON.stringify(record))
        }
    }
}
