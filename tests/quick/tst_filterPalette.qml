// input: Synthetic filter options, the panel palettes and normal pointer/keyboard input.
// output: Real source-component contracts for filter foreground/background state pairs.
// pos: Hidden offscreen/software coverage; full-host narrow keyboard behavior stays in ApplicationContracts.
import QtQuick
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 640
    height: 220
    font.family: "Microsoft YaHei"
    font.pixelSize: 14
    palette.windowText: tokens.ink
    palette.text: tokens.ink
    palette.buttonText: tokens.ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: tokens.accent
    palette.highlightedText: tokens.highContrast ? tokens.highlightedText : "#ffffff"
    // ThemeManager supplies these normal window roles in the full application.
    palette.window: tokens.highContrast ? tokens.surface : tokens.dark ? "#151a22" : "#efefef"
    palette.toolTipBase: tokens.card
    palette.toolTipText: tokens.ink
    background: Rectangle { color: fixture.palette.window }

    Panel.PanelTokens { id: tokens; uiFontFamily: fixture.font.family }
    Panel.PanelSearchFilters {
        id: filters
        x: 10
        y: 20
        width: 620
        height: 28
        controlHeight: 28
        typeOptions: [{label: "All types", value: 0}, {label: "Text", value: 1}]
        sourceOptions: [{label: "All sources", value: ""}, {label: "ScopeA", value: "ScopeA"}]
        periodOptions: [{label: "Any time", value: 0}, {label: "Today", value: 1}]
        contentType: 0
        sourceApp: ""
        period: 0
        filtersActive: false
    }
    SignalSpy { id: changed; target: filters; signalName: "filtersChanged" }
    TestCase {
        name: "FilterPaletteStates"
        when: windowShown
        readonly property var boxNames: ["searchTypeFilter", "searchSourceFilter", "searchPeriodFilter"]
        readonly property var highContrastPalettes: [
            {active: true, window: "#f5e6a8", windowText: "#192e63", highlight: "#8d1839", highlightedText: "#fbf3c9"},
            {active: true, window: "#152a3d", windowText: "#f5e4a2", highlight: "#f1a96b", highlightedText: "#261330"}
        ]
        function init() { failOnWarning(/Binding loop detected/) }
        function rows() {
            return [
                {tag: "normal-light", dark: false, contrast: -1},
                {tag: "normal-dark", dark: true, contrast: -1},
                {tag: "hc-light-on-light", dark: false, contrast: 0},
                {tag: "hc-dark-on-light", dark: false, contrast: 1},
                {tag: "hc-light-on-dark", dark: true, contrast: 0},
                {tag: "hc-dark-on-dark", dark: true, contrast: 1}
            ]
        }
        function applyPalette(data) {
            tokens.dark = data.dark
            tokens.contrastPalette = data.contrast < 0 ? ({}) : highContrastPalettes[data.contrast]
            // This guard lets the red contract execute the unmodified component.
            if (typeof filters.highContrast !== "undefined") filters.highContrast = tokens.highContrast
            for (let i = 0; i < boxNames.length; ++i) boxAt(i).currentIndex = 0
            mouseMove(fixture, 630, 180)
            wait(30)
        }
        function boxAt(index) {
            const box = findChild(filters, boxNames[index])
            verify(box !== null)
            return box
        }
        function openWithKeyboard(box) {
            box.forceActiveFocus(Qt.TabFocusReason)
            tryVerify(function() { return box.activeFocus })
            keyClick(Qt.Key_Space)
            tryCompare(box.popup, "visible", true)
            box.popup.contentItem.forceLayout()
            wait(20)
        }
        function closeWithKeyboard(box) {
            if (box.popup.visible) {
                keyClick(Qt.Key_Escape)
                tryCompare(box.popup, "visible", false)
            }
        }
        function luminance(color) {
            function linear(value) {
                return value <= 0.04045 ? value / 12.92 : Math.pow((value + 0.055) / 1.055, 2.4)
            }
            return 0.2126 * linear(color.r) + 0.7152 * linear(color.g) + 0.0722 * linear(color.b)
        }
        function ratio(first, second) {
            const a = luminance(first)
            const b = luminance(second)
            return (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05)
        }
        function rowBackground(box, row) {
            return row.background.visible && row.background.color.a > 0
                ? row.background.color : box.popup.background.color
        }
        function assertPair(box, row, state, highContrast, saveName) {
            const foreground = row.contentItem.color
            const background = rowBackground(box, row)
            const contrast = ratio(foreground, background)
            console.log("P03g", state, "foreground", foreground, "background", background, "contrast", contrast)
            verify(contrast >= 4.5, state + " contrast=" + contrast)
            compare(row.contentItem.textFormat, Text.PlainText)
            if (row.background.visible) {
                let frame
                const point = row.mapToItem(fixture.parent, row.width - 4, row.height / 2)
                tryVerify(function() {
                    frame = grabImage(fixture.parent)
                    return Qt.colorEqual(frame.pixel(Math.round(point.x), Math.round(point.y)), background)
                }, 1000, state + " actual background frame")
                const textOrigin = row.contentItem.mapToItem(fixture.parent, 0, 0)
                let inkPixels = 0
                for (let y = Math.ceil(textOrigin.y); y < textOrigin.y + row.contentItem.height; ++y) {
                    for (let x = Math.ceil(textOrigin.x); x < textOrigin.x + row.contentItem.width; ++x) {
                        const pixel = frame.pixel(x, y)
                        const inkDistance = Math.pow(pixel.r - foreground.r, 2)
                            + Math.pow(pixel.g - foreground.g, 2) + Math.pow(pixel.b - foreground.b, 2)
                        const backgroundDistance = Math.pow(pixel.r - background.r, 2)
                            + Math.pow(pixel.g - background.g, 2) + Math.pow(pixel.b - background.b, 2)
                        if (pixel.a > 0.9 && inkDistance < backgroundDistance) ++inkPixels
                    }
                }
                verify(inkPixels >= 2, state + " actual text frame")
                if (saveName) frame.save(saveName)
            }
            if (highContrast) {
                const emphasized = row.enabled && (row.highlighted || row.down || row.visualFocus)
                compare(foreground, emphasized ? tokens.highlightedText : tokens.ink)
                compare(background, emphasized ? tokens.accent : tokens.card)
            }
        }
        function cleanup() {
            for (let i = 0; i < boxNames.length; ++i) {
                const box = boxAt(i)
                box.enabled = true
                const list = box.popup.contentItem
                for (let row = 0; row < list.count; ++row) {
                    const item = list.itemAtIndex(row)
                    if (item) item.enabled = true
                }
                box.popup.close()
            }
            tokens.contrastPalette = ({})
            if (typeof filters.highContrast !== "undefined") filters.highContrast = false
            changed.clear()
        }
        function test_highlightedContrast_data() { return rows() }
        function test_highlightedContrast(data) {
            applyPalette(data)
            for (let i = 0; i < boxNames.length; ++i) {
                const box = boxAt(i)
                openWithKeyboard(box)
                const row = box.popup.contentItem.itemAtIndex(0)
                verify(row !== null)
                verify(row.highlighted)
                assertPair(box, row, "highlighted", tokens.highContrast,
                    "p03g-" + data.tag + "-filter-" + i + ".png")
                closeWithKeyboard(box)
            }
        }
        function test_normalPressedAndDisabled_data() { return rows() }
        function test_normalPressedAndDisabled(data) {
            applyPalette(data)
            for (let i = 0; i < boxNames.length; ++i) {
                const box = boxAt(i)
                changed.clear()
                mousePress(box, box.width / 2, box.height / 2)
                tryCompare(box, "down", true)
                if (tokens.highContrast) {
                    compare(box.contentItem.color, tokens.highlightedText)
                    compare(box.background.color, tokens.accent)
                    compare(box.indicator.color, tokens.highlightedText)
                    verify(ratio(box.contentItem.color, box.background.color) >= 4.5)
                }
                mouseRelease(box, box.width / 2, box.height / 2)
                closeWithKeyboard(box)
                mouseMove(fixture, 630, 180)
                openWithKeyboard(box)
                const list = box.popup.contentItem
                const first = list.itemAtIndex(0)
                const second = list.itemAtIndex(1)
                verify(first !== null && second !== null)
                verify(!second.highlighted)
                assertPair(box, second, "ordinary", tokens.highContrast)
                keyClick(Qt.Key_Down)
                tryCompare(box, "highlightedIndex", 1)
                mousePress(second, second.width / 2, second.height / 2)
                tryCompare(second, "down", true)
                assertPair(box, second, "pressed", tokens.highContrast)
                mouseRelease(second, second.width / 2, second.height / 2)
                tryCompare(changed, "count", 1)
                tryCompare(box.popup, "visible", false)
                openWithKeyboard(box)
                const disabled = box.popup.contentItem.itemAtIndex(box.highlightedIndex)
                verify(disabled !== null)
                disabled.enabled = false
                assertPair(box, disabled, "disabled-option", tokens.highContrast)
                const previousCount = changed.count
                mouseClick(disabled, disabled.width / 2, disabled.height / 2)
                compare(changed.count, previousCount)
                disabled.enabled = true
                closeWithKeyboard(box)
                box.enabled = false
                mouseClick(box, box.width / 2, box.height / 2)
                compare(box.popup.visible, false)
                compare(changed.count, previousCount)
                if (tokens.highContrast) {
                    compare(box.contentItem.color, tokens.ink)
                    compare(box.background.color, tokens.control)
                    verify(ratio(box.contentItem.color, box.background.color) >= 4.5)
                }
                box.enabled = true
            }
        }
        function test_contrastToggleRestoresBasicDefaults_data() {
            return rows().filter(function(data) { return data.contrast >= 0 })
        }
        function test_contrastToggleRestoresBasicDefaults(data) {
            applyPalette({dark: data.dark, contrast: -1})
            const originals = []
            for (let i = 0; i < boxNames.length; ++i) {
                const box = boxAt(i)
                originals.push({background: box.background.color, borderColor: box.background.border.color,
                    borderWidth: box.background.border.width, indicator: box.indicator.color})
            }
            applyPalette(data)
            applyPalette({dark: data.dark, contrast: -1})
            for (let i = 0; i < boxNames.length; ++i) {
                const box = boxAt(i)
                compare(box.background.color, originals[i].background)
                compare(box.background.border.color, originals[i].borderColor)
                compare(box.background.border.width, originals[i].borderWidth)
                compare(box.indicator.color, originals[i].indicator)
            }
        }
    }
}