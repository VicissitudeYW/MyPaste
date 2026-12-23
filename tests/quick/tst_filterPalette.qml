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
    height: 320
    font.family: "Microsoft YaHei"
    font.pixelSize: 14
    palette.windowText: tokens.ink
    palette.text: tokens.ink
    palette.buttonText: tokens.ink
    palette.base: tokens.card
    palette.button: tokens.control
    palette.highlight: tokens.accent
    palette.highlightedText: tokens.highContrast ? tokens.highlightedText : "#ffffff"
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
        tokens: tokens
        typeOptions: [{label: "All types", value: 0}, {label: "Text", value: 1}]
        sourceOptions: [{label: "All sources", value: ""}, {label: "ScopeA", value: "ScopeA"}]
        periodOptions: [{label: "Any time", value: 0}, {label: "Today", value: 1},
            {label: "Last 7 days", value: 2}]
        contentType: 0
        sourceApp: ""
        period: 0
        filtersActive: false
        globalSearchEnabled: false
        searchText: ""
        searchFiltersAvailable: true
    }
    SignalSpy { id: changed; target: filters; signalName: "filtersChanged" }
    SignalSpy { id: cleared; target: filters; signalName: "clearRequested" }
    SignalSpy { id: globalChanged; target: filters; signalName: "globalSearchRequested" }
    TestCase {
        name: "FilterPaletteStates"
        when: windowShown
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
            closePopup()
            tokens.dark = data.dark
            tokens.contrastPalette = data.contrast < 0 ? ({}) : highContrastPalettes[data.contrast]
            filters.contentType = 0
            filters.sourceApp = ""
            filters.period = 0
            filters.filtersActive = false
            filters.globalSearchEnabled = false
            filters.popupPage = "menu"
            mouseMove(fixture, 630, 180)
            wait(30)
        }
        function popup() { return filters.popup }
        function options() { return popup().contentItem }
        function toggle() { return findChild(filters, "searchFiltersToggle") }
        function row(index) { return options().itemAtIndex(index) }
        function openWithKeyboard() {
            toggle().forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Space)
            tryCompare(popup(), "visible", true)
            tryVerify(function() { return options().activeFocus })
            options().forceLayout()
            wait(20)
        }
        function closePopup() {
            if (popup().visible) {
                keyClick(Qt.Key_Escape)
                tryCompare(popup(), "visible", false)
            }
        }
        function luminance(color) {
            function linear(value) {
                return value <= 0.04045 ? value / 12.92 : Math.pow((value + 0.055) / 1.055, 2.4)
            }
            return 0.2126 * linear(color.r) + 0.7152 * linear(color.g) + 0.0722 * linear(color.b)
        }
        function contrastRatio(first, second) {
            const a = luminance(first)
            const b = luminance(second)
            return (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05)
        }
        function textItem(delegate) {
            const children = delegate.contentItem.children
            for (let index = 0; index < children.length; ++index) {
                if (children[index].text !== undefined) return children[index]
            }
            return null
        }
        function rowBackground(delegate) {
            const surface = popup().background.color
            const window = fixture.palette.window
            const base = surface.a === 1 ? surface : Qt.rgba(
                surface.r * surface.a + window.r * (1 - surface.a),
                surface.g * surface.a + window.g * (1 - surface.a),
                surface.b * surface.a + window.b * (1 - surface.a), 1)
            const foreground = delegate.background.color
            if (!delegate.background.visible || foreground.a === 0) return base
            if (foreground.a === 1) return foreground
            return Qt.rgba(foreground.r * foreground.a + base.r * (1 - foreground.a),
                foreground.g * foreground.a + base.g * (1 - foreground.a),
                foreground.b * foreground.a + base.b * (1 - foreground.a), 1)
        }
        function assertRow(delegate, state, highContrast) {
            verify(delegate !== null)
            const text = textItem(delegate)
            verify(text !== null)
            compare(text.textFormat, Text.PlainText)
            const foreground = text.color
            const background = rowBackground(delegate)
            const emphasized = delegate.enabled && (delegate.highlighted || delegate.down || delegate.visualFocus)
            if (highContrast) {
                compare(foreground, emphasized ? tokens.highlightedText : tokens.ink)
                compare(background, emphasized ? tokens.accent : tokens.card)
            }
            const ratio = contrastRatio(foreground, background)
            verify(ratio >= 4.5, state + " contrast=" + ratio)
            const point = delegate.mapToItem(fixture.parent, delegate.width - 4, delegate.height / 2)
            let frame
            tryVerify(function() {
                frame = grabImage(fixture.parent)
                const pixel = frame.pixel(Math.round(point.x), Math.round(point.y))
                return Math.abs(pixel.r - background.r) < 0.02
                    && Math.abs(pixel.g - background.g) < 0.02
                    && Math.abs(pixel.b - background.b) < 0.02
            }, 1000, state + " rendered background")
            const textOrigin = text.mapToItem(fixture.parent, 0, 0)
            let inkPixels = 0
            for (let y = Math.ceil(textOrigin.y); y < textOrigin.y + text.height; ++y) {
                for (let x = Math.ceil(textOrigin.x); x < textOrigin.x + text.width; ++x) {
                    const pixel = frame.pixel(x, y)
                    const inkDistance = Math.pow(pixel.r - foreground.r, 2)
                        + Math.pow(pixel.g - foreground.g, 2) + Math.pow(pixel.b - foreground.b, 2)
                    const backgroundDistance = Math.pow(pixel.r - background.r, 2)
                        + Math.pow(pixel.g - background.g, 2) + Math.pow(pixel.b - background.b, 2)
                    if (pixel.a > 0.9 && inkDistance < backgroundDistance) ++inkPixels
                }
            }
            verify(inkPixels >= 2, state + " rendered text")
        }
        function cleanup() {
            closePopup()
            tokens.contrastPalette = ({})
            filters.contentType = 0
            filters.sourceApp = ""
            filters.period = 0
            filters.filtersActive = false
            filters.globalSearchEnabled = false
            changed.clear()
            cleared.clear()
            globalChanged.clear()
        }
        function test_filterMenuRowsUseReadableSystemColors_data() { return rows() }
        function test_filterMenuRowsUseReadableSystemColors(data) {
            applyPalette(data)
            const highContrast = tokens.highContrast
            openWithKeyboard()
            compare(options().count, 8)
            compare(row(0).objectName, "searchFilterOption:period:0")
            compare(row(1).objectName, "searchFilterOption:period:1")
            compare(row(6).objectName, "globalSearchToggle")
            verify(!row(7).enabled)
            for (let index = 0; index < options().count; ++index)
                assertRow(row(index), data.tag + " menu option " + index, highContrast)

            compare(options().currentIndex, 0)
            keyClick(Qt.Key_Down)
            tryCompare(options(), "currentIndex", 1)
            assertRow(row(1), data.tag + " highlighted", highContrast)
            keyClick(Qt.Key_Return)
            tryCompare(popup(), "visible", false)
            tryCompare(changed, "count", 1)
            compare(changed.signalArguments[0][2], 1)
            compare(filters.period, 0)

            openWithKeyboard()
            const typePage = row(3)
            compare(typePage.objectName, "searchFilterOption:typePage:3")
            verify(typePage !== null)
            mousePress(typePage, typePage.width / 2, typePage.height / 2)
            tryCompare(typePage, "down", true)
            assertRow(typePage, data.tag + " pressed", highContrast)
            mouseRelease(typePage, typePage.width / 2, typePage.height / 2)
            tryCompare(filters, "popupPage", "type")
            const textOption = row(2)
            compare(textOption.objectName, "searchFilterOption:type:2")
            mouseClick(textOption, textOption.width / 2, textOption.height / 2)
            tryCompare(popup(), "visible", false)
            tryCompare(changed, "count", 2)
            compare(changed.signalArguments[1][0], 1)

            filters.filtersActive = true
            openWithKeyboard()
            const clearOption = row(7)
            compare(clearOption.objectName, "searchFilterOption:clearFilters:7")
            verify(clearOption !== null && clearOption.enabled)
            mouseClick(clearOption, clearOption.width / 2, clearOption.height / 2)
            tryCompare(popup(), "visible", false)
            tryCompare(cleared, "count", 1)
            filters.filtersActive = false
            openWithKeyboard()
            const disabledClear = row(7)
            compare(disabledClear.objectName, "searchFilterOption:clearFilters:7")
            verify(disabledClear !== null && !disabledClear.enabled)
            assertRow(disabledClear, data.tag + " disabled", highContrast)
            const previousClearCount = cleared.count
            mouseClick(disabledClear, disabledClear.width / 2, disabledClear.height / 2)
            compare(cleared.count, previousClearCount)

            const globalOption = row(6)
            verify(globalOption !== null)
            mouseClick(globalOption, globalOption.width / 2, globalOption.height / 2)
            tryCompare(globalChanged, "count", 1)
            compare(globalChanged.signalArguments[0][0], true)
        }
        function test_selectedOptionsExposeAccessibleCheckedState() {
            filters.period = 1
            openWithKeyboard()
            const selectedPeriod = row(1)
            verify(selectedPeriod.checkable)
            verify(selectedPeriod.checked)
            compare(selectedPeriod.Accessible.selected, true)
            closePopup()

            filters.inputPending = true
            const filterButton = findChild(filters, "searchFiltersToggle")
            verify(filterButton !== null)
            verify(!filterButton.enabled)
            filters.contentType = 1
            const typeChip = findChild(filters, "searchTypeFilter")
            verify(typeChip !== null)
            verify(!typeChip.enabled)
            mouseClick(filterButton, filterButton.width / 2, filterButton.height / 2)
            compare(popup().visible, false)
            verify(!filters.openPopup("menu"))
            compare(popup().visible, false)
            filters.inputPending = false
            filters.contentType = 0
            filters.period = 0
        }
    }
}
