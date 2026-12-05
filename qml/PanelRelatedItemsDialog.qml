// input: Explicitly staged source identity and source-bound local related-item state.
// output: Bounded scope consent, retryable results and verified navigation to local items.
// pos: Quick related-item dialog sharing the local writing inference lifecycle.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Dialog {
    id: dialog
    objectName: "relatedItemsDialog"
    required property var host
    required property var tokens
    required property real panelWidth
    required property real panelHeight
    property string sourceBoardId: ""
    property string itemId: ""
    property Item returnFocusItem: null
    property bool attempted: false
    property bool navigationInProgress: false
    property int locatedRow: -1
    property string navigationError: ""
    readonly property bool compact: panelHeight < 240
    readonly property var details: host.writingResult || ({})
    readonly property bool resultMatches: sourceBoardId.length > 0 && itemId.length > 0
        && details.mode === "related" && details.boardId === sourceBoardId
        && details.itemId === itemId
    readonly property bool pending: resultMatches && !!details.pending
    readonly property string errorText: resultMatches ? (details.error || "") : ""
    readonly property var relatedItems: resultMatches && !pending && errorText.length === 0
        ? (details.relatedItems || []) : []
    readonly property bool completed: attempted && resultMatches && !pending
        && errorText.length === 0
    readonly property string sourceBoardTitle: {
        const board = host.navigationBoards.find(function(value) {
            return value.boardId === dialog.sourceBoardId
        })
        return board ? board.title : sourceBoardId
    }
    readonly property string statusText: pending ? (details.phase || qsTr("正在本地查找相关条目…"))
        : errorText || (attempted && !resultMatches && host.localRelatedItemsEnabled
            ? qsTr("来源或设置已变化，请重新查找") : "")
    signal restoreFocusRequested(var previousFocus)
    signal itemLocated(int row)

    anchors.centerIn: parent
    width: Math.max(1, Math.min(620, panelWidth - 16))
    height: Math.max(1, Math.min(440, panelHeight - 16))
    padding: compact || width < 290 ? 8 : 14
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    font.family: tokens.uiFontFamily
    font.pixelSize: tokens.bodySize

    function openForItem(boardId, stableId, previousFocus) {
        if (!boardId || !stableId) return false
        host.clearRelatedItems()
        sourceBoardId = boardId
        itemId = stableId
        returnFocusItem = previousFocus
        attempted = false
        navigationError = ""
        locatedRow = -1
        if (!visible) open()
        return true
    }
    function startLookup() {
        if (pending || !host.localRelatedItemsEnabled || !sourceBoardId || !itemId) return false
        attempted = true
        navigationError = ""
        return host.requestRelatedItems(sourceBoardId, itemId)
    }
    function showItem(stableId) {
        navigationInProgress = true
        const row = host.showRelatedItem(stableId)
        navigationInProgress = false
        if (row < 0) {
            navigationError = host.status || qsTr("条目仍在载入或已变化，请稍后重试")
            return false
        }
        locatedRow = row
        close()
        return true
    }
    onOpened: {
        if (startButton.enabled) startButton.forceActiveFocus()
        else settingsButton.forceActiveFocus()
    }
    onClosed: {
        const previousFocus = returnFocusItem
        const row = locatedRow
        returnFocusItem = null
        sourceBoardId = ""
        itemId = ""
        attempted = false
        locatedRow = -1
        navigationError = ""
        host.clearRelatedItems()
        if (row >= 0) itemLocated(row)
        else restoreFocusRequested(previousFocus)
    }

    background: Rectangle {
        color: dialog.tokens.card
        radius: 14
        border.color: dialog.tokens.cardBorder
    }
    contentItem: ColumnLayout {
        spacing: dialog.compact ? 4 : 8
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                text: qsTr("查找相关条目")
                textFormat: Text.PlainText
                color: dialog.tokens.ink
                font.pixelSize: dialog.compact ? dialog.tokens.bodySize : dialog.tokens.titleSize
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            Item {
                objectName: "relatedItemsPendingIndicator"
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                visible: dialog.pending
                PanelIcon {
                    objectName: "relatedItemsPendingStaticIcon"
                    anchors.centerIn: parent
                    visible: dialog.pending && !dialog.tokens.motionEnabled
                    name: "search"
                    color: dialog.tokens.muted
                    size: 22
                    Accessible.name: qsTr("正在本地查找")
                }
                BusyIndicator {
                    objectName: "relatedItemsPendingBusyIndicator"
                    anchors.fill: parent
                    visible: dialog.pending && dialog.tokens.motionEnabled
                    running: visible
                    Accessible.name: qsTr("正在本地查找")
                }
            }
            Button {
                objectName: "closeRelatedItemsButton"
                text: dialog.pending ? qsTr("取消") : qsTr("关闭")
                Layout.preferredHeight: 28
                onClicked: dialog.close()
            }
        }
        PanelScrollView {
            id: resultScroll
            objectName: "relatedItemsScrollView"
            motionEnabled: dialog.tokens.motionEnabled
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 0
            Layout.minimumHeight: 0
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ColumnLayout {
                width: resultScroll.availableWidth
                spacing: dialog.compact ? 6 : 10
                Label {
                    objectName: "relatedItemsScope"
                    Layout.fillWidth: true
                    text: qsTr("范围为「%1」最近 8 条合格文本，最多返回 3 条相关结果。")
                        .arg(dialog.sourceBoardTitle)
                    textFormat: Text.PlainText
                    color: dialog.tokens.ink
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "relatedItemsPrivacyNotice"
                    Layout.fillWidth: true
                    text: qsTr("开始后在本机处理所选文本及候选摘要。未知来源、排除应用和可识别的敏感条目会被跳过。")
                    textFormat: Text.PlainText
                    color: dialog.tokens.muted
                    font.pixelSize: dialog.tokens.smallSize
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "relatedItemsLegacyNotice"
                    Layout.fillWidth: true
                    text: qsTr("旧记录可能缺少来源或已丢失敏感标记，参与范围有限，也无法识别所有敏感内容。")
                    textFormat: Text.PlainText
                    color: dialog.tokens.muted
                    font.pixelSize: dialog.tokens.smallSize
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "relatedItemsDisabledNotice"
                    Layout.fillWidth: true
                    visible: !dialog.host.localRelatedItemsEnabled
                    text: qsTr("相关条目查找默认关闭。请在设置中单独启用，并选择本地引擎和模型。")
                    textFormat: Text.PlainText
                    color: dialog.tokens.muted
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "relatedItemsStatus"
                    Layout.fillWidth: true
                    visible: dialog.statusText.length > 0
                    text: dialog.statusText
                    textFormat: Text.PlainText
                    color: dialog.errorText.length > 0 ? dialog.tokens.error : dialog.tokens.muted
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "relatedItemsCounts"
                    Layout.fillWidth: true
                    visible: dialog.resultMatches && !dialog.pending
                    text: qsTr("候选 %1 条 · 跳过 %2 条")
                        .arg(dialog.details.candidateCount || 0).arg(dialog.details.skippedCount || 0)
                    textFormat: Text.PlainText
                    color: dialog.tokens.muted
                    font.pixelSize: dialog.tokens.smallSize
                    wrapMode: Text.Wrap
                }
                Label {
                    objectName: "relatedItemsEmptyState"
                    Layout.fillWidth: true
                    visible: dialog.completed && dialog.relatedItems.length === 0
                    text: qsTr("在本次候选范围内没有找到相关条目。")
                    textFormat: Text.PlainText
                    color: dialog.tokens.muted
                    wrapMode: Text.Wrap
                }
                Repeater {
                    model: dialog.relatedItems
                    delegate: Rectangle {
                        required property var modelData
                        objectName: "relatedItem:" + modelData.itemId
                        Layout.fillWidth: true
                        implicitHeight: resultContent.implicitHeight + 16
                        radius: 8
                        color: dialog.tokens.searchBackground
                        border.color: dialog.tokens.cardBorder
                        ColumnLayout {
                            id: resultContent
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6
                            Label {
                                objectName: "relatedItemTitle"
                                Layout.fillWidth: true
                                text: modelData.title || qsTr("文本条目")
                                textFormat: Text.PlainText
                                color: dialog.tokens.ink
                                font.weight: Font.Medium
                                wrapMode: Text.Wrap
                            }
                            Label {
                                objectName: "relatedItemExcerpt"
                                Layout.fillWidth: true
                                text: modelData.excerpt || ""
                                textFormat: Text.PlainText
                                color: dialog.tokens.muted
                                wrapMode: Text.Wrap
                            }
                            Button {
                                objectName: "showRelatedItem:" + modelData.itemId
                                Layout.alignment: Qt.AlignRight
                                Layout.preferredHeight: 28
                                text: qsTr("前往条目")
                                onClicked: dialog.showItem(modelData.itemId)
                            }
                        }
                    }
                }
                Label {
                    objectName: "relatedItemsNavigationError"
                    Layout.fillWidth: true
                    visible: dialog.navigationError.length > 0
                    text: dialog.navigationError
                    textFormat: Text.PlainText
                    color: dialog.tokens.error
                    wrapMode: Text.Wrap
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Button {
                id: settingsButton
                objectName: "relatedItemsSettingsButton"
                text: qsTr("设置")
                Layout.preferredHeight: 28
                leftPadding: dialog.compact ? 6 : 10
                rightPadding: dialog.compact ? 6 : 10
                onClicked: dialog.host.openLocalWritingSettings()
            }
            Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
            Button {
                id: startButton
                objectName: "startRelatedItemsButton"
                text: dialog.pending ? qsTr("查找中…")
                    : dialog.attempted ? qsTr("重试") : qsTr("开始查找")
                Layout.preferredHeight: 28
                leftPadding: dialog.compact ? 6 : 10
                rightPadding: dialog.compact ? 6 : 10
                enabled: dialog.host.localRelatedItemsEnabled && !dialog.pending
                    && dialog.sourceBoardId.length > 0 && dialog.itemId.length > 0
                onClicked: dialog.startLookup()
            }
        }
    }
}
