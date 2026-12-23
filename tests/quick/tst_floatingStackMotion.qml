import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    width: 360
    height: 260
    Panel.PanelTokens {
        id: tokens
        motionEnabled: false
        uiFontFamily: "Segoe UI"
    }
    QtObject {
        id: host
        property rect availableWorkArea: Qt.rect(0, 0, 1440, 900)
        property int motionDuration: 260
        property int pasteStackCount: 2
        property var pasteStackModel: ListModel {}
        property bool pasteStackCollecting: false
        property bool pasteStackCanUndo: false
        property bool pasteStackPlainText: false
        property bool capturePaused: false
        property string captureStatus: ""
        property string status: ""
        property bool statusIsError: false
        property int clearCalls: 0
        function clearPasteStack() {
            clearCalls += 1
            pasteStackCount = 0
        }
    }
    Panel.FloatingPasteStack {
        id: stack
        host: host
        tokens: tokens
    }
    TestCase {
        name: "FloatingStackMotion"
        when: windowShown
        function init() {
            tokens.motionEnabled = false
            stack.dismiss()
            host.pasteStackCount = 2
            host.clearCalls = 0
        }
        function cleanup() {
            tokens.motionEnabled = false
            stack.dismiss()
        }
        function showAnimated() {
            tokens.motionEnabled = true
            stack.present()
            verify(stack.visible)
            tryVerify(function() { return stack.opacity > 0 && stack.opacity < 1 }, 200)
        }
        function test_disablingMotionSettlesWindow_data() {
            return [{tag: "entrance", dismissing: false}, {tag: "dismissal", dismissing: true}]
        }
        function test_disablingMotionSettlesWindow(data) {
            showAnimated()
            if (data.dismissing) {
                tryCompare(stack, "opacity", 1, 400)
                stack.dismiss()
                tryVerify(function() { return stack.opacity > 0 && stack.opacity < 1 }, 200)
            }
            tokens.motionEnabled = false
            compare(stack.opacity, data.dismissing ? 0 : 1)
            compare(stack.visible, !data.dismissing)
            compare(host.pasteStackCount, 2)
            wait(host.motionDuration + 40)
            compare(stack.opacity, data.dismissing ? 0 : 1)
            compare(stack.visible, !data.dismissing)
        }
        function test_dismissalReversesWithoutClearing() {
            showAnimated()
            tryCompare(stack, "opacity", 1, 400)
            stack.dismiss()
            tryVerify(function() { return stack.opacity > 0 && stack.opacity < 1 }, 200)
            const reversalOpacity = stack.opacity
            stack.present()
            compare(stack.opacity, reversalOpacity)
            verify(!stack.dismissing)
            tryCompare(stack, "opacity", 1, 400)
            wait(host.motionDuration + 40)
            verify(stack.visible)
            compare(host.pasteStackCount, 2)
            compare(host.clearCalls, 0)
        }
        function test_hiddenWindowStaysHiddenWhenMotionIsDisabled() {
            showAnimated()
            stack.dismiss()
            tryCompare(stack, "visible", false, 400)
            tokens.motionEnabled = false
            verify(!stack.visible)
            compare(stack.opacity, 0)
            verify((stack.flags & Qt.WindowDoesNotAcceptFocus) !== 0)
            compare(stack.transientParent, null)
        }
        function test_hideRetainsQueueAndCloseClearsImmediately_data() {
            return [{tag: "natural", interrupt: false}, {tag: "reduced", interrupt: true}]
        }
        function test_hideRetainsQueueAndCloseClearsImmediately(data) {
            stack.present()
            compare(stack.opacity, 1)
            stack.dismiss()
            verify(!stack.visible)
            compare(host.pasteStackCount, 2)
            stack.present()
            tokens.motionEnabled = true
            stack.close()
            compare(host.clearCalls, 1)
            compare(host.pasteStackCount, 0)
            verify(stack.visible)
            if (data.interrupt) {
                tryVerify(function() { return stack.opacity > 0 && stack.opacity < 1 }, 200)
                tokens.motionEnabled = false
                verify(!stack.visible)
                compare(stack.opacity, 0)
                wait(host.motionDuration + 40)
            }
            tryCompare(stack, "visible", false, 400)
            compare(host.clearCalls, 1)
        }
    }
}
