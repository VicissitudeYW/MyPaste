// input: Display-only model roles, shared display time, theme tokens and stable-ID selection intents.
// output: Type-specific cards with fixed photo headers, complete cached previews and selection intents.
// pos: Quick presentation only; original MIME remains in the shared C++ session.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: card
    objectName: "clipboardCard:" + stableId
    required property var entry
    required property var tokens
    required property string sourceBoardId
    property bool current: false
    property bool keyboardFocused: false
    property bool multiSelected: false
    property bool selectionEnabled: true
    property bool compact: false
    property bool reorderEnabled: false
    property bool nativeDragEnabled: false
    property string sourceBoardTitle: ""
    property real displayTimeMs: Date.now()
    readonly property bool shortCard: compact || height < 176
    readonly property string stableId: entry.itemId
    readonly property int kind: entry.contentType
    readonly property bool supportsMultiSelect: kind === 1 || kind === 2 || kind === 4 || kind === 5
    readonly property bool photo: kind === 3
    readonly property bool link: kind === 2
    readonly property bool file: kind === 5 || kind === 7
    readonly property bool swatch: kind === 6
    readonly property bool hasImage: entry.imageUrl.length > 0
    readonly property bool imageAvailable: hasImage && previewImage.status === Image.Ready
    readonly property bool photoReady: photo && imageAvailable
    readonly property bool imageLoading: entry.previewState === 2 || (hasImage && previewImage.status === Image.Loading)
    readonly property string caption: entry["alias"] || entry.title || (link ? entry.previewText : "")
    readonly property color swatchColor: entry.itemColor
    readonly property string normalizedSourceApp: String(entry.sourceApp || "").trim().toLowerCase()
    readonly property bool wechatSource: !swatch && (normalizedSourceApp === "微信"
        || normalizedSourceApp === "wechat" || normalizedSourceApp === "weixin")
    function linear(c) { return c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4) }
    readonly property color displaySwatch: Qt.rgba(
        swatchColor.r * swatchColor.a + tokens.card.r * (1 - swatchColor.a),
        swatchColor.g * swatchColor.a + tokens.card.g * (1 - swatchColor.a),
        swatchColor.b * swatchColor.a + tokens.card.b * (1 - swatchColor.a), 1)
    readonly property real swatchLuminance: 0.2126 * linear(displaySwatch.r) + 0.7152 * linear(displaySwatch.g) + 0.0722 * linear(displaySwatch.b)
    readonly property color foreground: swatch ? (swatchLuminance > 0.179 ? "#000000" : "#ffffff")
        : wechatSource ? tokens.wechatInk : tokens.ink
    readonly property color secondary: swatch ? foreground
        : wechatSource ? tokens.wechatMuted : tokens.muted
    readonly property color headerForeground: photoReady ? (tokens.highContrast ? tokens.ink : "#ffffff") : foreground
    readonly property color headerSecondary: photoReady ? (tokens.highContrast ? tokens.muted : "#ffffff") : secondary
    signal chosen()
    signal selectionToggleRequested(string itemId)
    signal selectionRangeRequested(string itemId)
    signal activated()
    signal reorderRequested(string itemId, string targetItemId, bool before)
    signal externalDragRequested(string boardId, string itemId)
    signal contextMenuRequested(string itemId, point position, var sourceItem)
    radius: tokens.cardRadius
    clip: true
    color: swatch ? displaySwatch : wechatSource ? tokens.wechatCard
        : kind === 1 ? tokens.note : kind === 4 ? tokens.richNote : tokens.card
    readonly property bool motionEnabled: tokens.motionEnabled
    readonly property real selectionBorderWidth: current ? 3 : multiSelected ? 2 : 1
    readonly property color selectionBorderColor: current || multiSelected ? tokens.accent : tokens.cardBorder
    function updateSelectionWidth() {
        if (!selectionWidthAnimation) return
        selectionWidthAnimation.stop()
        selectionWidthAnimation.to = selectionBorderWidth
        if (motionEnabled) selectionWidthAnimation.start()
        else border.width = selectionBorderWidth
    }
    function updateSelectionColor() {
        if (!selectionColorAnimation) return
        selectionColorAnimation.stop()
        selectionColorAnimation.to = selectionBorderColor
        if (motionEnabled) selectionColorAnimation.start()
        else border.color = selectionBorderColor
    }
    onSelectionBorderWidthChanged: updateSelectionWidth()
    onSelectionBorderColorChanged: updateSelectionColor()
    border.width: 1
    border.color: "transparent"
    NumberAnimation {
        id: selectionWidthAnimation
        target: card
        property: "border.width"
        duration: 100
    }
    ColorAnimation {
        id: selectionColorAnimation
        target: card
        property: "border.color"
        duration: 100
    }
    onMotionEnabledChanged: {
        if (!motionEnabled) {
            updateSelectionWidth()
            updateSelectionColor()
            if (hoverOverlay) hoverOverlay.updateColor()
        }
    }
    Component.onCompleted: {
        selectionWidthAnimation.stop()
        selectionColorAnimation.stop()
        border.width = selectionBorderWidth
        border.color = selectionBorderColor
    }
    Drag.keys: ["mpaste-card"]
    Drag.supportedActions: Qt.CopyAction
    Drag.source: card
    Drag.hotSpot: card.mapFromItem(null, cardDragHandler.centroid.scenePosition)

    DropArea {
        objectName: "cardReorderDropArea:" + card.stableId
        anchors.fill: parent
        enabled: card.reorderEnabled
        keys: ["mpaste-card"]
        onDropped: function(drop) {
            const source = drop.source
            if (!source || source === card || source.sourceBoardId !== card.sourceBoardId)
                return
            card.reorderRequested(source.stableId, card.stableId, drop.x < width / 2)
            drop.acceptProposedAction()
        }
        Rectangle {
            anchors.fill: parent
            radius: card.radius
            color: tokens.accent
            opacity: parent.containsDrag ? 0.16 : 0
        }
    }

    function relativeTime(stamp) {
        const seconds = Math.max(0, (card.displayTimeMs - new Date(stamp).getTime()) / 1000)
        if (!isFinite(seconds)) return ""
        if (seconds < 60) return qsTr("刚刚")
        if (seconds < 3600) return qsTr("%1 分钟").arg(Math.floor(seconds / 60))
        if (seconds < 86400) return qsTr("%1 小时").arg(Math.floor(seconds / 3600))
        if (seconds < 604800) return qsTr("%1 天").arg(Math.floor(seconds / 86400))
        return Qt.formatDateTime(stamp, "MM-dd")
    }
    readonly property string typeName: kind === 2 ? qsTr("链接") : kind === 3 ? qsTr("图片")
        : kind === 5 ? qsTr("文件") : kind === 6 ? qsTr("颜色") : kind === 7 ? qsTr("文档")
        : kind === 4 ? qsTr("富文本") : qsTr("文本")

    ColumnLayout {
        id: cardLayout
        anchors.fill: parent
        anchors.margins: card.photoReady ? 8 : Math.min(card.shortCard ? 5 : 14, card.width / 8, card.height / 8)
        spacing: card.shortCard ? 2 : tokens.cardSectionGap

        Item {
            visible: !card.photoReady
            Layout.fillWidth: true
            Layout.minimumHeight: cardHeader.implicitHeight
            Layout.preferredHeight: cardHeader.height
        }

        Flickable {
            id: viewport
            objectName: "cardContentViewport"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            contentWidth: width
            contentHeight: content.height
            clip: true
            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: PanelScrollBar {
                policy: ScrollBar.AsNeeded
                motionEnabled: card.tokens.motionEnabled
            }
            ColumnLayout {
                id: content
                width: viewport.width
                height: card.photoReady ? implicitHeight : Math.max(implicitHeight, viewport.height)
                spacing: card.shortCard ? 6 : tokens.cardContentGap
                Image {
                    id: previewImage
                    readonly property real naturalHeight: implicitWidth > 0 ? width * implicitHeight / implicitWidth : 0
                    objectName: "cardImage"
                    source: entry.imageUrl
                    visible: card.imageAvailable
                    asynchronous: true
                    cache: false
                    fillMode: Image.PreserveAspectFit
                    sourceSize: Qt.size(480,400)
                    clip: true
                    Layout.fillWidth: true
                    Layout.preferredHeight: card.photoReady ? naturalHeight
                        : card.photo ? Math.max(72, viewport.height - (card.caption.length > 0 ? 90 : 32)) : 96
                    Layout.minimumHeight: card.photoReady ? naturalHeight : visible ? 72 : 0
                    Layout.maximumHeight: card.photoReady ? naturalHeight : Number.POSITIVE_INFINITY
                    Accessible.name: card.caption || card.typeName
                }
                Item {
                    visible: (card.photo && !card.imageAvailable) || card.file || (card.link && !card.imageAvailable)
                    Layout.fillWidth: true
                    Layout.fillHeight: card.file || card.photo
                    Layout.minimumHeight: card.file ? 56 : card.photo ? 88 : 48
                    Rectangle {
                        objectName: "previewWell"
                        anchors.fill: parent
                        radius: 10
                        color: tokens.previewWell
                        visible: card.photo || (card.link && !card.imageAvailable)
                    }
                    PanelIcon {
                        anchors.centerIn: parent
                        name: card.file ? "file" : card.photo ? "image" : "link"
                        size: card.file ? 68 : 36
                        color: tokens.muted
                    }
                    Label {
                        objectName: "previewMessage"
                        visible: card.photo && !card.imageAvailable
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        width: parent.width
                        text: card.imageLoading ? qsTr("正在载入预览") : qsTr("预览暂不可用")
                        textFormat: Text.PlainText
                        color: tokens.muted
                        font.pixelSize: tokens.smallSize
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                    }
                }
                Label {
                    visible: card.caption.length > 0 && !card.swatch
                    text: card.caption
                    textFormat: Text.PlainText
                    color: card.foreground
                    font.pixelSize: tokens.titleSize
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Label {
                    visible: card.file
                    text: entry.displayDetail || entry.previewText || qsTr("文件")
                    textFormat: Text.PlainText
                    color: card.foreground
                    font.pixelSize: tokens.bodySize
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WrapAnywhere
                    maximumLineCount: 2
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
                Label {
                    visible: card.link || (card.file && entry.fileCount > 1)
                    text: card.link ? entry.displayDetail : qsTr("%1 个文件").arg(entry.fileCount)
                    textFormat: Text.PlainText
                    color: card.secondary
                    font.pixelSize: tokens.smallSize
                    horizontalAlignment: card.file ? Text.AlignHCenter : Text.AlignLeft
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Label {
                    objectName: "cardText"
                    visible: !card.file && !card.link && !card.photo && !card.swatch && !card.imageAvailable
                    text: entry.previewText
                    textFormat: Text.PlainText
                    color: card.foreground
                    font.pixelSize: tokens.bodySize
                    lineHeight: tokens.bodyLineHeight
                    wrapMode: Text.Wrap
                    maximumLineCount: card.shortCard ? 3 : 6
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Layout.fillHeight: visible
                    Layout.minimumHeight: implicitHeight
                }
                Item { visible: card.swatch; Layout.fillHeight: true; Layout.minimumHeight: 52 }
                Label {
                    visible: card.swatch
                    text: card.swatchColor.toString().toUpperCase()
                    textFormat: Text.PlainText
                    color: card.foreground
                    font.pixelSize: 24
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
            TapHandler {
                enabled: card.selectionEnabled && card.supportsMultiSelect
                acceptedButtons: Qt.LeftButton
                acceptedModifiers: Qt.ControlModifier
                onTapped: card.selectionToggleRequested(card.stableId)
            }
            TapHandler {
                enabled: card.selectionEnabled
                acceptedButtons: Qt.LeftButton
                acceptedModifiers: Qt.ShiftModifier
                onTapped: card.selectionRangeRequested(card.stableId)
            }
        }

        Rectangle {
            objectName: "cardMetadataDivider"
            visible: !card.photoReady
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: card.secondary
            opacity: 0.28
        }
        RowLayout {
            objectName: "cardMetadata"
            Layout.fillWidth: true
            spacing: 6
            Label {
                objectName: "cardSourceApp"
                text: card.sourceBoardTitle.length > 0
                    ? card.sourceBoardTitle + (entry.sourceApp ? " · " + entry.sourceApp : "")
                    : (entry.sourceApp || qsTr("剪贴板"))
                textFormat: Text.PlainText
                color: card.secondary
                font.pixelSize: tokens.smallSize
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }
    Rectangle {
        objectName: "photoHeaderBacking"
        visible: card.photoReady
        x: cardHeader.x - 4
        y: cardHeader.y - 4
        width: cardHeader.width + 8
        height: cardHeader.height + 8
        radius: 6
        color: tokens.highContrast ? tokens.card : "#bf000000"
        z: 1
    }
    RowLayout {
        id: cardHeader
        objectName: "cardDragHandle"
        anchors.left: cardLayout.left
        anchors.right: cardLayout.right
        anchors.top: cardLayout.top
        anchors.leftMargin: card.photoReady ? 6 : 0
        anchors.rightMargin: card.photoReady ? 6 : 0
        anchors.topMargin: card.photoReady ? 12 : 0
        height: Math.max(22, implicitHeight)
        z: 2
        spacing: 8

        ToolTip.visible: card.nativeDragEnabled && headerHover.hovered && !cardDragHandler.active
        ToolTip.delay: 600
        ToolTip.text: qsTr("拖动卡片标题到其他应用")
        HoverHandler {
            id: headerHover
            cursorShape: Qt.OpenHandCursor
        }

        RowLayout {
            objectName: "cardTypeTime"
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 8
            Label {
                objectName: "cardType"
                text: card.typeName
                textFormat: Text.PlainText
                color: card.headerForeground
                font.pixelSize: tokens.bodySize
                font.weight: Font.Medium
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.maximumWidth: implicitWidth
                Layout.alignment: Qt.AlignBaseline
                elide: Text.ElideRight
            }
            Label {
                objectName: "cardTime"
                text: card.relativeTime(entry.copiedAt)
                textFormat: Text.PlainText
                color: card.headerSecondary
                font.pixelSize: tokens.smallSize
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.alignment: Qt.AlignBaseline
            }
        }
        PanelIcon {
            visible: entry.pinned
            name: "pin"
            color: card.headerForeground
            size: 14
            Layout.minimumWidth: 14
        }
        Image {
            id: sourceAppIcon
            objectName: "cardSourceAppIcon"
            source: entry.iconUrl
            visible: status === Image.Ready
            sourceSize: Qt.size(22,22)
            Layout.preferredWidth: 22
            Layout.minimumWidth: 22
            Layout.preferredHeight: 22
            fillMode: Image.PreserveAspectFit
            Accessible.name: entry.sourceApp
        }
        PanelIcon {
            objectName: "cardSourceFallbackIcon"
            visible: sourceAppIcon.status !== Image.Ready
            name: "clipboard"
            size: 18
            color: card.headerSecondary
            Layout.minimumWidth: 18
        }
    }

    Rectangle {
        id: hoverOverlay
        objectName: "cardKeyboardFocusRing"
        anchors.fill: parent
        radius: card.radius
        readonly property color targetColor: hover.hovered ? tokens.cardHover : "transparent"
        function updateColor() {
            if (!hoverColorAnimation) return
            hoverColorAnimation.stop()
            hoverColorAnimation.to = targetColor
            if (card.motionEnabled) hoverColorAnimation.start()
            else color = targetColor
        }
        onTargetColorChanged: updateColor()
        color: "transparent"
        ColorAnimation {
            id: hoverColorAnimation
            target: hoverOverlay
            property: "color"
            duration: 100
        }
        Component.onCompleted: {
            hoverColorAnimation.stop()
            color = targetColor
        }
        border.width: card.keyboardFocused && card.current ? 1 : 0
        border.color: card.swatch ? card.foreground : tokens.ink
        anchors.margins: 5
    }
    HoverHandler { id: hover }
    DragHandler {
        id: cardDragHandler
        objectName: "cardDragHandler"
        parent: cardHeader
        acceptedButtons: Qt.LeftButton
        target: null
        property bool handedOff: false
        property string draggedBoardId: ""
        property string draggedItemId: ""
        function startExternalDragIfOutside() {
            const window = card.Window.window
            if (!card.nativeDragEnabled || !active || handedOff || !window)
                return
            const point = centroid.scenePosition
            if (point.x >= 0 && point.x < window.width && point.y >= 0 && point.y < window.height)
                return

            handedOff = true
            card.Drag.cancel()
            card.externalDragRequested(draggedBoardId, draggedItemId)
        }
        onActiveChanged: {
            if (active) {
                handedOff = false
                draggedBoardId = card.sourceBoardId
                draggedItemId = card.stableId
                card.Drag.start()
                if (card.nativeDragEnabled)
                    Qt.callLater(startExternalDragIfOutside)
            } else if (card.Drag.active) {
                card.Drag.drop()
            }
        }
        onCentroidChanged: {
            // QDrag can dispatch events, so leave the pointer handler before starting it.
            if (card.nativeDragEnabled && active && !handedOff)
                Qt.callLater(startExternalDragIfOutside)
        }
    }
    TapHandler {
        acceptedButtons: Qt.LeftButton
        acceptedModifiers: Qt.NoModifier
        onTapped: card.chosen()
        onDoubleTapped: card.activated()
    }
    TapHandler {
        enabled: card.selectionEnabled && card.supportsMultiSelect
        acceptedButtons: Qt.LeftButton
        acceptedModifiers: Qt.ControlModifier
        onTapped: function(eventPoint) {
            if (viewport.contains(viewport.mapFromItem(card, eventPoint.position)))
                return
            card.selectionToggleRequested(card.stableId)
        }
    }
    TapHandler {
        enabled: card.selectionEnabled
        acceptedButtons: Qt.LeftButton
        acceptedModifiers: Qt.ShiftModifier
        onTapped: function(eventPoint) {
            if (viewport.contains(viewport.mapFromItem(card, eventPoint.position)))
                return
            card.selectionRangeRequested(card.stableId)
        }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: function(eventPoint) {
            card.contextMenuRequested(card.stableId,eventPoint.position,card)
        }
    }
    Accessible.name: typeName + " " + (caption || entry.previewText)
    Accessible.role: Accessible.ListItem
    Accessible.selected: current || multiSelected
}
