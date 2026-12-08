import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    id: fixture
    width: 340
    height: 200

    Panel.PanelTokens {
        id: presentationTokens
        regularLayout: true
        dark: false
        motionEnabled: false
        uiFontFamily: "Segoe UI"
    }

    ListModel {
        id: cardsModel
        ListElement { itemId: "outer-first"; selected: false }
        ListElement { itemId: "outer-second"; selected: false }
        ListElement { itemId: "outer-third"; selected: true }
        ListElement { itemId: "outer-fourth"; selected: false }
    }

    Item {
        id: viewportHost
        objectName: "cardViewportHost"
        x: 4
        y: 4
        width: 324
        height: 184
        clip: true

        ListView {
            id: cards
            objectName: "clipList"
            x: 2
            y: 2
            width: 320
            height: 180
            orientation: ListView.Horizontal
            spacing: 8
            clip: false
            model: cardsModel
            currentIndex: 0
            delegate: Panel.ClipboardCard {
                required property string itemId
                required property bool selected
                width: 120
                height: cards.height
                tokens: presentationTokens
                sourceBoardId: "synthetic"
                entry: ({itemId: itemId, contentType: 1, imageUrl: "", iconUrl: "",
                    previewState: 0, title: "", alias: "", previewText: itemId,
                    characterCount: itemId.length, itemColor: "#000000", sourceApp: "Notes",
                    copiedAt: new Date(0), pinned: false, displayDetail: "", fileCount: 0})
                current: ListView.isCurrentItem
                multiSelected: selected
                keyboardFocused: cards.activeFocus
            }
        }
    }

    TestCase {
        name: "CardOuterSelectionBorder"
        when: windowShown

        function init() {
            presentationTokens.regularLayout = true
            presentationTokens.dark = false
            presentationTokens.contrastPalette = ({})
            presentationTokens.motionEnabled = false
            cards.currentIndex = 0
            cardsModel.setProperty(0, "selected", false)
            cardsModel.setProperty(1, "selected", false)
            cardsModel.setProperty(2, "selected", true)
            cardsModel.setProperty(3, "selected", false)
            wait(20)
        }

        function test_selectedOuterBorderState() {
            const card = cards.currentItem
            verify(card)
            const outer = findChild(card, "cardOuterSelectionBorder")
            verify(outer, "ordinary light cards expose a separate outer selection border")
            compare(outer.visible, true)
            compare(outer.border.width, 2)
            compare(outer.border.color, presentationTokens.accent)
            compare(outer.x, -2)
            compare(outer.y, -2)
            compare(outer.width, card.width + 4)
            compare(outer.height, card.height + 4)
            compare(card.border.width, 3)
            compare(card.border.color, presentationTokens.accent)
        }

        function test_outerBorderOnlyUsesOrdinaryLightLayout() {
            const card = cards.currentItem
            verify(card)
            const outer = findChild(card, "cardOuterSelectionBorder")
            verify(outer)
            const excludedModes = [
                {tag: "compact", regular: false, dark: false, contrast: false},
                {tag: "dark", regular: true, dark: true, contrast: false},
                {tag: "high-contrast", regular: true, dark: false, contrast: true}
            ]
            for (const mode of excludedModes) {
                presentationTokens.regularLayout = mode.regular
                presentationTokens.dark = mode.dark
                presentationTokens.contrastPalette = mode.contrast
                    ? ({active: true, window: "#000000", windowText: "#ffffff",
                        highlight: "#ffff00", highlightedText: "#000000"}) : ({})
                tryCompare(outer, "visible", false)
            }
            presentationTokens.regularLayout = true
            presentationTokens.dark = false
            presentationTokens.contrastPalette = ({})
            tryCompare(outer, "visible", true)
        }

        function test_multiSelectedOuterBorderAndPlainState() {
            cards.currentIndex = 1
            tryCompare(cards, "currentIndex", 1)
            wait(20)
            const multiCard = cards.currentItem
            verify(multiCard)
            const multiOuter = findChild(multiCard, "cardOuterSelectionBorder")
            verify(multiOuter)
            compare(multiOuter.visible, true)
            const selectedCard = cards.itemAtIndex(2)
            verify(selectedCard)
            const selectedOuter = findChild(selectedCard, "cardOuterSelectionBorder")
            verify(selectedOuter)
            compare(selectedOuter.visible, true)
            compare(selectedOuter.border.width, 2)
            compare(selectedCard.border.width, 2)
            compare(selectedCard.border.color, presentationTokens.accent)
            const plainOuter = findChild(cards.itemAtIndex(3), "cardOuterSelectionBorder")
            verify(plainOuter)
            compare(plainOuter.visible, false)
            compare(cards.itemAtIndex(3).border.width, 1)
        }

        function test_outerBorderStaysInsideHostAtViewportEdges() {
            cards.currentIndex = 0
            cards.positionViewAtBeginning()
            tryVerify(function() { return cards.contentX === 0 })
            const first = cards.itemAtIndex(0)
            const firstOuter = findChild(first, "cardOuterSelectionBorder")
            verify(firstOuter)
            const firstTopLeft = firstOuter.mapToItem(viewportHost, 0, 0)
            const firstBottomRight = firstOuter.mapToItem(viewportHost, firstOuter.width, firstOuter.height)
            const firstRect = Qt.rect(firstTopLeft.x, firstTopLeft.y,
                firstBottomRight.x - firstTopLeft.x, firstBottomRight.y - firstTopLeft.y)
            verify(firstRect.left >= -0.1)
            verify(firstRect.top >= -0.1)
            cards.currentIndex = 3
            cards.positionViewAtEnd()
            tryVerify(function() { return cards.contentX > 0 })
            const last = cards.itemAtIndex(3)
            const lastOuter = findChild(last, "cardOuterSelectionBorder")
            verify(lastOuter)
            const lastTopLeft = lastOuter.mapToItem(viewportHost, 0, 0)
            const lastBottomRight = lastOuter.mapToItem(viewportHost, lastOuter.width, lastOuter.height)
            const lastRect = Qt.rect(lastTopLeft.x, lastTopLeft.y,
                lastBottomRight.x - lastTopLeft.x, lastBottomRight.y - lastTopLeft.y)
            verify(lastRect.right <= viewportHost.width + 0.1)
            verify(lastRect.bottom <= viewportHost.height + 0.1)
        }
    }
}
