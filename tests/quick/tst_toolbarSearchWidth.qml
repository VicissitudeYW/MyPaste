// input: Synthetic valid board titles, search input and shared normal/contrast tokens.
// output: Real toolbar search geometry, text pixels, clear intents and keyboard navigation.
// pos: Standalone hidden/offscreen/software contracts without clipboard access.
import QtQuick
import QtQuick.Window
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 640
    height: 160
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
        navigationBoards: []
        selectedBoard: "board-a"
    }
    SignalSpy { id: selected; target: toolbar; signalName: "boardSelected" }
    SignalSpy { id: committed; target: toolbar; signalName: "searchCommitted" }
    SignalSpy { id: returned; target: toolbar; signalName: "searchReturnRequested" }
    TestCase {
        name: "ToolbarSearchWidth"
        when: windowShown
        readonly property string longTitle: "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW"
        readonly property var palettes: [
            {tag: "normal-light", dark: false, contrast: ({})},
            {tag: "normal-dark", dark: true, contrast: ({})},
            {tag: "hc-light", dark: false, contrast: {active: true,
                window: "#f5e6a8", windowText: "#192e63", highlight: "#8d1839", highlightedText: "#fbf3c9"}},
            {tag: "hc-dark", dark: true, contrast: {active: true,
                window: "#152a3d", windowText: "#f5e4a2", highlight: "#f1a96b", highlightedText: "#261330"}}
        ]
        function initTestCase() { tryCompare(fixtureFont, "status", FontLoader.Ready) }
        function init() {
            failOnWarning(/Binding loop detected/)
            fixture.width = 640
            toolbar.searchRequested = false
            findChild(toolbar, "searchField").text = ""
            tokens.dark = false
            tokens.contrastPalette = ({})
            selected.clear()
            committed.clear()
            returned.clear()
        }
        function boards(title) {
            return [
                {boardId: "history", title: "History", kind: "history", color: "#0076e8"},
                {boardId: "board-a", title: title, kind: "board", color: "#d26c21"},
                {boardId: "board-b", title: "Board B", kind: "board", color: "#21a77d"},
                {boardId: "board-c", title: "Board C", kind: "board", color: "#ba57a2"}
            ]
        }
        function prepare(data, width, title, text) {
            tokens.dark = data.dark
            tokens.contrastPalette = data.contrast
            fixture.width = width + 40
            toolbar.navigationBoards = boards(title)
            toolbar.selectedBoard = "board-a"
            toolbar.searchRequested = true
            const search = findChild(toolbar, "searchField")
            search.text = text
            toolbar.forceSearchFocus()
            mouseMove(fixture, fixture.width - 1, 140)
            wait(40)
            return search
        }
        function searchIcon(search) {
            for (const child of search.children) {
                if (typeof child.name !== "undefined" && child.name === "search") return child
            }
            fail("Real search icon was not found")
            return null
        }
        function fullyRevealed(button) {
            const view = findChild(toolbar, "boardNavigation")
            const point = button.mapToItem(view, 0, 0)
            return point.x >= -0.01 && point.x + button.width <= view.width + 0.01
        }
        function assertTextGeometry(search) {
            const clear = findChild(toolbar, "clearSearchButton")
            const icon = searchIcon(search)
            verify(toolbar.searchExpanded)
            compare(search.text, "query")
            verify(search.activeFocus)
            verify(clear.visible)
            const textWidth = search.width - search.leftPadding - search.rightPadding
            console.log("P03i", toolbar.width, toolbar.selectedBoardTitle.length,
                "field", search.width, "textWidth", textWidth,
                "navigation", toolbar.availableNavigationWidth)
            verify(textWidth >= tokens.toolbarIconSize,
                "Expanded search must retain at least one icon-width of text space; actual=" + textWidth)
            verify(icon.x + icon.width <= clear.x,
                "Search and clear icons must not overlap")
            const tail = findChild(toolbar, "createBoardButton")
            verify(tail !== null)
            compare(findChild(toolbar, "pasteStackButton"), null)
            compare(findChild(toolbar, "createTextItemButton"), null)
            const left = search.mapToItem(toolbar, 0, 0).x
            const right = tail.mapToItem(toolbar, tail.width, 0).x
            verify(left >= -0.01 && right <= toolbar.width + 0.01)
            verify(Math.abs((left + right) / 2 - toolbar.width / 2) < 1)
        }
        function hasTextPixels(search) {
            const frame = grabImage(fixture.parent)
            const origin = search.mapToItem(fixture.parent, search.leftPadding, 0)
            const scale = fixture.Screen.devicePixelRatio
            const width = search.width - search.leftPadding - search.rightPadding
            const cursor = search.cursorRectangle
            let ink = 0
            let inkColumns = 0
            for (let x = 0; x < width - 3; ++x) {
                if (x + search.leftPadding >= cursor.x - 1
                        && x + search.leftPadding <= cursor.x + cursor.width + 1) continue
                let columnHasInk = false
                for (let y = 4; y < search.height - 4; ++y) {
                    const pixel = frame.pixel(Math.round((origin.x + x) * scale), Math.round((origin.y + y) * scale))
                    if (Math.abs(pixel.r - tokens.ink.r) < 0.08
                            && Math.abs(pixel.g - tokens.ink.g) < 0.08
                            && Math.abs(pixel.b - tokens.ink.b) < 0.08) {
                        ++ink
                        columnHasInk = true
                    }
                }
                if (columnHasInk) ++inkColumns
            }
            return ink > 20 && inkColumns >= 3
        }
        function test_expandedSearchHasTextSpace_data() {
            const rows = []
            for (const palette of palettes) {
                for (const width of [600, 300, 216]) {
                    for (const longName of [false, true]) {
                        rows.push({tag: palette.tag + "-" + width + (longName ? "-long" : "-short"),
                            dark: palette.dark, contrast: palette.contrast, width: width, longName: longName})
                    }
                }
            }
            return rows
        }
        function test_expandedSearchHasTextSpace(data) {
            compare(longTitle.length, 40)
            const search = prepare(data, data.width, data.longName ? longTitle : "Board A", "query")
            compare(toolbar.width, data.width)
            assertTextGeometry(search)
            if (data.width === 600) {
                tryVerify(function() { return hasTextPixels(search) })
                grabImage(fixture.parent).save(data.tag + ".png")
            }
            compare(selected.count, 0)
            compare(committed.count, 1)
            compare(committed.signalArguments[0][0], "query")
        }
        function test_emptyCompactSearchKeepsTitles_data() { return palettes }
        function test_emptyCompactSearchKeepsTitles(data) {
            const search = prepare(data, 216, "Board A", "")
            for (const boardId of ["history", "board-a"]) {
                toolbar.selectedBoard = boardId
                wait(30)
                const button = findChild(toolbar, "boardButton:" + boardId)
                verify(button !== null)
                tryVerify(function() { return fullyRevealed(button) })
                verify(button.contentItem.children[2].truncated === false)
            }
            compare(committed.count, 0)
            compare(selected.count, 0)
        }
        function test_clearAndKeyboardNavigation_data() { return palettes }
        function test_clearAndKeyboardNavigation(data) {
            const search = prepare(data, 600, longTitle, "query")
            assertTextGeometry(search)
            keyClick(Qt.Key_Return)
            compare(returned.count, 1)
            compare(returned.signalArguments[0][0], "query")
            committed.clear()
            const clear = findChild(toolbar, "clearSearchButton")
            mouseClick(clear)
            tryCompare(search, "text", "")
            verify(search.activeFocus)
            verify(!toolbar.searchExpanded)
            compare(committed.count, 1)
            compare(committed.signalArguments[0][0], "")
            fixture.width = 256
            wait(30)
            const target = findChild(toolbar, "boardButton:board-c")
            verify(target !== null)
            for (let step = 0; step < 12 && !target.activeFocus; ++step) {
                keyClick(Qt.Key_Tab)
                wait(20)
                for (const boardId of ["history", "board-a", "board-b", "board-c"]) {
                    const button = findChild(toolbar, "boardButton:" + boardId)
                    if (button && button.activeFocus)
                        tryVerify(function() { return fullyRevealed(button) })
                }
            }
            verify(target.activeFocus)
            compare(selected.count, 0)
            keyClick(Qt.Key_Space)
            compare(selected.count, 1)
            compare(selected.signalArguments[0][0], "board-c")
        }
        function test_resizeAndRenamePreserveQuery_data() { return palettes }
        function test_resizeAndRenamePreserveQuery(data) {
            const search = prepare(data, 600, longTitle, "query")
            committed.clear()
            for (const width of [300, 216, 600]) {
                fixture.width = width + 40
                wait(30)
                assertTextGeometry(search)
            }
            toolbar.navigationBoards = boards("Board A")
            wait(30)
            assertTextGeometry(search)
            compare(search.width, 258)
            toolbar.navigationBoards = boards(longTitle)
            wait(30)
            assertTextGeometry(search)
            compare(committed.count, 0)
            compare(selected.count, 0)
        }
    }
}
