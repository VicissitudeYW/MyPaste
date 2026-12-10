// input: Synthetic navigation, normal/high-contrast tokens and keyboard events.
// output: Real toolbar selected-board focus pixels, geometry and Tab visibility.
// pos: Standalone hidden/offscreen/software contracts with no clipboard access.
import QtQuick
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 640
    height: 140
    palette.windowText: tokens.ink
    palette.text: tokens.ink
    palette.buttonText: tokens.ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: tokens.accent
    palette.highlightedText: tokens.highlightedText
    background: Rectangle { color: tokens.surface }
    FontLoader { id: fixtureFont; source: "file:///C:/Windows/Fonts/segoeui.ttf" }
    Panel.PanelTokens { id: tokens; uiFontFamily: fixtureFont.name }
    Panel.PanelToolbar {
        id: toolbar
        x: 20
        y: 40
        width: fixture.width - 40
        tokens: tokens
        navigationBoards: [
            {boardId: "history", title: "History", kind: "history", color: "#0076e8"},
            {boardId: "board-a", title: "Board A", kind: "board", color: "#d26c21"},
            {boardId: "board-b", title: "Board B", kind: "board", color: "#21a77d"},
            {boardId: "board-c", title: "Board C", kind: "board", color: "#ba57a2"}
        ]
        selectedBoard: "history"
    }
    SignalSpy { id: selected; target: toolbar; signalName: "boardSelected" }
    TestCase {
        name: "ToolbarSelectedBoardFocus"
        when: windowShown
        readonly property var contrastPalettes: [
            {active: true, window: "#f5e6a8", windowText: "#192e63", highlight: "#8d1839", highlightedText: "#fbf3c9"},
            {active: true, window: "#152a3d", windowText: "#f5e4a2", highlight: "#f1a96b", highlightedText: "#261330"}
        ]
        function initTestCase() { tryCompare(fixtureFont, "status", FontLoader.Ready) }
        function init() {
            failOnWarning(/Binding loop detected/)
            fixture.width = 640
            tokens.dark = false
            tokens.contrastPalette = ({})
            toolbar.forceSearchFocus()
            toolbar.selectedBoard = "history"
            selected.clear()
            mouseMove(fixture, 630, 120)
            wait(40)
        }
        function paletteRows() {
            return [
                {tag: "normal-light", dark: false, contrast: -1},
                {tag: "normal-dark", dark: true, contrast: -1},
                {tag: "hc-light", dark: false, contrast: 0},
                {tag: "hc-dark", dark: true, contrast: 1}
            ]
        }
        function prepare(data, narrow) {
            fixture.width = narrow ? 256 : 640
            tokens.dark = data.dark
            tokens.contrastPalette = data.contrast < 0 ? ({}) : contrastPalettes[data.contrast]
            toolbar.selectedBoard = data.board || "board-b"
            toolbar.forceSearchFocus()
            mouseMove(fixture, fixture.width - 1, 120)
            wait(50)
            return findChild(toolbar, "boardButton:" + toolbar.selectedBoard)
        }
        function focusRing(board) { return findChild(board, "boardKeyboardFocusRing:" + board.modelData.boardId) }
        function isFullyRevealed(board) {
            const view = findChild(toolbar, "boardNavigation")
            const point = board.mapToItem(view, 0, 0)
            return point.x >= -0.01 && point.x + board.width <= view.width + 0.01
        }
        function tabToBoard(board, reverse, inspectEachBoard) {
            if (reverse) findChild(toolbar, "createBoardButton").forceActiveFocus(Qt.OtherFocusReason)
            for (let step = 0; step < 14; ++step) {
                keyClick(Qt.Key_Tab, reverse ? Qt.ShiftModifier : Qt.NoModifier)
                wait(20)
                if (inspectEachBoard) {
                    const ids = ["history", "board-a", "board-b", "board-c"]
                    for (let i = 0; i < ids.length; ++i) {
                        const current = findChild(toolbar, "boardButton:" + ids[i])
                        if (current && current.activeFocus) {
                            tryVerify(function() { return isFullyRevealed(current) })
                            if (tokens.highContrast && !current.checked) {
                                const ring = focusRing(current)
                                if (ring) verify(!ring.visible)
                            }
                        }
                    }
                }
                if (board.activeFocus) break
            }
            verify(board.activeFocus)
            verify(board.visualFocus)
            compare(board.focusReason, reverse ? Qt.BacktabFocusReason : Qt.TabFocusReason)
            compare(selected.count, 0)
            tryVerify(function() { return isFullyRevealed(board) })
            wait(30)
        }
        function compareLocalFrames(before, after, beforeOrigin, afterOrigin, board) {
            let different = 0
            for (let y = 0; y < Math.floor(board.height); ++y) {
                for (let x = 0; x < Math.floor(board.width); ++x) {
                    if (!Qt.colorEqual(before.pixel(Math.round(beforeOrigin.x) + x, Math.round(beforeOrigin.y) + y),
                            after.pixel(Math.round(afterOrigin.x) + x, Math.round(afterOrigin.y) + y))) ++different
                }
            }
            return different
        }
        function test_selectedBoardFocusPixels_data() {
            const rows = []
            for (const palette of paletteRows()) {
                for (const board of ["history", "board-b"]) {
                    for (const reverse of [false, true]) {
                        rows.push({tag: palette.tag + "-" + board + (reverse ? "-backtab" : "-tab"),
                            dark: palette.dark, contrast: palette.contrast, board: board, reverse: reverse})
                    }
                }
            }
            return rows
        }
        function test_selectedBoardFocusPixels(data) {
            const board = prepare(data, false)
            verify(board !== null)
            verify(board.checked)
            verify(!board.activeFocus)
            tryVerify(function() { return isFullyRevealed(board) })
            const width = board.width
            const height = board.height
            const beforeOrigin = board.mapToItem(fixture.parent, 0, 0)
            const before = grabImage(fixture.parent)
            tabToBoard(board, data.reverse, false)
            compare(board.width, width)
            compare(board.height, height)
            const afterOrigin = board.mapToItem(fixture.parent, 0, 0)
            const after = grabImage(fixture.parent)
            const changed = compareLocalFrames(before, after, beforeOrigin, afterOrigin, board)
            console.log("P03h", data.tag, "changedPixels", changed, "width", width, "height", height)
            before.save(data.tag + "-unfocused.png")
            after.save(data.tag + "-focused.png")
            verify(changed > 0, "Selected board keyboard focus requires visible pixels")
            const ring = focusRing(board)
            if (tokens.highContrast) {
                verify(ring !== null)
                verify(ring.visible)
                compare(ring.border.color, tokens.ink)
                compare(ring.width, board.background.width - 8)
                compare(ring.height, board.background.height - 8)
            } else if (ring) verify(!ring.visible)
            keyClick(Qt.Key_Space)
            compare(selected.count, 1)
            compare(selected.signalArguments[0][0], data.board)
            verify(findChild(toolbar, "searchField").activeFocus)
            if (ring) verify(!ring.visible)
        }
        function test_narrowTabRevealsFocus_data() {
            const rows = []
            for (const palette of paletteRows()) {
                for (const reverse of [false, true]) {
                    rows.push({tag: palette.tag + (reverse ? "-backtab" : "-tab"), dark: palette.dark,
                        contrast: palette.contrast, reverse: reverse, board: "board-b"})
                }
            }
            return rows
        }
        function test_narrowTabRevealsFocus(data) {
            const board = prepare(data, true)
            verify(board !== null)
            const view = findChild(toolbar, "boardNavigation")
            verify(view.contentWidth > view.width)
            const width = board.width
            const height = board.height
            tabToBoard(board, data.reverse, true)
            compare(board.width, width)
            compare(board.height, height)
            const ring = focusRing(board)
            if (tokens.highContrast) { verify(ring !== null); verify(ring.visible) }
            else if (ring) verify(!ring.visible)
            grabImage(fixture.parent).save("narrow-" + data.tag + ".png")
        }
        function test_highContrastRestoresWhileFocused_data() {
            return [{tag: "light", dark: false, contrast: 0}, {tag: "dark", dark: true, contrast: 1}]
        }
        function test_highContrastRestoresWhileFocused(data) {
            const board = prepare({dark: data.dark, contrast: -1, board: "history"}, false)
            tabToBoard(board, false, false)
            const origin = board.mapToItem(fixture.parent, 0, 0)
            const before = grabImage(fixture.parent)
            tokens.contrastPalette = contrastPalettes[data.contrast]
            const ring = focusRing(board)
            verify(ring !== null)
            tryCompare(ring, "visible", true)
            tokens.contrastPalette = ({})
            tryCompare(ring, "visible", false)
            wait(30)
            const restored = grabImage(fixture.parent)
            compare(compareLocalFrames(before, restored, origin, board.mapToItem(fixture.parent, 0, 0), board), 0)
        }
    }
}
