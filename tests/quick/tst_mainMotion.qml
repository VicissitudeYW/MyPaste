// input: Synthetic host visibility and motion preferences with an empty model.
// output: Real Main.qml entry, dismissal and reversal animation contracts.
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
        property bool presentationVisible: false
        property bool localRelatedItemsEnabled: false
        property var itemModel: ListModel {}
        property var archivedBoards: []
        property bool searchFiltersActive: false
        property bool globalSearchEnabled: false
        property int pasteStackCount: 0
        property bool pasteStackCanUndo: false
        property bool pasteStackCollecting: false
        property int motionDuration: 140
        property bool hidePending: false
        property int completedHideCount: 0
        signal boardChanged()
        signal searchChanged()
        signal presentationVisibilityChanged()
        function selectionEntries() { return [] }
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
        interval: panel.motionDuration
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
        function dismissedOffset() {
            return Qt.platform.os === "windows" ? 0 : 8
        }
        function followsEntryOffset() {
            const offset = panelLayerItem.transform[0].y
            return dismissedOffset() === 0 ? offset === 0 : offset > 0 && offset < dismissedOffset()
        }
        function init() {
            main.motionEnabled = false
            hideTimer.stop()
            panel.hidePending = false
            panel.presentationVisible = false
            panel.completedHideCount = 0
            main.visible = false
            panelLayerItem = findChild(main, "panelLayer")
            verify(panelLayerItem !== null)
            compare(panelLayerItem.opacity, 1)
            compare(panelLayerItem.transform[0].y, 0)
        }
        function cleanup() {
            hideTimer.stop()
            panel.hidePending = false
            main.motionEnabled = false
            main.visible = false
        }
        function prepareAnimatedEntry() {
            // Software disables motion by default. Match the existing C++
            // contracts by explicitly enabling it for this source-component test.
            main.motionEnabled = true
            wait(180)
            compare(panelLayerItem.opacity, 0.9)
            compare(panelLayerItem.transform[0].y, dismissedOffset())
            panel.showPanel()
            tryVerify(function() {
                return panelLayerItem.opacity > 0.9 && panelLayerItem.opacity < 1
                    && followsEntryOffset()
            }, 120)
        }
        function test_closeMotionDuringEntrance_data() {
            return [{tag: "opacity", field: "opacity"}, {tag: "translation", field: "translation"}]
        }
        function test_closeMotionDuringEntrance(data) {
            prepareAnimatedEntry()
            main.motionEnabled = false
            if (data.field === "opacity") compare(panelLayerItem.opacity, 1)
            else compare(panelLayerItem.transform[0].y, 0)
            verify(!main.entering)
            verify(main.visible)
            verify(panel.presentationVisible)
            wait(180)
            compare(panelLayerItem.opacity, 1)
            compare(panelLayerItem.transform[0].y, 0)
        }
        function test_firstShowAfterEnablingHasEntryMotion() {
            main.motionEnabled = true
            compare(panelLayerItem.opacity, 0.9)
            compare(panelLayerItem.transform[0].y, dismissedOffset())
            panel.showPanel()
            tryVerify(function() {
                return panelLayerItem.opacity > 0.9 && panelLayerItem.opacity < 1
                    && followsEntryOffset()
            }, 120)
            verify(main.entering)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            compare(panelLayerItem.transform[0].y, 0)
        }
        function test_enabledMotionRunsInBothDirections() {
            prepareAnimatedEntry()
            verify(main.entering)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            compare(panelLayerItem.transform[0].y, 0)
            verify(!main.entering)
            panel.hidePanel()
            verify(main.visible)
            tryVerify(function() {
                return panelLayerItem.opacity > 0.9 && panelLayerItem.opacity < 1
                    && followsEntryOffset()
            }, 120)
            tryVerify(function() { return !main.visible }, 200)
            tryCompare(panelLayerItem, "opacity", 0.9, 200)
            compare(panelLayerItem.transform[0].y, dismissedOffset())
            compare(panel.completedHideCount, 1)
        }
        function test_closeMotionDuringDismissalCompletesHide() {
            prepareAnimatedEntry()
            tryCompare(panelLayerItem, "opacity", 1, 200)
            panel.hidePanel()
            tryVerify(function() { return panelLayerItem.opacity > 0.9 && panelLayerItem.opacity < 1 }, 120)
            main.motionEnabled = false
            compare(panelLayerItem.opacity, 1)
            compare(panelLayerItem.transform[0].y, 0)
            verify(!main.visible)
            verify(!panel.hidePending)
            compare(panel.completedHideCount, 1)
            wait(180)
            compare(panelLayerItem.opacity, 1)
            compare(panelLayerItem.transform[0].y, 0)
            compare(panel.completedHideCount, 1)
        }
        function test_dismissalReversesBeforeHide() {
            prepareAnimatedEntry()
            tryCompare(panelLayerItem, "opacity", 1, 200)
            panel.hidePanel()
            tryVerify(function() { return panelLayerItem.opacity > 0.9 && panelLayerItem.opacity < 1 }, 120)
            const reversalOpacity = panelLayerItem.opacity
            const reversalOffset = panelLayerItem.transform[0].y
            panel.showPanel()
            compare(panelLayerItem.opacity, reversalOpacity)
            compare(panelLayerItem.transform[0].y, reversalOffset)
            tryCompare(panelLayerItem, "opacity", 1, 200)
            compare(panelLayerItem.transform[0].y, 0)
            wait(180)
            verify(main.visible)
            verify(panel.presentationVisible)
            verify(!panel.hidePending)
            compare(panel.completedHideCount, 0)
        }
        function test_disabledMotionHasImmediateEndpoints() {
            panel.showPanel()
            compare(panelLayerItem.opacity, 1)
            compare(panelLayerItem.transform[0].y, 0)
            verify(!main.entering)
            panel.hidePanel()
            compare(panelLayerItem.opacity, 1)
            compare(panelLayerItem.transform[0].y, 0)
            verify(!main.visible)
        }
    }
}
