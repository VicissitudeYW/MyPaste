import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

PanelMotion.AnimatedPopup {
    id: root
    required property var paletteTokens
    required property var panelBridge
    required property var hostWindow
    required property var anchorToolbar

    motionEnabled: paletteTokens.motionEnabled
    objectName: "expandedPreviewDialog"
    parent: Overlay.overlay
    popupType: Popup.Window
    margins: -1

    readonly property rect workArea: hostWindow.localAvailableWorkArea
    readonly property real edgeMargin: Math.min(paletteTokens.floatingMargin,
        Math.max(0, (workArea.width - 1) / 2), Math.max(0, (workArea.height - 1) / 2))
    readonly property real heightLimit: Math.max(1, Math.min(560, workArea.height - edgeMargin * 2))
    readonly property bool compact: heightLimit < 340 || width < 360
    readonly property int bodyInset: compact ? 10 : 16
    readonly property bool fitText: (kind === paletteTokens.contentTypeText || kind === paletteTokens.contentTypeRichText) && !hasImage
    readonly property bool pasteReferenceStyle: paletteTokens.lightReferenceLayout && !compact
    property point anchorPoint: Qt.point(0, 0)

    implicitWidth: Math.max(1, Math.min(820, workArea.width - edgeMargin * 2))
    implicitHeight: fitText ? Math.min(heightLimit, Math.ceil(topPadding + bottomPadding + previewHeader.implicitHeight
        + previewMetadata.implicitHeight + 2 * previewLayout.spacing + 2 * bodyInset
        + Math.max(3 * expandedPreviewBody.font.pixelSize, expandedPreviewBody.contentHeight))) : heightLimit
    width: implicitWidth
    height: implicitHeight
    x: Math.max(workArea.x + edgeMargin, Math.min(workArea.x + workArea.width - edgeMargin - width,
        anchorPoint.x - width / 2))
    y: Math.max(workArea.y + edgeMargin, Math.min(workArea.y + workArea.height - edgeMargin - height,
        anchorPoint.y - height - paletteTokens.floatingMargin))
    padding: paletteTokens.floatingPadding
    modal: true
    dim: false
    focus: true
    closePolicy: Popup.CloseOnEscape

    property Item returnFocusItem: null
    readonly property var details: panelBridge.expandedPreview || ({})
    readonly property int kind: details.contentType || 0
    readonly property string typeName: paletteTokens.contentTypeName(kind)
    readonly property bool isLink: kind === paletteTokens.contentTypeLink && !!details.linkUrl
    readonly property bool hasImage: !isLink && (!!details.imageUrl || !!details.originalImageUrl
        || !!details.imageLoading || !!details.imageError || kind === paletteTokens.contentTypeImage)
    readonly property bool hasBody: expandedPreviewBody.text.length > 0

    function openForItem(boardId, itemId, previousFocus) {
        if (!itemId || !hostWindow.visible || !hostWindow.presentationVisible || hostWindow.popupOpen
            || anchorToolbar.inputMethodComposing)
            return
        const opened = hostWindow.showingGlobalResults ? panelBridge.openBoardExpandedPreview(boardId, itemId)
            : boardId === panelBridge.selectedBoard && panelBridge.openExpandedPreview(itemId)
        if (!opened) return
        anchorPoint = hostWindow.anchorForItem({boardId: boardId, itemId: itemId}, parent)
        returnFocusItem = previousFocus
        open()
    }

    function restoreFocus() {
        if (visible) return
        const previousFocus = returnFocusItem
        returnFocusItem = null
        hostWindow.restoreFloatingSurfaceFocus(previousFocus)
    }

    onOpened: {
        if (hasImage || isLink) closeExpandedPreviewButton.forceActiveFocus()
        else expandedPreviewBody.forceActiveFocus()
    }

    onClosed: {
        expandedPreviewImageViewer.resetView()
        panelBridge.clearExpandedPreview()
        restoreFocus()
    }

    background: Rectangle {
        objectName: "expandedPreviewSurface"
        radius: root.paletteTokens.floatingRadius
        color: root.pasteReferenceStyle
            ? root.paletteTokens.expandedPreviewSurface : root.paletteTokens.floatingSurface
        border.width: 1
        border.color: root.pasteReferenceStyle
            ? root.paletteTokens.expandedPreviewBorder : root.paletteTokens.floatingBorder
    }

    contentItem: ColumnLayout {
        id: previewLayout
        spacing: root.compact ? 6 : 10
        RowLayout {
            id: previewHeader
            Layout.fillWidth: true
            Rectangle {
                objectName: "expandedPreviewSwatch"
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                visible: root.kind === root.paletteTokens.contentTypeColor
                radius: 5
                color: root.details.itemColor || "transparent"
                border.color: root.paletteTokens.cardBorder
            }
            Label {
                objectName: "expandedPreviewTitle"
                Layout.fillWidth: true
                text: root.details.title || qsTr("预览")
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root.paletteTokens.ink
                font.pixelSize: root.compact ? root.paletteTokens.titleSize : root.paletteTokens.brandSize
                font.weight: Font.Medium
                leftPadding: 8
            }
            PanelMotion.Action {
                id: closeExpandedPreviewButton
                paletteTokens: root.paletteTokens
                objectName: "closeExpandedPreviewButton"
                text: qsTr("关闭")
                Layout.preferredHeight: root.compact ? 28 : 34
                horizontalPadding: 16
                contentItem: Text {
                    text: closeExpandedPreviewButton.text
                    textFormat: Text.PlainText
                    font: closeExpandedPreviewButton.font
                    color: root.paletteTokens.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: PanelMotion.Surface {
                    paletteTokens: root.paletteTokens
                    pressed: closeExpandedPreviewButton.down
                    radius: height / 2
                    fillColor: closeExpandedPreviewButton.down ? root.paletteTokens.toolbarPressed
                        : closeExpandedPreviewButton.hovered ? root.paletteTokens.toolbarHover : root.paletteTokens.control
                    outlineWidth: closeExpandedPreviewButton.visualFocus || root.paletteTokens.highContrast ? 1 : 0
                    border.color: root.paletteTokens.ink
                }
                onClicked: root.close()
            }
        }
        Label {
            id: previewMetadata
            objectName: "expandedPreviewMetadata"
            Layout.fillWidth: true
            visible: !root.hasImage || !root.compact
            text: {
                const details = root.details
                const time = details.copiedAt ? Qt.formatDateTime(details.copiedAt, "yyyy-MM-dd HH:mm") : ""
                return [root.typeName, details.sourceApp || qsTr("剪贴板"), time]
                    .filter(function(value) { return value.length > 0 }).join(" · ")
            }
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: root.paletteTokens.muted
            font.pixelSize: root.paletteTokens.smallSize
        }
        PanelScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            visible: root.isLink
            motionEnabled: root.paletteTokens.motionEnabled
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            PanelLinkPreview {
                width: parent.width
                tokens: root.hostWindow.presentationTokens
                url: root.details.linkUrl || ""
                domain: root.details.linkDomain || ""
                title: root.details.linkTitle || ""
                faviconUrl: root.details.linkFaviconUrl || ""
                coverUrl: root.isLink ? root.details.imageUrl || "" : ""
                enabled: !root.panelBridge.linkActionPending
                onActionRequested: function(action) {
                    const entry = root.details
                    if (root.panelBridge.performItemLinkAction(entry.boardId, entry.itemId, action)) root.close()
                }
            }
        }
        PanelImagePreview {
            id: expandedPreviewImageViewer
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: root.availableHeight * (root.hasBody ? 0.62 : 1)
            Layout.minimumHeight: 0
            visible: root.hasImage
            tokens: root.hostWindow.presentationTokens
            previewActive: root.visible && visible
            itemKey: (root.details.boardId || "") + "/" + (root.details.itemId || "")
            thumbnailUrl: root.details.imageUrl || ""
            originalImageUrl: root.details.originalImageUrl || ""
            imageLoading: !!root.details.imageLoading
            imageError: root.details.imageError || ""
            imageWidth: root.details.imageWidth || 0
            imageHeight: root.details.imageHeight || 0
        }
        Rectangle {
            objectName: "expandedPreviewBodySurface"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: root.availableHeight * (root.hasImage ? 0.28 : 1)
            Layout.minimumHeight: 0
            visible: !root.isLink && (!root.hasImage || root.hasBody)
            radius: root.paletteTokens.floatingInnerRadius
            color: root.pasteReferenceStyle
                ? root.paletteTokens.expandedPreviewBody : root.paletteTokens.card
            border.width: root.pasteReferenceStyle || root.paletteTokens.highContrast ? 1 : 0
            border.color: root.pasteReferenceStyle
                ? root.paletteTokens.expandedPreviewBodyBorder : root.paletteTokens.cardBorder
            PanelScrollView {
                objectName: "expandedPreviewScrollView"
                anchors.fill: parent
                anchors.margins: Math.min(root.bodyInset, parent.width / 4, parent.height / 4)
                motionEnabled: root.paletteTokens.motionEnabled
                clip: true
                contentWidth: availableWidth
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                TextArea {
                    id: expandedPreviewBody
                    objectName: "expandedPreviewBody"
                    text: root.details.body || ""
                    placeholderText: qsTr("没有可预览的正文")
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    readOnly: true
                    selectByMouse: true
                    padding: 0
                    color: root.paletteTokens.ink
                    placeholderTextColor: root.paletteTokens.muted
                    font.family: root.paletteTokens.uiFontFamily
                    font.pixelSize: root.compact ? root.paletteTokens.bodySize : root.paletteTokens.cardBodySize
                    background: null
                    Accessible.name: qsTr("预览正文")
                }
            }
        }
    }
}
