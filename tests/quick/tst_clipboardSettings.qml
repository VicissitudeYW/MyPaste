import QtQuick
import QtQuick.Controls.Basic
import QtTest
import "../../qml" as Panel

Control {
    id: fixture
    width: 240
    height: 200
    background: Rectangle { color: tokens.card }
    FontLoader {
        id: fixtureFont
        source: Qt.platform.os === "windows" ? "file:///C:/Windows/Fonts/msyh.ttc" : ""
    }
    Panel.PanelTokens { id: tokens; uiFontFamily: fixtureFont.name }
    QtObject {
        id: fakeHost
        property var clipboardPreferences: ({})
        property string historyOcrStatus: ""
        property bool historyOcrRunning: false
        property string captureStatus: ""
        property bool capturePaused: false
        property int clearCalls: 0
        property int retentionCalls: 0
        property int ocrCalls: 0
        function toggleHistoryOcr() {
            ocrCalls += 1
            historyOcrRunning = !historyOcrRunning
            historyOcrStatus = historyOcrRunning ? "已识别 2 项，还有 5 项" : ""
            return true
        }
        function openHistoryRetentionSettings() { retentionCalls += 1 }
        function clearClipboardHistory() {
            clearCalls += 1
            return {removed: 0, failed: 0, error: ""}
        }
    }
    Panel.PanelClipboardSettings {
        id: settings
        parent: Overlay.overlay
        tokens: tokens
        host: fakeHost
    }
    TestCase {
        name: "ClipboardSettings"
        when: windowShown
        function initTestCase() {
            tryVerify(function() { return fixtureFont.status !== FontLoader.Loading })
            if (fixtureFont.status !== FontLoader.Ready)
                skip("The narrow Chinese layout requires the Windows Microsoft YaHei font fixture")
        }
        function test_narrowConfirmation_data() {
            return [
                {tag: "light", dark: false, palette: {}},
                {tag: "dark", dark: true, palette: {}},
                {tag: "contrast-light", dark: false, palette: {active: true, window: "#f5e6a8",
                    windowText: "#192e63", highlight: "#8d1839", highlightedText: "#fbf3c9"}},
                {tag: "contrast-dark", dark: true, palette: {active: true, window: "#152a3d",
                    windowText: "#f5e4a2", highlight: "#f1a96b", highlightedText: "#261330"}}
            ]
        }
        function test_narrowConfirmation(data) {
            failOnWarning(/Binding loop detected/)
            tokens.dark = data.dark
            tokens.contrastPalette = data.palette
            settings.open()
            tryCompare(settings, "opened", true)
            compare(settings.implicitWidth, 452)
            tryCompare(settings, "width", fixture.width - 16)
            const trigger = findChild(settings.contentItem, "clearClipboardHistoryButton")
            trigger.forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Space)
            const dialog = findChild(settings, "clearHistoryConfirmation")
            tryCompare(dialog, "opened", true)
            const cancel = findChild(dialog.contentItem, "cancelClearHistoryButton")
            const confirm = findChild(dialog.contentItem, "confirmClearHistoryButton")
            tryCompare(cancel, "activeFocus", true)
            tryCompare(dialog, "width", fixture.width - 16)
            function fullyVisible(button) {
                const origin = button.mapToItem(dialog.contentItem, 0, 0)
                return button.width >= 86 && button.height === 32
                    && origin.x >= 0 && origin.x + button.width <= dialog.availableWidth
                    && origin.y >= 0 && origin.y + button.height <= dialog.availableHeight
            }
            tryVerify(function() { return fullyVisible(cancel) && fullyVisible(confirm) }, 1500,
                "Both buttons must fit within the confirmation content after layout")
            for (const button of [cancel, confirm]) {
                verify(!button.contentItem.truncated)
                compare(button.background.radius, 9)
                compare(button.background.color, tokens.previewWell)
                if (tokens.highContrast) verify(button.background.border.width >= 1)
            }
            verify(cancel.x + cancel.width < confirm.x)
            compare(cancel.contentItem.color, tokens.ink)
            compare(confirm.contentItem.color, tokens.highContrast ? tokens.ink : tokens.error)
            grabImage(fixture.parent).save("confirmation-" + data.tag + ".png")
            keyClick(Qt.Key_Tab)
            tryCompare(confirm, "activeFocus", true)
            keyClick(Qt.Key_Escape)
            tryCompare(dialog, "visible", false)
            verify(settings.opened)
            trigger.forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Space)
            tryCompare(dialog, "opened", true)
            tryCompare(cancel, "activeFocus", true)
            tokens.motionEnabled = !tokens.highContrast
            mousePress(cancel)
            verify(cancel.down)
            tryCompare(cancel.background, "scale", tokens.motionEnabled ? 0.96 : 1)
            mouseRelease(cancel)
            tryCompare(dialog, "visible", false)
            verify(settings.opened)
            compare(fakeHost.clearCalls, 0)
        }
        function test_openRetentionFromScrolledSettings() {
            settings.open()
            tryCompare(settings, "opened", true)
            const trigger = findChild(settings.contentItem, "openHistoryRetentionButton")
            verify(trigger !== null, "Retention must be reachable from clipboard settings")
            for (const name of ["clipboardOption_plain", "clipboardOption_control", "openHistoryRetentionButton"]) {
                keyClick(Qt.Key_Tab)
                tryCompare(findChild(settings.contentItem, name), "activeFocus", true)
            }
            tryVerify(function() {
                const origin = trigger.mapToItem(settings.contentItem, 0, 0)
                return origin.y >= 0 && origin.y + trigger.height <= settings.availableHeight
                    && origin.x >= 0 && origin.x + trigger.width <= settings.availableWidth
            })
            verify(!trigger.contentItem.truncated)
            grabImage(fixture.parent).save("retention-entry.png")
            keyClick(Qt.Key_Space)
            compare(fakeHost.retentionCalls, 1)
            compare(fakeHost.clearCalls, 0)
            verify(!findChild(settings, "clearHistoryConfirmation").visible)
        }
        function test_narrowActions_data() {
            return [
                {tag: "numbered", name: "clipboardOption_control"},
                {tag: "clear", name: "clearClipboardHistoryButton"},
                {tag: "recognize", name: "historyOcrToggle"},
                {tag: "stop", name: "historyOcrToggle", running: true}
            ]
        }
        function test_narrowActions(data) {
            failOnWarning(/Binding loop detected/)
            fakeHost.historyOcrRunning = !!data.running
            fakeHost.historyOcrStatus = data.running ? "已识别 2 项，还有 5 项" : ""
            settings.open()
            tryCompare(settings, "opened", true)
            const button = findChild(settings.contentItem, data.name)
            verify(button !== null)
            button.forceActiveFocus(Qt.TabFocusReason)
            function fullyVisible() {
                const origin = button.mapToItem(settings.contentItem, 0, 0)
                return origin.x >= 0 && origin.x + button.width <= settings.availableWidth - 12
                    && origin.y >= 0 && origin.y + button.height <= settings.availableHeight
                    && !button.contentItem.truncated && button.contentItem.contentHeight <= button.contentItem.height
            }
            tryVerify(fullyVisible)
            grabImage(fixture.parent).save("settings-" + data.tag + ".png")
            if (data.tag === "recognize") {
                keyClick(Qt.Key_Space)
                compare(fakeHost.ocrCalls, 1)
                tryCompare(button, "text", "当前条目后停止")
                waitForRendering(button)
                tryVerify(fullyVisible)
                mouseClick(button)
                compare(fakeHost.ocrCalls, 2)
                verify(!fakeHost.historyOcrRunning)
                waitForRendering(button)
                tryVerify(fullyVisible)
                compare(fakeHost.clearCalls, 0)
            }
        }
        function cleanup() {
            tokens.motionEnabled = false
            settings.close()
            fakeHost.historyOcrRunning = false
            fakeHost.historyOcrStatus = ""
            fakeHost.ocrCalls = 0
        }
    }
}
