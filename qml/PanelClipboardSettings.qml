import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedPopup {
    id: settings
    objectName: "clipboardSettings"
    required property var host
    required property var tokens
    property Item returnFocusItem: null
    signal restoreFocusRequested(var previousFocus)
    readonly property var preferences: host.clipboardPreferences || ({})
    property string notice: ""
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize
    PanelMotion.AnimatedPopup {
        id: clearHistoryConfirmation
        objectName: "clearHistoryConfirmation"
        font.family: settings.tokens.uiFontFamily
        font.pixelSize: settings.tokens.bodySize
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.max(1, Math.min(360, parent.width - 16))
        height: Math.max(1, Math.min(confirmationBody.implicitHeight + 2 * padding, parent.height - 16))
        padding: settings.tokens.formDialogPadding
        motionEnabled: settings.motionEnabled
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        onOpened: cancelClearHistory.forceActiveFocus(Qt.PopupFocusReason)
        background: Rectangle {
            objectName: "clearHistoryConfirmationSurface"
            radius: settings.tokens.formRadius
            color: settings.tokens.formSurface
            border.color: settings.tokens.formSurfaceBorder
        }
        contentItem: ColumnLayout {
            id: confirmationBody
            spacing: 8
            Caption {
                text: qsTr("清除历史记录？")
                color: settings.tokens.ink
                font.pixelSize: settings.tokens.bodySize
                font.weight: Font.DemiBold
            }
            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 0
                implicitHeight: warningText.implicitHeight
                contentHeight: warningText.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Label {
                    id: warningText
                    width: parent.width
                    font.family: settings.tokens.uiFontFamily
                    font.pixelSize: settings.tokens.bodySize
                    color: settings.tokens.ink
                    wrapMode: Text.Wrap
                    text: qsTr("将永久删除未固定且未收藏的剪贴板历史，无法撤销。固定项、收藏和自定义看板会保留。")
                }
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                FormButton {
                    id: cancelClearHistory
                    Layout.preferredWidth: Math.max(86, implicitWidth)
                    implicitHeight: 32
                    objectName: "cancelClearHistoryButton"
                    text: qsTr("取消")
                    onClicked: clearHistoryConfirmation.close()
                }
                FormButton {
                    Layout.preferredWidth: Math.max(86, implicitWidth)
                    implicitHeight: 32
                    destructive: true
                    objectName: "confirmClearHistoryButton"
                    text: qsTr("清除历史")
                    onClicked: {
                        clearHistoryConfirmation.close()
                        const result = settings.host.clearClipboardHistory()
                        const counts = qsTr("已清除 %1 条历史记录；失败 %2 条")
                            .arg(result.removed).arg(result.failed)
                        settings.notice = result.error.length > 0 ? counts + "\n" + result.error : counts
                    }
                }
            }
        }
    }
    motionEnabled: tokens.motionEnabled
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    anchors.centerIn: parent
    implicitWidth: 452
    width: Math.max(1, Math.min(implicitWidth, parent.width - 16))
    height: Math.max(1, Math.min(content.implicitHeight + 2 * padding, parent.height - 16))
    padding: Math.min(tokens.formPadding, width / 12)
    background: Rectangle {
        objectName: "clipboardSettingsSurface"
        radius: settings.tokens.formRadius
        color: settings.tokens.formSurface
        border.color: settings.tokens.formSurfaceBorder
    }
    function change(key) {
        const updated = Object.assign({}, preferences)
        updated[key] = !updated[key]
        notice = host.setClipboardPreferences(!!updated.plain, !!updated.control, !!updated.automaticOcr,
            !!updated.shortcuts) ? "" : key === "shortcuts" ? qsTr("快捷键已被占用或设置无法保存") : qsTr("设置无法保存")
    }
    onOpened: {
        notice = ""
        viewport.contentY = 0
        done.forceActiveFocus(Qt.PopupFocusReason)
    }
    onClosed: {
        clearHistoryConfirmation.close()
        const previous = returnFocusItem
        returnFocusItem = null
        restoreFocusRequested(previous)
    }
    component Caption: Label {
        Layout.fillWidth: true
        font.family: settings.tokens.uiFontFamily
        font.pixelSize: settings.tokens.smallSize
        color: settings.tokens.muted
        wrapMode: Text.Wrap
    }
    component FormButton: PanelMotion.Action {
        id: choice
        property bool destructive: false
        property bool multiline: false
        paletteTokens: settings.tokens
        verticalPadding: 4
        implicitWidth: Math.max(46, implicitContentWidth + 22)
        implicitHeight: multiline ? Math.max(30, implicitContentHeight + 10) : 30
        Layout.minimumWidth: 0
        contentItem: Text {
            text: choice.text
            font.family: settings.tokens.uiFontFamily
            font.pixelSize: settings.tokens.bodySize
            color: choice.destructive ? settings.tokens.error
                : choice.highlighted ? settings.tokens.highlightedText : settings.tokens.ink
            wrapMode: choice.multiline ? Text.Wrap : Text.NoWrap
            elide: choice.multiline ? Text.ElideNone : Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: PanelMotion.Surface {
            paletteTokens: settings.tokens
            pressed: choice.down
            radius: 9
            fillColor: choice.highlighted ? settings.tokens.accent : choice.hovered ? settings.tokens.toolbarHover : settings.tokens.previewWell
            outlineWidth: choice.visualFocus ? 2 : settings.tokens.highContrast ? 1 : 0
            border.color: settings.tokens.ink
        }
    }
    component Choice: FormButton {
        function ensureVisible() {
            if (!activeFocus) return
            const top = mapToItem(options, 0, 0).y
            viewport.contentY = Math.max(0, Math.min(top, Math.max(viewport.contentY, top + height - viewport.height)))
        }
        onActiveFocusChanged: ensureVisible()
    }
    component Setting: RowLayout {
        id: row
        required property string label
        required property string key
        property string off: qsTr("关闭")
        property string on: qsTr("开启")
        Layout.fillWidth: true
        Caption { text: row.label; color: settings.tokens.ink; font.pixelSize: settings.tokens.bodySize }
        Choice {
            objectName: "clipboardOption_" + row.key
            text: settings.preferences[row.key] ? row.on : row.off
            Accessible.name: row.label + " " + text
            highlighted: !!settings.preferences[row.key]
            onClicked: settings.change(row.key)
        }
    }
    contentItem: ColumnLayout {
        id: content
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            Caption { text: qsTr("剪贴板设置"); color: settings.tokens.ink; font.pixelSize: settings.tokens.brandSize; font.weight: Font.DemiBold }
            FormButton { id: done; text: qsTr("完成"); onClicked: settings.close() }
        }
        Caption { visible: settings.notice.length > 0; text: settings.notice; color: settings.tokens.ink }
        Flickable {
            id: viewport
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            implicitHeight: options.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentWidth: width
            contentHeight: options.implicitHeight
            ScrollBar.vertical: PanelScrollBar { motionEnabled: settings.motionEnabled }
            ColumnLayout {
                id: options
                width: Math.max(1, viewport.width - (viewport.contentHeight > viewport.height ? 12 : 0))
                spacing: 6
                Setting { label: qsTr("默认粘贴为纯文本"); key: "plain" }
                Caption { text: qsTr("按住 Shift 临时反转格式。图片和文件保持原样。") }
                Setting { label: qsTr("快速粘贴前九项"); key: "control"; off: "Alt + 1–9"; on: "Ctrl + 1–9" }
                Setting { visible: !!settings.preferences.shortcutSupport; label: qsTr("队列全局快捷键"); key: "shortcuts" }
                Caption { visible: !!settings.preferences.shortcutSupport; text: qsTr("Ctrl + Alt + Shift + C 开始或停止收集，V 粘贴下一项。") }
                RowLayout {
                    Layout.fillWidth: true
                    Caption { text: qsTr("历史保留期限"); color: settings.tokens.ink; font.pixelSize: settings.tokens.bodySize }
                    Choice {
                        objectName: "openHistoryRetentionButton"
                        text: qsTr("设置…")
                        Accessible.name: qsTr("设置历史保留期限")
                        onClicked: settings.host.openHistoryRetentionSettings()
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Caption { text: qsTr("清除历史记录"); color: settings.tokens.ink; font.pixelSize: settings.tokens.bodySize }
                    Choice {
                        objectName: "clearClipboardHistoryButton"
                        text: qsTr("清除…")
                        Accessible.name: qsTr("清除未固定和未收藏的剪贴板历史")
                        onClicked: clearHistoryConfirmation.open()
                    }
                }
                Setting { label: qsTr("自动识别新图片中的文字"); key: "automaticOcr" }
                Caption {
                    objectName: "automaticOcrExplanation"
                    text: qsTr("默认关闭。开启后，在本机识别新复制的图片和 Office 条目中的图像。比如截图里有“发票”，识别成功后在主搜索框搜“发票”就能找回原图。")
                }
                GridLayout {
                    id: historyOcrRow
                    Layout.fillWidth: true
                    columns: options.width < historyOcrButton.implicitWidth + 100 ? 1 : 2
                    onHeightChanged: if (historyOcrButton.activeFocus) Qt.callLater(historyOcrButton.ensureVisible)
                    Caption {
                        visible: text.length > 0 || historyOcrRow.columns === 2
                        text: settings.host.historyOcrStatus || ""
                    }
                    Choice {
                        id: historyOcrButton
                        objectName: "historyOcrToggle"
                        Layout.fillWidth: historyOcrRow.columns === 1
                        multiline: historyOcrRow.columns === 1
                        text: settings.host.historyOcrRunning ? qsTr("当前条目后停止") : qsTr("补识别历史图片与 Office 图像")
                        onClicked: settings.notice = settings.host.toggleHistoryOcr() ? "" : qsTr("历史仍在加载，请稍后重试")
                    }
                }
                Caption {
                    objectName: "historyOcrExplanation"
                    text: qsTr("在本机补识别剪贴板历史中的图片和 Office 图像，跳过已有结果的条目。识别后可用文字搜索并定位原图。停止前会完成当前条目。")
                }
                Caption {
                    objectName: "manualOcrExplanation"
                    text: qsTr("手动识别单张图片时，按 OCR 后端设置使用本机或在线服务。")
                }
                Caption { text: settings.host.captureStatus || ""; color: settings.tokens.ink }
                GridLayout {
                    Layout.fillWidth: true
                    columns: width < 340 ? 2 : 5
                    Repeater {
                        model: [5, 15, 30, 60, 0]
                        delegate: Choice {
                            required property int modelData
                            Layout.fillWidth: true
                            text: modelData ? qsTr("%1 分钟").arg(modelData) : settings.host.capturePaused ? qsTr("恢复") : qsTr("暂停")
                            Accessible.name: modelData ? qsTr("暂停采集 %1 分钟").arg(modelData) : text
                            onClicked: settings.notice = settings.host.pauseCaptureFor(modelData ? modelData * 60 : settings.host.capturePaused ? 0 : -1)
                                ? "" : qsTr("采集状态未能保存到磁盘")
                        }
                    }
                }
            }
        }
    }
}
