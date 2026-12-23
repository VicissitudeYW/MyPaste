// input: Synthetic host visibility, motion preferences and clipboard card models.
// output: Real Main.qml visibility, reversal, queue tooltips and cached card layout animation contracts.
// pos: Standalone hidden offscreen/software tests without clipboard access.
import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    width: 360
    height: 240
    QtObject {
        id: panel
        property bool dark: false
        property string uiFontFamily: "Segoe UI"
        property var contrastPalette: ({})
        property var boardIds: ["history"]
        property var navigationBoards: []
        property var boardPalette: ["#0076e8"]
        property string selectedBoard: "history"
        property string status: ""
        property string searchQuery: ""
        property bool loading: false
        property bool animationsEnabled: true
        property bool systemMotionEnabled: true
        property bool interactionMotion: true
        property bool rejectSave: false
        property int panelAnimationStyle: 1
        property bool presentationVisible: false
        property rect availableWorkArea: Qt.rect(main.x, main.y, main.width, main.height)
        property var expandedPreview: ({})
        property var itemModel: ListModel { id: historyEntries }
        property var archivedBoards: []
        property bool searchFiltersActive: false
        property bool globalSearchEnabled: false
        property var pasteStackModel: ListModel { id: stackEntries }
        readonly property int pasteStackCount: stackEntries.count
        readonly property bool autoPasteEnabled: false
        readonly property bool nativeItemDragEnabled: true
        property bool pasteStackCanUndo: false
        property bool pasteStackCollecting: false
        property int motionDuration: 180
        property bool hidePending: false
        property int completedHideCount: 0
        signal boardChanged()
        signal searchChanged()
        signal presentationVisibilityChanged()
        signal motionSettingsRequested()
        function setSearch(text) {
            if (searchQuery === text) return
            searchQuery = text
            searchChanged()
        }
        function setPanelMotion(style, duration, feedback) {
            if (rejectSave) return false
            panelAnimationStyle = style
            motionDuration = duration
            interactionMotion = feedback
            return true
        }
        function selectionEntries() {
            const entries = []
            for (let index = 0; index < historyEntries.count; ++index) {
                const value = historyEntries.get(index)
                entries.push({boardId: value.boardId || "history", itemId: value.itemId,
                    contentType: value.contentType})
            }
            return entries
        }
        function resultBoardId(index) {
            return historyEntries.get(index).boardId || selectedBoard
        }
        function itemIdAtFilteredIndex(index) { return historyEntries.get(index).itemId }
        function searchSourceOptions() { return [] }
        function clearPasteStack() { stackEntries.clear() }
        function clearExpandedPreview() { expandedPreview = ({}) }
        function preparePreview(itemId) {}
        function prepareBoardPreview(boardId, itemId) {}
        function canMoveBoard(id, direction) { return false }
        function showPanel() {
            hideTimer.stop()
            hidePending = false
            presentationVisible = true
            main.visible = true
        }
        function hidePanel() {
            hidePending = main.motionEnabled
            presentationVisible = false
            if (hidePending) hideTimer.start()
            else main.visible = false
        }
        function completeAnimatedHide() {
            if (!hidePending || presentationVisible) return
            hidePending = false
            completedHideCount += 1
            main.visible = false
        }
    }
    Timer {
        id: hideTimer
        interval: panel.motionDuration + 80
        onTriggered: panel.completeAnimatedHide()
    }
    Panel.Main {
        id: main
        width: 360
        height: 240
    }
    TestCase {
        name: "MainMotionPreference"
        when: windowShown
        property var panelLayerItem
        property var panelContentItem
        function dismissedOffset(style) {
            return style === 2 ? 8 : 0
        }
        function dismissedScale(style) { return style === 3 ? 0.96 : 1 }
        function followsEntryMotion(style) {
            const offset = panelContentItem.transform[0].y
            return (panelLayerItem.opacity > 0 && panelLayerItem.opacity < 1)
                && (style !== 2 || (offset > 0 && offset < dismissedOffset(style)))
                && (style !== 3 || (panelLayerItem.scale > dismissedScale(style)
                    && panelLayerItem.scale < 1))
        }
        function setDismissedEndpoint(style) {
            compare(panelLayerItem.opacity, 0)
            compare(panelContentItem.transform[0].y, dismissedOffset(style))
            compare(panelLayerItem.scale, dismissedScale(style))
        }
        function init() {
            failOnWarning(/TypeError|ReferenceError/)
            panel.globalSearchEnabled = false
            panel.searchQuery = ""
            panel.motionDuration = 180
            panel.interactionMotion = true
            panel.rejectSave = false
            panel.panelAnimationStyle = 1
            main.motionEnabled = false
            historyEntries.clear()
            main.width = 360
            hideTimer.stop()
            panel.hidePending = false
            panel.presentationVisible = false
            panel.completedHideCount = 0
            main.visible = false
            panelLayerItem = findChild(main, "panelLayer")
            verify(panelLayerItem !== null)
            panelContentItem = findChild(main, "panelContent")
            verify(panelContentItem !== null)
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
        }
        function cleanup() {
            panel.globalSearchEnabled = false
            panel.searchQuery = ""
            findChild(main, "expandedPreviewDialog").close()
            panel.availableWorkArea = Qt.binding(function() { return Qt.rect(main.x, main.y, main.width, main.height) })
            findChild(main, "pasteStackDialog").close()
            stackEntries.clear()
            main.height = 240
            panel.presentationVisible = false
            hideTimer.stop()
            panel.hidePending = false
            main.motionEnabled = false
            historyEntries.clear()
            panel.panelAnimationStyle = 1
            main.visible = false
            panel.motionDuration = 180
        }
        function test_textPreviewFollowsContentAndWorkArea() {
            failOnWarning(/Binding loop detected/)
            main.width = 960
            main.height = 360
            panel.showPanel()
            panel.availableWorkArea = Qt.rect(main.x, main.y - 400, 960, 800)
            const popup = findChild(main, "expandedPreviewDialog")
            const body = findChild(popup, "expandedPreviewBody")
            const scroll = findChild(popup, "expandedPreviewScrollView")
            const closeButton = findChild(popup, "closeExpandedPreviewButton")
            panel.expandedPreview = {contentType: 1, body: "Short text\nSecond line", title: "Short"}
            popup.open()
            tryCompare(popup, "opened", true)
            tryVerify(function() { return body.contentHeight > 0 && scroll.availableHeight >= body.contentHeight })
            verify(popup.height < 260 && popup.height >= 120, "short preview height " + popup.height)
            tryVerify(function() { return !popup.compact && popup.pasteReferenceStyle }, 500,
                "work area " + popup.workArea + ", popup " + popup.width + "x" + popup.height
                    + ", main " + main.width + "x" + main.height + ", light " + main.presentationTokens.lightReferenceLayout)
            const shortHeight = popup.height
            panel.expandedPreview = {contentType: 4, body: "Wrapped content ".repeat(42), title: "Rich"}
            tryVerify(function() { return popup.height > shortHeight && popup.height < 560 })
            tryVerify(function() { return scroll.availableHeight >= body.contentHeight - 1 })
            const regularHeight = popup.height
            panel.availableWorkArea = Qt.rect(main.x, main.y - 400, 480, 800)
            tryVerify(function() { return popup.width <= 456 && popup.height > regularHeight })
            panel.expandedPreview = {contentType: 1, body: "Long body\n".repeat(100), title: "Long"}
            tryCompare(popup, "height", 560)
            tryVerify(function() { return scroll.contentHeight > scroll.availableHeight })
            const viewport = scroll.contentItem
            viewport.contentY = viewport.contentHeight - viewport.height
            tryVerify(function() { return viewport.atYEnd && viewport.contentY > 0 })
            panel.availableWorkArea = Qt.rect(main.x, main.y, 320, 200)
            tryVerify(function() { return popup.height <= 176 && popup.width <= 296 && popup.compact })
            verify(scroll.availableHeight > 12 && closeButton.height >= 24)
            verify(popup.x >= 0 && popup.y >= 0 && popup.x + popup.width <= 320 && popup.y + popup.height <= 200)
            popup.close()
            tryCompare(popup, "visible", false)
            panel.availableWorkArea = Qt.rect(main.x, main.y - 400, 960, 800)
            panel.expandedPreview = {contentType: 4, body: "Short rich text", title: "Rich"}
            popup.open()
            tryCompare(popup, "opened", true)
            tryVerify(function() { return popup.height <= shortHeight && viewport.atYBeginning })
            verify(body.readOnly)
            popup.close()
        }
        function test_stackTipsFollowCountAndDragPress() {
            main.width = 720
            main.height = 480
            panel.showPanel()
            const shortcut = findChild(main, "openStackShortcut")
            const tip = findChild(shortcut, "openStackTip")
            verify(waitForRendering(shortcut))
            tryCompare(shortcut, "visible", true)
            compare(tip.delay, 550)
            verify(Qt.colorEqual(tip.background.color, main.presentationTokens.tooltipSurface))
            verify(Qt.colorEqual(tip.contentItem.color, main.presentationTokens.tooltipInk))
            compare(tip.text, "粘贴队列（0 项）")
            const search = findChild(main, "searchField")
            main.requestActivate()
            search.forceActiveFocus()
            tryCompare(search, "activeFocus", true)
            mouseMove(shortcut, shortcut.width / 2, shortcut.height / 2)
            tryCompare(shortcut, "hovered", true)
            tryCompare(tip, "opened", true)
            verify(search.activeFocus)
            stackEntries.append({entryId: "one", name: "Sample", previewText: "Synthetic text"})
            tryCompare(tip, "text", "粘贴队列（1 项）")
            mouseMove(main.contentItem, 10, 10)
            tryCompare(tip, "visible", false)
            shortcut.click()
            const dialog = findChild(main, "pasteStackDialog")
            tryCompare(dialog, "opened", true)
            const list = findChild(dialog.contentItem, "pasteStackList")
            tryVerify(function() { return list.itemAtIndex(0) !== null })
            const row = list.itemAtIndex(0)
            const handle = findChild(row, "pasteStackDragHandle:one")
            const dragTip = findChild(row, "pasteStackDragTip:one")
            verify(handle !== null && dragTip !== null)
            tryVerify(function() { return handle.width > 0 && handle.height > 0 })
            compare(dragTip.delay, 600)
            verify(Qt.colorEqual(dragTip.background.color, main.presentationTokens.tooltipSurface))
            verify(Qt.colorEqual(dragTip.contentItem.color, main.presentationTokens.tooltipInk))
            compare(dragTip.text, "拖动条目到其他应用")
            mouseMove(handle, handle.width / 2, handle.height / 2)
            tryCompare(handle, "containsMouse", true)
            tryCompare(dragTip, "opened", true)
            mousePress(handle, handle.width / 2, handle.height / 2)
            tryCompare(dragTip, "visible", false)
            mouseRelease(handle, handle.width / 2, handle.height / 2)
            mouseMove(main.contentItem, 10, 10)
            tryCompare(handle, "containsMouse", false)
            compare(panel.pasteStackCount, 1)
        }
        function test_settingsPersistAndRespectSystemPreference() {
            panel.showPanel()
            const popup = findChild(main, "motionSettings")
            tryCompare(popup.parent, "width", 360)
            panel.motionSettingsRequested()
            verify(popup.opened)
            verify(main.popupOpen)
            verify(popup.width <= main.width - 16 && popup.height <= main.height - 16,
                "Popup %1x%2 exceeds main window %3x%4"
                    .arg(popup.width).arg(popup.height).arg(main.width).arg(main.height))
            const content = popup.contentItem
            findChild(content, "motionStyle2").click()
            compare(panel.panelAnimationStyle, 2)
            findChild(content, "motionSpeed260").click()
            compare(panel.motionDuration, 260)
            findChild(content, "motionInteractions").click()
            verify(!panel.interactionMotion)
            verify(!main.presentationTokens.motionEnabled)
            verify(!findChild(content, "motionReplay").enabled)
            popup.motionSupported = true
            findChild(content, "motionReplay").click()
            const sample = findChild(content, "motionPreviewSample")
            tryVerify(function() { return sample.opacity > 0 && sample.opacity < 1 }, 200)
            popup.motionSupported = Qt.binding(function() { return main.motionSupported })
            compare(sample.opacity, 1)
            panel.rejectSave = true
            findChild(content, "motionStyle3").click()
            compare(panel.panelAnimationStyle, 2)
            verify(popup.saveFailed)
            panel.rejectSave = false
            findChild(content, "motionStyle0").click()
            verify(!popup.saveFailed)
            verify(!findChild(content, "motionSpeed120").enabled)
            findChild(content, "motionDone").click()
            verify(!main.popupOpen)
            main.showMotionSettings()
            verify(popup.opened)
            verify(findChild(content, "motionStyle0").selected)
            panel.hidePanel()
            verify(!popup.visible)
        }
        function test_popupRevealNeverDelaysCloseOrReopen() {
            prepareAnimatedEntry(1)
            const popup = findChild(main, "motionSettings")
            main.showMotionSettings()
            verify(popup.opened)
            verify(popup.motionEnabled)
            tryVerify(function() { return popup.opacity > 0 && popup.opacity < 1 }, 110)
            popup.close()
            verify(!popup.visible)
            main.showMotionSettings()
            verify(popup.opened)
            tryCompare(popup, "opacity", 1, 200)
            findChild(popup.contentItem, "motionInteractions").click()
            verify(main.motionEnabled && !main.presentationTokens.motionEnabled)
            popup.close()
            main.showMotionSettings()
            compare(popup.opacity, 1)
            popup.close()
        }
        function prepareAnimatedEntry(style) {
            panel.panelAnimationStyle = style === undefined ? 1 : style
            panel.presentationVisible = false
            main.visible = false
            main.motionEnabled = false
            main.motionEnabled = true
            wait(180)
            setDismissedEndpoint(panel.panelAnimationStyle)
            panel.showPanel()
            tryVerify(function() { return followsEntryMotion(panel.panelAnimationStyle) }, 120)
        }
        function test_closeMotionDuringEntrance_data() {
            return [
                {tag: "fade", style: 1},
                {tag: "soft-slide", style: 2},
                {tag: "soft-scale", style: 3}
            ]
        }
        function test_closeMotionDuringEntrance(data) {
            prepareAnimatedEntry(data.style)
            main.motionEnabled = false
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            verify(!main.entering)
            verify(main.visible)
            verify(panel.presentationVisible)
            wait(180)
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
        }
        function test_firstShowAfterEnablingHasEntryMotion() {
            prepareAnimatedEntry(1)
            verify(main.entering)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
        }
        function test_enabledMotionRunsInBothDirections() {
            prepareAnimatedEntry(1)
            verify(main.entering)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            verify(!main.entering)
            panel.hidePanel()
            verify(main.visible)
            tryVerify(function() {
                return panelLayerItem.opacity > 0 && panelLayerItem.opacity < 1
                    && followsEntryMotion(1)
            }, 120)
            tryVerify(function() { return !main.visible }, 200)
            setDismissedEndpoint(1)
            compare(panel.completedHideCount, 1)
        }
        function test_closeMotionDuringDismissalCompletesHide() {
            prepareAnimatedEntry(1)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            panel.hidePanel()
            tryVerify(function() { return panelLayerItem.opacity > 0 && panelLayerItem.opacity < 1 }, 120)
            main.motionEnabled = false
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            verify(!main.visible)
            verify(!panel.hidePending)
            compare(panel.completedHideCount, 1)
            wait(180)
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            compare(panel.completedHideCount, 1)
        }
        function test_dismissalReversesBeforeHide() {
            prepareAnimatedEntry(2)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            panel.hidePanel()
            tryVerify(function() { return panelLayerItem.opacity > 0 && panelLayerItem.opacity < 1 }, 120)
            const reversalOpacity = panelLayerItem.opacity
            const reversalOffset = panelContentItem.transform[0].y
            panel.showPanel()
            compare(panelLayerItem.opacity, reversalOpacity)
            compare(panelContentItem.transform[0].y, reversalOffset)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            wait(180)
            verify(main.visible)
            verify(panel.presentationVisible)
            verify(!panel.hidePending)
            compare(panel.completedHideCount, 0)
        }
        function test_disabledMotionHasImmediateEndpoints() {
            panel.panelAnimationStyle = 0
            main.motionEnabled = false
            panel.showPanel()
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            verify(!main.entering)
            panel.hidePanel()
            compare(panelLayerItem.opacity, 1)
            compare(panelContentItem.transform[0].y, 0)
            compare(panelLayerItem.scale, 1)
            verify(!main.visible)
        }
        function cardEntry(itemId, boardId) {
            return {itemId: itemId, boardId: boardId || "history",
                contentType: 1, imageUrl: "", previewState: 1,
                title: "", alias: "", previewText: "Synthetic card " + itemId,
                itemColor: "#0076e8", sourceApp: "Test", iconUrl: "",
                iconAccentColor: "", characterCount: 16, pinned: false}
        }
        function prepareCardList() {
            main.width = 1100
            panel.showPanel()
            historyEntries.append(cardEntry("first"))
            historyEntries.append(cardEntry("second"))
            historyEntries.append(cardEntry("third"))
            const list = findChild(main, "clipList")
            tryVerify(function() { return list.itemAtIndex(2) !== null })
            list.forceLayout()
            panel.motionDuration = 260
            main.motionEnabled = true
            verify(main.presentationTokens.motionEnabled)
            return list
        }
        function displayedX(card) {
            return card.mapToItem(card.parent, 0, 0).x
        }
        function prepareProgrammaticLocation() {
            main.width = 360
            panel.motionDuration = 260
            panel.searchQuery = ""
            findChild(main, "panelToolbar").clearSearch()
            for (let index = 0; index < 28; ++index)
                historyEntries.append(cardEntry("location-" + index))
            panel.showPanel()
            const list = findChild(main, "clipList")
            tryCompare(list, "count", historyEntries.count)
            list.cancelFlick()
            list.positionViewAtBeginning()
            list.forceLayout()
            tryVerify(function() { return list.itemAtIndex(0) !== null })
            verify(waitForRendering(list))
            list.forceLayout()
            main.motionEnabled = true
            return list
        }
        function cardLocationAnimation() {
            return findChild(main, "cardLocationAnimation")
        }
        function verifyCardContained(list, index) {
            const card = list.itemAtIndex(index)
            verify(card !== null, "Target card delegate must exist after ListView positioning")
            verify(card.x >= list.contentX - 2,
                "Target card left edge must remain in the viewport: x=" + card.x + " contentX=" + list.contentX)
            verify(card.x + card.width <= list.contentX + list.width + 2,
                "Target card right edge must remain in the viewport")
        }
        function test_insertedCardKeepsItsOwnSlot() {
            const list = prepareCardList()
            const previous = list.itemAtIndex(1)
            const destination = previous.x + previous.width + list.spacing
            verify(destination > 200)
            historyEntries.insert(2, cardEntry("inserted"))
            tryVerify(function() {
                const added = list.itemAtIndex(2)
                return added !== null && added.opacity > 0 && added.opacity < 1
            }, 200)
            const added = list.itemAtIndex(2)
            verify(displayedX(added) > destination && displayedX(added) <= destination + 18,
                "New card must enter beside its own slot, actual x=" + displayedX(added))
            verify(displayedX(previous) === previous.x)
            const following = list.itemAtIndex(3)
            verify(displayedX(following) > destination && displayedX(following) < following.x)
            tryCompare(added, "x", destination, 400)
            tryCompare(added, "opacity", 1, 400)
            tryCompare(list.itemAtIndex(3), "x", destination + added.width + list.spacing, 400)
            tryVerify(function() {
                return displayedX(added) === destination && displayedX(following) === following.x
            }, 400)
        }
        function test_removedCardExitsBesideItsOwnSlot() {
            const list = prepareCardList()
            panel.motionDuration = 600
            const removed = list.itemAtIndex(1)
            const following = list.itemAtIndex(2)
            const origin = removed.x
            historyEntries.remove(1)
            tryVerify(function() { return removed.opacity > 0 && removed.opacity < 0.94 }, 400)
            verify(displayedX(removed) >= origin - 18 && displayedX(removed) < origin - 0.2,
                "Removed card must stay beside its old slot, actual x=" + displayedX(removed))
            verify(displayedX(following) > origin && displayedX(following) < origin + removed.width + list.spacing)
            tryCompare(list, "count", 2)
            tryCompare(following, "x", origin, 800)
            compare(list.itemAtIndex(1), following)
            tryVerify(function() { return findChild(list, "clipboardCard:second") === null }, 800)
            compare(displayedX(following), origin)
        }
        function test_continuousInsertionRestoresDisplacedOpacity() {
            const list = prepareCardList()
            panel.motionDuration = 600
            historyEntries.insert(1, cardEntry("earlier"))
            tryVerify(function() {
                const added = list.itemAtIndex(1)
                return added !== null && added.opacity > 0 && added.opacity < 0.9
            }, 200)
            const earlier = list.itemAtIndex(1)
            historyEntries.insert(1, cardEntry("later"))
            tryVerify(function() { return list.itemAtIndex(2) === earlier })
            const step = earlier.width + list.spacing
            tryCompare(earlier, "opacity", 1, 800)
            tryCompare(earlier, "x", step * 2, 800)
            tryVerify(function() { return displayedX(earlier) === step * 2 }, 800)
            tryCompare(list.itemAtIndex(1), "opacity", 1, 800)
            tryCompare(list.itemAtIndex(1), "x", step, 800)
            tryVerify(function() { return displayedX(list.itemAtIndex(1)) === step }, 800)
        }
        function test_cachedCardSettlesAfterOffscreenInsertion_data() {
            return [{tag: "scroll-only", insert: false}, {tag: "insert-before", insert: true}]
        }
        function test_cachedCardSettlesAfterOffscreenInsertion(data) {
            const list = prepareCardList()
            const oldCache = list.cacheBuffer
            try {
                main.motionEnabled = false
                main.width = 360
                list.cacheBuffer = 1800
                for (let index = 3; index < 14; ++index)
                    historyEntries.append(cardEntry("cached-" + index))
                list.forceLayout()
                list.positionViewAtIndex(5, ListView.Beginning)
                tryVerify(function() { return list.itemAtIndex(5) !== null })
                panel.motionDuration = 600
                main.motionEnabled = true
                historyEntries.insert(5, cardEntry("cached-added"))
                tryVerify(function() {
                    const card = list.itemAtIndex(5)
                    return card && card.stableId === "cached-added" && card.opacity > 0 && card.opacity < 0.9
                }, 250)
                const card = list.itemAtIndex(5)
                list.positionViewAtIndex(1, ListView.Beginning)
                list.forceLayout()
                verify(card.x > list.contentX + list.width)
                const target = data.insert ? 6 : 5
                if (data.insert) historyEntries.insert(2, cardEntry("cached-earlier"))
                list.forceLayout()
                compare(list.itemAtIndex(target), card)
                verify(card.x > list.contentX + list.width)
                wait(panel.motionDuration + 80)
                list.positionViewAtIndex(target, ListView.Beginning)
                list.forceLayout()
                compare(list.itemAtIndex(target), card)
                compare(card.stableId, "cached-added")
                compare(card.opacity, 1)
                compare(displayedX(card), card.x)
            } finally {
                list.cacheBuffer = oldCache
                list.positionViewAtBeginning()
                list.forceLayout()
                waitForRendering(list, 200)
            }
        }
        function test_disabledInteractionSkipsCardTransitions() {
            const list = prepareCardList()
            panel.interactionMotion = false
            const following = list.itemAtIndex(2)
            const destination = following.x
            historyEntries.insert(2, cardEntry("immediate"))
            list.forceLayout()
            tryVerify(function() { return list.itemAtIndex(2) !== null })
            compare(list.itemAtIndex(2).opacity, 1)
            compare(list.itemAtIndex(2).x, destination)
            historyEntries.remove(2)
            list.forceLayout()
            compare(list.itemAtIndex(2), following)
            compare(following.x, destination)
        }
        function test_disablingMotionDuringCardEntrance_data() {
            return [{tag: "panel", interactionsOnly: false}, {tag: "interactions", interactionsOnly: true}]
        }
        function test_disablingMotionDuringCardEntrance(data) {
            const list = prepareCardList()
            panel.motionDuration = 600
            const destination = list.itemAtIndex(1).x
            historyEntries.insert(1, cardEntry("interrupted"))
            tryVerify(function() {
                const added = list.itemAtIndex(1)
                return added !== null && added.opacity > 0 && added.opacity < 0.9
            }, 200)
            const added = list.itemAtIndex(1)
            const displaced = list.itemAtIndex(2)
            const displacedDestination = destination + added.width + list.spacing
            if (data.interactionsOnly) panel.interactionMotion = false
            else main.motionEnabled = false
            compare(added.opacity, 1)
            compare(added.x, destination)
            compare(displayedX(added), destination)
            compare(displayedX(displaced), displacedDestination)
            wait(80)
            compare(added.opacity, 1)
            compare(displayedX(added), destination)
            compare(displayedX(displaced), displacedDestination)
            main.motionEnabled = true
            panel.interactionMotion = true
            wait(50)
            compare(added.opacity, 1)
            compare(displayedX(added), destination)
            compare(displayedX(displaced), displacedDestination)
            wait(panel.motionDuration + 40)
            compare(added.opacity, 1)
            compare(added.x, destination)
            compare(displayedX(added), destination)
            compare(displayedX(displaced), displacedDestination)
        }
        function test_disablingMotionPreservesScrolledOrigin() {
            const list = prepareCardList()
            main.motionEnabled = false
            main.width = 360
            for (let index = 3; index < 24; ++index)
                historyEntries.append(cardEntry("scroll-" + index))
            list.forceLayout()
            list.positionViewAtIndex(12, ListView.Beginning)
            tryVerify(function() { return list.itemAtIndex(12) !== null })
            historyEntries.remove(0)
            list.forceLayout()
            tryVerify(function() { return Math.abs(list.originX) > 0.5 })
            panel.motionDuration = 600
            main.motionEnabled = true
            historyEntries.insert(11, cardEntry("scroll-inserted"))
            tryVerify(function() {
                const added = list.itemAtIndex(11)
                return added !== null && added.stableId === "scroll-inserted"
                    && added.opacity > 0 && added.opacity < 0.9
            }, 200)
            const added = list.itemAtIndex(11)
            const destination = list.originX + 11 * (added.width + list.spacing)
            panel.interactionMotion = false
            compare(added.x, destination)
            compare(displayedX(added), destination)
            compare(added.opacity, 1)
            wait(80)
            compare(displayedX(added), destination)
            compare(added.opacity, 1)
            wait(panel.motionDuration + 40)
            compare(added.x, destination)
            compare(displayedX(added), destination)
            compare(added.opacity, 1)
        }
        function test_disablingMotionDuringCardRemoval_data() {
            return [{tag: "panel", interactionsOnly: false}, {tag: "interactions", interactionsOnly: true}]
        }
        function test_disablingMotionDuringCardRemoval(data) {
            const list = prepareCardList()
            panel.motionDuration = 600
            const removed = list.itemAtIndex(1)
            const following = list.itemAtIndex(2)
            const destination = removed.x
            historyEntries.remove(1)
            tryVerify(function() { return removed.opacity > 0 && removed.opacity < 0.98 }, 350)
            if (data.interactionsOnly) panel.interactionMotion = false
            else main.motionEnabled = false
            compare(removed.opacity, 0)
            verify(!removed.enabled)
            compare(displayedX(following), destination)
            wait(50)
            main.motionEnabled = true
            panel.interactionMotion = true
            wait(50)
            const remaining = findChild(list, "clipboardCard:second")
            if (remaining) compare(remaining.opacity, 0)
            compare(displayedX(following), destination)
            tryVerify(function() { return findChild(list, "clipboardCard:second") === null }, 800)
            compare(displayedX(following), destination)
        }
        function test_selectionLocationAnimatesFullDistanceInBothDirections() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            const entries = panel.selectionEntries()
            const startX = list.contentX
            main.setSelectionCurrent(entries, 27, true)
            verify(animation.running)
            compare(list.contentX, startX)
            wait(80)
            verify(list.contentX > startX)
            verify(list.contentX < list.contentWidth - list.width)
            tryVerify(function() { return !animation.running }, 1200)
            verifyCardContained(list, 27)

            const reverseStart = list.contentX
            main.setSelectionCurrent(panel.selectionEntries(), 0, true)
            verify(animation.running)
            wait(80)
            verify(list.contentX < reverseStart)
            tryVerify(function() { return !animation.running }, 1200)
            verifyCardContained(list, 0)
        }
        function test_searchReturnUsesProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            panel.searchQuery = "location search"
            list.currentIndex = 25
            findChild(main, "panelToolbar").searchReturnRequested(panel.searchQuery)
            verify(animation.running)
            tryVerify(function() { return !animation.running }, 1200)
            verifyCardContained(list, 25)
        }
        function test_shiftClickRangeSelectsAndContainsPartiallyVisibleCard() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            const target = list.itemAtIndex(1)
            verify(target !== null)
            verify(target.x < list.contentX + list.width)
            verify(target.x + target.width > list.contentX + list.width)
            const clickX = list.contentX + list.width - target.x - 4
            mouseClick(target, clickX, target.height / 2, Qt.LeftButton, Qt.ShiftModifier)
            verify(animation.running)
            compare(main.selectionLead.itemId, "location-1")
            compare(main.selectedItemIds.length, 2)
            tryVerify(function() { return !animation.running }, 1200)
            verifyCardContained(list, 1)
        }
        function test_revealLocatedItemUsesProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            main.revealLocatedItem(26)
            tryVerify(function() { return animation.running }, 500)
            compare(main.programmaticLocationIdentity.itemId, "location-26")
            tryVerify(function() { return !animation.running }, 1200)
            verifyCardContained(list, 26)
        }
        function test_programmaticLocationTracksStableIdentityAcrossInsertAndMove() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            panel.globalSearchEnabled = true
            panel.searchQuery = "location"
            main.setSelectionCurrent(panel.selectionEntries(), 20, true)
            verify(animation.running)
            historyEntries.insert(2, cardEntry("location-20", "other-board"))
            historyEntries.insert(2, cardEntry("location-before"))
            historyEntries.move(4, 8, 1)
            tryVerify(function() {
                return main.programmaticLocationIdentity
                    && main.programmaticLocationIdentity.itemId === "location-20"
            })
            tryVerify(function() { return !animation.running }, 1400)
            compare(main.selectionLead.boardId, "history")
            compare(main.selectionLead.itemId, "location-20")
            compare(list.currentIndex, 22)
            verifyCardContained(list, 22)
        }
        function test_programmaticLocationStopsWhenTargetIsRemovedOrModelResets() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            main.setSelectionCurrent(panel.selectionEntries(), 18, true)
            verify(animation.running)
            historyEntries.remove(18)
            tryVerify(function() { return !main.programmaticLocationIdentity && !animation.running })

            main.setSelectionCurrent(panel.selectionEntries(), 16, true)
            verify(animation.running)
            historyEntries.clear()
            tryVerify(function() { return !main.programmaticLocationIdentity && !animation.running })
            compare(list.count, 0)
        }
        function test_manualWheelTakesOverProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            main.setSelectionCurrent(panel.selectionEntries(), 24, true)
            verify(animation.running)
            wait(70)
            mouseWheel(list, list.width / 2, list.height / 2, -120, 0)
            verify(!animation.running)
            verify(!main.programmaticLocationIdentity)
        }
        function test_manualVerticalWheelTakesOverProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            main.setSelectionCurrent(panel.selectionEntries(), 24, true)
            verify(animation.running)
            wait(70)
            mouseWheel(list, list.width / 2, list.height / 2, 0, -120)
            verify(!animation.running)
            verify(!main.programmaticLocationIdentity)
        }
        function test_cardDragTakesOverProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            main.setSelectionCurrent(panel.selectionEntries(), 24, true)
            verify(animation.running)
            wait(80)
            const takeoverX = list.contentX
            let firstCard = null
            let secondCard = null
            for (let index = 0; index < list.count; ++index) {
                const card = list.itemAtIndex(index)
                if (!card || card.x + card.width <= list.contentX
                    || card.x >= list.contentX + list.width)
                    continue
                if (!firstCard) firstCard = card
                else {
                    secondCard = card
                    break
                }
            }
            verify(firstCard !== null && secondCard !== null)
            const gapX = (firstCard.x + firstCard.width + secondCard.x) / 2 - list.contentX
            verify(gapX < list.width)
            mouseDrag(list, gapX, list.height / 2, -120, 0)
            verify(!animation.running)
            verify(!main.programmaticLocationIdentity)
            verify(list.contentX > takeoverX)
        }
        function test_leftArrowTakesOverProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            list.forceActiveFocus()
            main.setSelectionCurrent(panel.selectionEntries(), 24, true)
            verify(animation.running)
            keyPress(Qt.Key_Left)
            verify(!animation.running)
            verify(!main.programmaticLocationIdentity)
            compare(list.currentIndex, 23)
            verifyCardContained(list, 23)
        }
        function test_scrollBarPressTakesOverProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            const scrollBar = findChild(main, "clipListHorizontalScrollBar")
            verify(scrollBar !== null && scrollBar.visible)
            main.setSelectionCurrent(panel.selectionEntries(), 24, true)
            verify(animation.running)
            const thumbCenter = (scrollBar.position + scrollBar.size / 2) * scrollBar.width
            mousePress(scrollBar, thumbCenter, scrollBar.height / 2)
            verify(!animation.running)
            verify(!main.programmaticLocationIdentity)
            mouseRelease(scrollBar, thumbCenter, scrollBar.height / 2)
        }
        function test_disablingInteractionMotionCompletesProgrammaticLocation() {
            const list = prepareProgrammaticLocation()
            const animation = cardLocationAnimation()
            main.setSelectionCurrent(panel.selectionEntries(), 24, true)
            verify(animation.running)
            panel.interactionMotion = false
            verify(!animation.running)
            verify(!main.programmaticLocationIdentity)
            verifyCardContained(list, 24)
            panel.interactionMotion = true
        }
        function test_configuredStyleEndpoints_data() {
            return [
                {tag: "fade", style: 1, offset: 0, scale: 1},
                {tag: "soft-slide", style: 2, offset: dismissedOffset(2), scale: 1},
                {tag: "soft-scale", style: 3, offset: 0, scale: 0.96}
            ]
        }
        function test_configuredStyleEndpoints(data) {
            prepareAnimatedEntry(data.style)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            panel.hidePanel()
            tryVerify(function() { return !main.visible }, 200)
            compare(panelLayerItem.opacity, 0)
            compare(panelContentItem.transform[0].y, data.offset)
            compare(panelLayerItem.scale, data.scale)
        }
    }
}
