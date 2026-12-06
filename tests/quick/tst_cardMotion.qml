// input: Synthetic card roles, shared tokens and pointer/selection changes.
// output: Standalone Qt Quick Test contracts for preference-aware card transitions.
// pos: Hidden offscreen/software tests loading the real ClipboardCard component.
import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    id: fixture
    width: 360
    height: 320
    Panel.PanelTokens { id: presentationTokens; uiFontFamily: "Segoe UI" }
    Panel.ClipboardCard {
        id: card
        x: 12
        y: 12
        width: 238
        height: 260
        tokens: presentationTokens
        sourceBoardId: "synthetic"
        entry: ({itemId: "motion-card", contentType: 1, imageUrl: "", iconUrl: "",
            previewState: 0, title: "", alias: "", previewText: "Synthetic card motion",
            itemColor: "#000000", sourceApp: "", copiedAt: new Date(), pinned: false,
            displayDetail: "", fileCount: 0})
    }
    Component {
        id: temporaryCard
        Panel.ClipboardCard {
            width: 238
            height: 260
            tokens: presentationTokens
            sourceBoardId: "synthetic"
            entry: card.entry
        }
    }
    TestCase {
        name: "CardMotionPreference"
        when: windowShown
        function init() {
            presentationTokens.motionEnabled = false
            presentationTokens.dark = false
            card.current = false
            card.multiSelected = false
            mouseMove(fixture, 320, 290)
        }
        function test_selectionStopsAtFinalState_data() {
            return [
                {tag: "light-select", dark: false, field: "current", value: true, width: 3},
                {tag: "light-deselect", dark: false, field: "current", value: false, width: 1},
                {tag: "dark-select", dark: true, field: "current", value: true, width: 3},
                {tag: "dark-deselect", dark: true, field: "current", value: false, width: 1},
                {tag: "light-multiselect", dark: false, field: "multiSelected", value: true, width: 2},
                {tag: "light-unselect", dark: false, field: "multiSelected", value: false, width: 1},
                {tag: "dark-multiselect", dark: true, field: "multiSelected", value: true, width: 2},
                {tag: "dark-unselect", dark: true, field: "multiSelected", value: false, width: 1}
            ]
        }
        function test_selectionStopsAtFinalState(data) {
            presentationTokens.dark = data.dark
            card[data.field] = !data.value
            const startWidth = card.border.width
            const targetColor = data.value ? presentationTokens.accent : presentationTokens.cardBorder
            presentationTokens.motionEnabled = true
            card[data.field] = data.value
            tryVerify(function() {
                return card.border.width > Math.min(startWidth, data.width)
                    && card.border.width < Math.max(startWidth, data.width)
            }, 500)
            verify(!Qt.colorEqual(card.border.color, targetColor))
            presentationTokens.motionEnabled = false
            compare(card.border.width, data.width)
            compare(card.border.color, targetColor)
            wait(125)
            compare(card.border.width, data.width)
            compare(card.border.color, targetColor)
        }
        function test_initialSelection_data() {
            return [
                {tag: "motion-current", motion: true, current: true, multi: false, width: 3},
                {tag: "motion-multiple", motion: true, current: false, multi: true, width: 2},
                {tag: "motion-plain", motion: true, current: false, multi: false, width: 1},
                {tag: "reduced-current", motion: false, current: true, multi: false, width: 3},
                {tag: "reduced-multiple", motion: false, current: false, multi: true, width: 2},
                {tag: "reduced-plain", motion: false, current: false, multi: false, width: 1}
            ]
        }
        function test_initialSelection(data) {
            presentationTokens.motionEnabled = data.motion
            const initialCard = createTemporaryObject(temporaryCard, fixture,
                {current: data.current, multiSelected: data.multi})
            verify(initialCard)
            compare(initialCard.border.width, data.width)
            compare(initialCard.border.color, data.current || data.multi
                ? presentationTokens.accent : presentationTokens.cardBorder)
            wait(125)
            compare(initialCard.border.width, data.width)
            compare(initialCard.border.color, data.current || data.multi
                ? presentationTokens.accent : presentationTokens.cardBorder)
        }
        function test_themeChangeWithoutMotion() {
            presentationTokens.dark = true
            compare(card.border.color, presentationTokens.cardBorder)
            card.current = true
            compare(card.border.color, presentationTokens.accent)
            presentationTokens.dark = false
            compare(card.border.color, presentationTokens.accent)
            card.current = false
            compare(card.border.color, presentationTokens.cardBorder)
        }
        function test_selectionStillAnimatesWhenEnabled() {
            presentationTokens.motionEnabled = true
            card.current = true
            tryVerify(function() { return card.border.width > 1 && card.border.width < 3 }, 500)
            verify(!Qt.colorEqual(card.border.color, presentationTokens.accent))
            tryCompare(card.border, "width", 3, 500)
            compare(card.border.color, presentationTokens.accent)
        }
        function test_hoverStopsAtFinalState_data() {
            return [
                {tag: "light-enter", dark: false, inside: true},
                {tag: "light-leave", dark: false, inside: false},
                {tag: "dark-enter", dark: true, inside: true},
                {tag: "dark-leave", dark: true, inside: false}
            ]
        }
        function test_hoverStopsAtFinalState(data) {
            presentationTokens.dark = data.dark
            const overlay = findChild(card, "cardKeyboardFocusRing")
            verify(overlay)
            if (!data.inside) mouseMove(card, 100, 120)
            const targetColor = data.inside ? presentationTokens.cardHover : Qt.rgba(0, 0, 0, 0)
            presentationTokens.motionEnabled = true
            if (data.inside) mouseMove(card, 100, 120)
            else mouseMove(fixture, 320, 290)
            tryVerify(function() {
                return overlay.color.a > 0 && overlay.color.a < presentationTokens.cardHover.a
            }, 500)
            presentationTokens.motionEnabled = false
            compare(overlay.color, targetColor)
            wait(125)
            compare(overlay.color, targetColor)
            presentationTokens.motionEnabled = true
            if (data.inside) mouseMove(fixture, 320, 290)
            else mouseMove(card, 100, 120)
            tryVerify(function() {
                return overlay.color.a > 0 && overlay.color.a < presentationTokens.cardHover.a
            }, 500)
            tryCompare(overlay, "color", data.inside ? Qt.rgba(0, 0, 0, 0) : presentationTokens.cardHover, 500)
        }
    }
}
