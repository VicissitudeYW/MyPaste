// input: Display-only model roles, shared display time, theme tokens and stable-ID selection intents.
// output: Source-colored cards with high-DPI real app icons, text/type fallbacks, rounded photo covers and display-only metadata.
// pos: Quick presentation only; original MIME remains in the shared C++ session.
// update: Keep qml/README.md and quick/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts
import QtQuick.Window

Rectangle {
    id: card
    objectName: "clipboardCard:" + stableId
    required property var entry
    required property var tokens
    required property string sourceBoardId
    property string textFallbackIconUrl: ""
    property string textFallbackIconAccent: ""
    property bool current: false
    property bool keyboardFocused: false
    property bool multiSelected: false
    property bool selectionEnabled: true
    property bool compact: false
    readonly property bool lightReferenceLayout: !compact && tokens.lightReferenceLayout
    readonly property color cardBaseColor: lightReferenceLayout ? tokens.mainPanelCard : tokens.card
    readonly property color previewWellColor: lightReferenceLayout ? tokens.mainPanelPreviewWell : tokens.previewWell
    property bool reorderEnabled: false
    property bool nativeDragEnabled: false
    property string sourceBoardTitle: ""
    property real displayTimeMs: Date.now()
    readonly property bool shortCard: height < 176
    readonly property bool referenceTextLayout: lightReferenceLayout && !shortCard
    readonly property bool regularTextLayout: !compact && tokens.regularPresentationLayout && !shortCard
    readonly property bool compactTextLayout: compact && tokens.compactPresentationLayout && !shortCard
    readonly property bool polishedTextLayout: regularTextLayout || compactTextLayout
    readonly property bool polishedLinkLayout: lightReferenceLayout || polishedTextLayout
    readonly property int textPixelSize: shortCard && !lightReferenceLayout ? tokens.cardBodySize : tokens.cardTextSize
    readonly property int linkTitlePixelSize: shortCard && !lightReferenceLayout ? tokens.cardTitleSize : tokens.cardLinkTitleSize
    readonly property string contentFontFamily: regularTextLayout ? tokens.cardContentFontFamily : tokens.uiFontFamily
    readonly property string stableId: entry.itemId
    readonly property int kind: entry.contentType
    readonly property bool supportsMultiSelect: kind === tokens.contentTypeText || kind === tokens.contentTypeLink
        || kind === tokens.contentTypeRichText || kind === tokens.contentTypeFile
    readonly property bool textContent: kind === tokens.contentTypeText || kind === tokens.contentTypeRichText
    readonly property int characterCount: typeof entry.characterCount === "number" && isFinite(entry.characterCount)
        ? Math.max(0, Math.floor(entry.characterCount)) : -1
    readonly property bool photo: kind === tokens.contentTypeImage
    readonly property bool link: kind === tokens.contentTypeLink
    readonly property bool file: kind === tokens.contentTypeFile || kind === tokens.contentTypeOffice
    readonly property bool swatch: kind === tokens.contentTypeColor
    readonly property bool hasImage: entry.imageUrl.length > 0
    readonly property bool imageAvailable: hasImage && previewImage.status === Image.Ready
    readonly property bool photoReady: photo && imageAvailable
    readonly property bool coverPhoto: photo && lightReferenceLayout && !shortCard
    readonly property bool coverPainted: coverPhoto && coverLoader.item !== null && coverLoader.item.hasPicture
    readonly property bool imageLoading: entry.previewState === 2 || (hasImage && previewImage.status === Image.Loading)
    readonly property string caption: entry["alias"] || entry.title || (link ? entry.previewText : "")
    readonly property color swatchColor: entry.itemColor
    readonly property string normalizedSourceApp: String(entry.sourceApp || "").trim().toLowerCase()
    readonly property string appIconAccent: String(entry.iconAccentColor || "")
    readonly property string displayAppIconAccent: sourceAppIcon.status === Image.Ready ? appIconAccent
        : textContent && fallbackIcon.hasAppIcon ? textFallbackIconAccent : ""
    readonly property bool iconTintedHeader: coloredHeader && !tokens.highContrast && !swatch
        && /^#[0-9a-f]{6}$/i.test(displayAppIconAccent)
    readonly property bool wechatSource: !swatch && (normalizedSourceApp === "微信"
        || normalizedSourceApp === "wechat" || normalizedSourceApp === "weixin")
    function linear(c) { return c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4) }
    readonly property color displaySwatch: Qt.rgba(
        swatchColor.r * swatchColor.a + cardBaseColor.r * (1 - swatchColor.a),
        swatchColor.g * swatchColor.a + cardBaseColor.g * (1 - swatchColor.a),
        swatchColor.b * swatchColor.a + cardBaseColor.b * (1 - swatchColor.a), 1)
    readonly property real swatchLuminance: 0.2126 * linear(displaySwatch.r) + 0.7152 * linear(displaySwatch.g) + 0.0722 * linear(displaySwatch.b)
    readonly property color foreground: swatch ? (swatchLuminance > 0.179 ? "#000000" : "#ffffff")
        : compact && wechatSource ? tokens.wechatInk : tokens.ink
    readonly property color secondary: swatch ? foreground
        : compact && wechatSource ? tokens.wechatMuted : tokens.muted
    readonly property bool coloredHeader: !compact
    readonly property bool linkMediaReady: link && imageAvailable
    readonly property int contentInset: shortCard ? 6 : 14
    readonly property int textTopInset: regularTextLayout && textContent && !imageAvailable
        && caption.length === 0 ? contentInset - 3 : contentInset
    readonly property int photoInset: 0
    // Fitted previews keep their safe band until the rounded cover is painted.
    readonly property int photoTopInset: compact ? radius : 0
    readonly property int photoBottomInset: coverPainted ? 0 : radius
    readonly property real fileMediaHeight: Math.max(0, viewport.height - fileDetails.implicitHeight
        - content.spacing - (contentCaption.visible ? contentCaption.implicitHeight + content.spacing : 0))
    readonly property real headerHeight: coloredHeader
        ? Math.min(tokens.cardHeaderHeight, Math.max(34, height / 3)) : Math.max(22, tokens.cardTypeSize + 4)
    readonly property string sourceDescription: sourceBoardTitle.length > 0
        ? sourceBoardTitle + (entry.sourceApp ? " · " + entry.sourceApp : "")
        : String(entry.sourceApp || "")
    readonly property color headerColor: iconTintedHeader
        ? Qt.color(displayAppIconAccent) : sourceHeaderColor()
    readonly property real headerLuminance: 0.2126 * linear(headerColor.r)
        + 0.7152 * linear(headerColor.g) + 0.0722 * linear(headerColor.b)
    readonly property color headerForeground: coloredHeader
        ? tokens.highContrast ? tokens.highlightedText : swatch ? foreground
            : iconTintedHeader ? headerLuminance > 0.179 ? "#000000" : "#ffffff" : "#ffffff"
        : photoReady ? tokens.highContrast ? tokens.ink : "#ffffff" : foreground
    readonly property color headerSecondary: coloredHeader || (compact && photoReady)
        ? tokens.highContrast ? headerForeground
            : iconTintedHeader ? headerForeground
            : headerForeground.r > 0.5 ? "#c7ffffff" : "#c7000000"
        : secondary
    readonly property string fileExtension: {
        const suffix = String(entry.displayDetail || "").match(/\.([a-z0-9]{1,8})$/i)
        return suffix ? suffix[1].toUpperCase() : ""
    }
    readonly property color fileBadgeColor: fileExtension === "PDF" ? "#d9524c"
        : /^(DOCX?|RTF|ODT)$/.test(fileExtension) ? "#397ccc"
        : /^(XLSX?|CSV|ODS)$/.test(fileExtension) ? "#2c9564"
        : /^(PPTX?|ODP)$/.test(fileExtension) ? "#d6753b" : "#6d7480"
    function sourceHeaderColor() {
        if (tokens.highContrast) return tokens.accent
        if (swatch) return displaySwatch
        if (wechatSource || /weixin|wechat|微信/.test(normalizedSourceApp)) return "#2ac557"
        if (/onenote/.test(normalizedSourceApp)) return "#9561bf"
        if (/notes|notepad|便笺|备忘录|记事本/.test(normalizedSourceApp)) return "#f2b600"
        if (/photos|照片|相片/.test(normalizedSourceApp)) return lightReferenceLayout ? "#ff383c" : "#ff3c49"
        if (/books|kindle|图书/.test(normalizedSourceApp)) return lightReferenceLayout ? "#ff8d28" : "#ff9124"
        if (/maps|地图/.test(normalizedSourceApp)) return lightReferenceLayout ? "#34c759" : "#2bc45b"
        if (/excel/.test(normalizedSourceApp)) return "#299864"
        if (/powerpoint|powerpnt/.test(normalizedSourceApp)) return "#ed7848"
        if (lightReferenceLayout && /safari/.test(normalizedSourceApp)) return "#0088ff"
        if (/safari|chrome|edge|firefox|word|code|explorer|finder/.test(normalizedSourceApp)) return "#078bfa"
        if (photo) return "#ff3c49"
        if (link) return "#078bfa"
        if (file) return "#728ba0"
        return kind === tokens.contentTypeRichText ? "#9561bf" : "#f2b600"
    }
    signal chosen()
    signal selectionToggleRequested(string itemId)
    signal selectionRangeRequested(string itemId)
    signal activated()
    signal reorderRequested(string itemId, string targetItemId, bool before)
    signal externalDragRequested(string boardId, string itemId)
    signal contextMenuRequested(string itemId, point position, var sourceItem)
    radius: tokens.cardRadius
    // Content clipping is owned by cardSurface so the light reference
    // selection stroke can extend outside the card bounds.
    clip: false
    color: swatch ? displaySwatch : photoReady ? previewWellColor
        : compact && wechatSource ? tokens.wechatCard
        : compact && kind === tokens.contentTypeText ? tokens.note
        : compact && kind === tokens.contentTypeRichText ? tokens.richNote : cardBaseColor
    readonly property bool motionEnabled: tokens.motionEnabled
    readonly property bool outerSelectionEnabled: lightReferenceLayout && (current || multiSelected)
    readonly property real selectionBorderWidth: current ? 3 : multiSelected ? 2 : 1
    readonly property color selectionBorderColor: current || multiSelected ? tokens.accent
        : lightReferenceLayout ? tokens.mainPanelCardBorder : tokens.cardBorder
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
    Loader {
        anchors.fill: parent
        z: -1
        active: card.lightReferenceLayout && !tokens.highContrast
            && GraphicsInfo.api !== GraphicsInfo.Software
        sourceComponent: RectangularShadow {
            radius: card.radius
            blur: 8
            offset: Qt.vector2d(0, 2)
            color: "#24000000"
        }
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
    readonly property string typeName: tokens.contentTypeName(kind)

    Item {
        id: cardSurface
        objectName: "cardSurface"
        anchors.fill: parent
        clip: true
    }

    Rectangle {
        objectName: "cardHeaderFill"
        parent: cardSurface
        visible: card.coloredHeader
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: card.headerHeight
        radius: card.radius
        color: card.headerColor
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: Math.min(parent.radius, parent.height / 2)
            color: parent.color
        }
    }

    ColumnLayout {
        id: cardLayout
        parent: cardSurface
        anchors.fill: parent
        anchors.leftMargin: card.photoReady ? card.photoInset
            : card.linkMediaReady ? card.compact ? 6 : 0 : card.contentInset
        anchors.rightMargin: anchors.leftMargin
        anchors.topMargin: card.coloredHeader
            ? card.headerHeight + (card.photoReady ? card.photoTopInset : card.linkMediaReady ? 0 : card.textTopInset)
            : card.photoReady ? (tokens.highContrast ? cardHeader.y + card.headerHeight : 0) + card.photoTopInset
                : card.linkMediaReady ? tokens.highContrast ? cardHeader.y + card.headerHeight + 6 : 6
                : card.headerHeight + card.contentInset + (card.shortCard ? 0 : 6)
        anchors.bottomMargin: card.photoReady ? card.photoBottomInset : card.linkMediaReady ? 0 : card.contentInset
        spacing: card.shortCard ? 2 : tokens.cardSectionGap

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
                z: 2
                policy: ScrollBar.AsNeeded
                motionEnabled: card.tokens.motionEnabled
            }
            ColumnLayout {
                id: content
                width: viewport.width
                height: card.file || card.swatch || (card.photo && !card.imageAvailable)
                    ? Math.max(implicitHeight, viewport.height) : implicitHeight
                spacing: card.linkMediaReady ? 0 : card.shortCard ? 6 : tokens.cardContentGap
                Image {
                    id: previewImage
                    readonly property real naturalHeight: implicitWidth > 0 ? width * implicitHeight / implicitWidth : 0
                    objectName: "cardImage"
                    source: entry.imageUrl
                    visible: card.imageAvailable
                    opacity: card.coverPainted ? 0 : 1
                    asynchronous: true
                    cache: false
                    fillMode: Image.PreserveAspectFit
                    sourceSize: Qt.size(480, 400)
                    clip: true
                    Layout.fillWidth: true
                    Layout.preferredHeight: card.file ? card.fileMediaHeight : card.linkMediaReady
                        ? Math.max(64, viewport.height - linkDetails.implicitHeight)
                        : card.coverPhoto ? viewport.height : card.photo ? Math.max(viewport.height, naturalHeight) : naturalHeight
                    Layout.minimumHeight: visible ? Layout.preferredHeight : 0
                    Layout.maximumHeight: visible ? Layout.preferredHeight : Number.POSITIVE_INFINITY
                    Accessible.name: card.caption || card.typeName
                    Label {
                        parent: card.coverPhoto ? photoCover : previewImage
                        visible: card.photoReady && card.caption.length > 0
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 10
                        anchors.bottomMargin: card.coverPhoto && dimensionBadge.visible ? dimensionBadge.height + 12 : 10
                        text: card.caption
                        textFormat: Text.PlainText
                        color: tokens.highContrast ? tokens.ink : "#ffffff"
                        style: tokens.highContrast ? Text.Normal : Text.Outline
                        styleColor: "#70000000"
                        font.pixelSize: card.textPixelSize
                        font.weight: Font.DemiBold
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        background: Rectangle {
                            visible: tokens.highContrast
                            color: card.cardBaseColor
                        }
                    }
                }
                Item {
                    visible: card.photo && !card.imageAvailable
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 88
                    Rectangle {
                        objectName: "previewWell"
                        anchors.fill: parent
                        radius: 10
                        color: card.previewWellColor
                    }
                    PanelIcon {
                        anchors.centerIn: parent
                        name: "image"
                        size: 36
                        color: tokens.muted
                    }
                    Label {
                        objectName: "previewMessage"
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 8
                        width: Math.max(0, parent.width - 16)
                        text: card.imageLoading ? qsTr("正在载入预览") : qsTr("预览暂不可用")
                        textFormat: Text.PlainText
                        color: tokens.muted
                        font.pixelSize: tokens.smallSize
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                    }
                }
                Item {
                    visible: card.file && !card.imageAvailable
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    Layout.preferredHeight: card.fileMediaHeight
                    Layout.maximumHeight: card.fileMediaHeight
                    PanelIcon {
                        id: fileIcon
                        anchors.centerIn: parent
                        name: "file"
                        size: Math.max(0, Math.min(card.shortCard ? 56 : 88, parent.width, parent.height))
                        color: tokens.muted
                    }
                    Rectangle {
                        visible: card.fileExtension.length > 0 && fileIcon.size >= 36
                        anchors.right: fileIcon.right
                        anchors.bottom: fileIcon.bottom
                        anchors.rightMargin: -2
                        anchors.bottomMargin: 6
                        width: Math.max(30, extensionLabel.implicitWidth + 10)
                        height: extensionLabel.implicitHeight + 6
                        radius: 3
                        color: tokens.highContrast ? tokens.accent : card.fileBadgeColor
                        Label {
                            id: extensionLabel
                            anchors.centerIn: parent
                            text: card.fileExtension
                            textFormat: Text.PlainText
                            color: tokens.highContrast ? tokens.highlightedText : "#ffffff"
                            font.pixelSize: card.shortCard ? 10 : 12
                            font.weight: Font.DemiBold
                        }
                    }
                }
                ColumnLayout {
                    id: linkDetails
                    visible: card.link
                    Layout.fillWidth: true
                    spacing: card.polishedLinkLayout ? 0 : 4
                    Item {
                        visible: card.linkMediaReady
                        Layout.preferredHeight: card.shortCard ? 6 : card.polishedLinkLayout ? 10 : 12
                    }
                    Label {
                        visible: card.caption.length > 0
                        text: card.caption
                        textFormat: Text.PlainText
                        color: card.foreground
                        font.pixelSize: card.linkTitlePixelSize
                        font.family: card.contentFontFamily
                        font.weight: card.polishedLinkLayout ? Font.DemiBold : Font.Bold
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Layout.leftMargin: card.linkMediaReady ? card.contentInset : 0
                        Layout.rightMargin: Layout.leftMargin
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.leftMargin: card.linkMediaReady ? card.contentInset : 0
                        Layout.rightMargin: Layout.leftMargin
                        spacing: 6
                        Image {
                            id: linkFavicon
                            source: entry.faviconUrl || ""
                            sourceSize: Qt.size(24, 24)
                            fillMode: Image.PreserveAspectFit
                            visible: !card.linkMediaReady && status === Image.Ready
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24
                        }
                        PanelIcon {
                            visible: !card.linkMediaReady && linkFavicon.status !== Image.Ready
                            name: "link"
                            size: 22
                            color: card.secondary
                        }
                        Label {
                            text: entry.displayDetail || ""
                            textFormat: Text.PlainText
                            color: card.secondary
                            font.pixelSize: tokens.cardTimeSize
                            font.family: card.contentFontFamily
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                        }
                    }
                    Item {
                        visible: card.linkMediaReady
                        Layout.preferredHeight: card.shortCard ? 6 : card.polishedLinkLayout ? 10 : 12
                    }
                }
                Label {
                    id: contentCaption
                    visible: card.caption.length > 0 && !card.swatch && !card.photoReady && !card.link
                        && (!card.file || String(entry["alias"] || "").length > 0)
                    text: card.caption
                    textFormat: Text.PlainText
                    color: card.foreground
                    font.pixelSize: card.file ? card.textPixelSize : tokens.cardTitleSize
                    font.weight: Font.Bold
                    horizontalAlignment: card.file ? Text.AlignHCenter : Text.AlignLeft
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                GridLayout {
                    id: fileDetails
                    objectName: "cardFileDetails"
                    visible: card.file
                    Layout.fillWidth: true
                    columns: card.shortCard ? 2 : 1
                    rowSpacing: 6
                    columnSpacing: 6
                    Label {
                        objectName: "cardFileName"
                        text: entry.displayDetail || entry.previewText || qsTr("文件")
                        textFormat: Text.PlainText
                        color: card.foreground
                        font.pixelSize: tokens.cardFileLabelSize
                        horizontalAlignment: card.shortCard ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: card.shortCard ? 1 : 2
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                    }
                    Label {
                        objectName: "cardFileCount"
                        visible: card.file && entry.fileCount > 1
                        text: qsTr("%1 个文件").arg(entry.fileCount)
                        textFormat: Text.PlainText
                        color: card.secondary
                        font.pixelSize: tokens.cardTimeSize
                        horizontalAlignment: card.shortCard ? Text.AlignRight : Text.AlignHCenter
                        elide: Text.ElideRight
                        Layout.fillWidth: !card.shortCard
                        Layout.minimumWidth: implicitWidth
                    }
                }
                Label {
                    id: bodyText
                    objectName: "cardText"
                    visible: !card.file && !card.link && !card.photo && !card.swatch && !card.imageAvailable
                    text: entry.previewText
                    textFormat: Text.PlainText
                    color: card.foreground
                    font.pixelSize: card.textPixelSize
                    font.family: card.contentFontFamily
                    lineHeightMode: card.polishedTextLayout ? Text.FixedHeight : Text.ProportionalHeight
                    lineHeight: card.polishedTextLayout
                        ? card.compactTextLayout ? tokens.compactTextLineHeight : tokens.cardTextLineHeight
                        : tokens.bodyLineHeight
                    onLineLaidOut: function(line) {
                        // Adjust only the empty line box, never the display text or payload.
                        if (card.polishedTextLayout && line.implicitWidth < 0.1)
                            line.height *= 0.5
                    }
                    wrapMode: Text.Wrap
                    maximumLineCount: card.shortCard ? 3 : card.polishedTextLayout ? 9 : 6
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Layout.minimumHeight: implicitHeight
                }
                Item {
                    visible: card.swatch
                    Layout.fillHeight: true
                    Layout.minimumHeight: 52
                }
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
                enabled: card.selectionEnabled
                acceptedButtons: Qt.LeftButton
                acceptedModifiers: Qt.NoModifier
                onTapped: if (tapCount === 1) card.chosen()
                onDoubleTapped: card.activated()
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

        Label {
            objectName: "cardCharacterCount"
            visible: card.textContent && card.characterCount >= 0
            text: qsTr("%1 个字符").arg(card.characterCount)
            textFormat: Text.PlainText
            color: card.secondary
            font.pixelSize: tokens.cardTimeSize
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
            Layout.minimumHeight: implicitHeight
        }
        Rectangle {
            objectName: "cardMetadataDivider"
            visible: false
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: card.secondary
        }
        RowLayout {
            objectName: "cardMetadata"
            visible: card.sourceBoardTitle.length > 0
            Layout.fillWidth: true
            Layout.leftMargin: card.linkMediaReady ? card.contentInset : 0
            Layout.rightMargin: Layout.leftMargin
            Layout.bottomMargin: card.linkMediaReady ? card.contentInset : 0
            spacing: 6
            Label {
                objectName: "cardSourceApp"
                text: card.sourceDescription
                textFormat: Text.PlainText
                color: card.secondary
                font.pixelSize: tokens.smallSize
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }
    Rectangle {
        objectName: "cardTextOverflowFade"
        // Explicit visual parent bypasses Flickable's scrolling contentItem default.
        parent: viewport
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Math.min(32, viewport.height)
        z: 1
        enabled: false
        visible: card.polishedTextLayout && card.textContent && bodyText.visible
            && bodyText.text.length > 0 && !card.imageAvailable && viewport.height > 0
            && viewport.contentHeight > viewport.height + 0.5 && !viewport.atYEnd
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.rgba(card.color.r, card.color.g, card.color.b, 0) }
            GradientStop { position: 1; color: card.color }
        }
    }
    Item {
        id: photoCover
        objectName: "photoCover"
        parent: cardSurface
        anchors.fill: parent
        anchors.topMargin: card.headerHeight
        visible: card.coverPhoto && card.photoReady
        Loader {
            id: coverLoader
            anchors.fill: parent
            active: photoCover.visible
            z: -1
            sourceComponent: Canvas {
                id: photoCanvas
                antialiasing: true
                property url picture
                property bool hasPicture: false
                function useThumbnail() {
                    if (String(picture) === String(previewImage.source)) return
                    hasPicture = false
                    if (String(picture)) unloadImage(picture)
                    picture = previewImage.source
                    if (String(picture)) loadImage(picture)
                }
                Component.onCompleted: useThumbnail()
                onImageLoaded: requestPaint()
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
                Connections {
                    target: previewImage
                    function onStatusChanged() { photoCanvas.requestPaint() }
                    function onSourceChanged() { photoCanvas.useThumbnail() }
                }
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    const w = previewImage.implicitWidth, h = previewImage.implicitHeight
                    if (!card.photoReady || !isImageLoaded(picture) || w <= 0 || h <= 0 || width <= 0 || height <= 0) return
                    const scale = Math.max(width / w, height / h)
                    const r = Math.min(card.radius, width / 2, height)
                    ctx.save()
                    ctx.beginPath()
                    ctx.moveTo(0, 0)
                    ctx.lineTo(width, 0)
                    ctx.lineTo(width, height - r)
                    ctx.arc(width - r, height - r, r, 0, Math.PI / 2)
                    ctx.lineTo(r, height)
                    ctx.arc(r, height - r, r, Math.PI / 2, Math.PI)
                    ctx.closePath()
                    ctx.clip()
                    ctx.drawImage(picture, (width - w * scale) / 2, (height - h * scale) / 2, w * scale, h * scale)
                    ctx.restore()
                    hasPicture = true
                }
            }
        }
        Label {
            id: dimensionBadge
            objectName: "photoDimensions"
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 8
            text: photoCover.visible ? (entry.displayDetail || "") : ""
            textFormat: Text.PlainText
            visible: text.length > 0
            color: "white"
            font.pixelSize: tokens.smallSize
            leftPadding: 8
            rightPadding: 8
            topPadding: 2
            bottomPadding: 2
            background: Rectangle { radius: height / 2; color: "#99000000" }
        }
    }
    Rectangle {
        objectName: "photoHeaderBacking"
        parent: cardSurface
        visible: card.compact && (card.photoReady || card.linkMediaReady)
        x: card.photoReady ? card.photoInset : 6
        y: x
        width: Math.max(0, card.width - x * 2)
        height: tokens.highContrast ? Math.max(0, cardHeader.y + cardHeader.height - y)
            : Math.min(72, Math.max(card.headerHeight + 18, viewport.height * 0.42))
        radius: Math.max(0, card.radius - x)
        gradient: Gradient {
            GradientStop {
                position: 0
                color: tokens.highContrast ? card.cardBaseColor : card.photoReady ? "#a6000000"
                    : Qt.rgba(card.cardBaseColor.r, card.cardBaseColor.g, card.cardBaseColor.b, 0.94)
            }
            GradientStop {
                position: 0.55
                color: tokens.highContrast ? card.cardBaseColor : card.photoReady ? "#99000000"
                    : Qt.rgba(card.cardBaseColor.r, card.cardBaseColor.g, card.cardBaseColor.b, 0.8)
            }
            GradientStop {
                position: 1
                color: tokens.highContrast ? card.cardBaseColor : card.photoReady ? "#00000000"
                    : Qt.rgba(card.cardBaseColor.r, card.cardBaseColor.g, card.cardBaseColor.b, 0)
            }
        }
        z: 1
    }
    RowLayout {
        id: cardHeader
        objectName: "cardDragHandle"
        parent: cardSurface
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: card.contentInset
        anchors.rightMargin: card.coloredHeader ? 0 : card.contentInset
        anchors.topMargin: card.coloredHeader ? 0 : card.shortCard ? 6 : 10
        height: card.headerHeight
        z: 2
        spacing: 8

        PanelMotion.Hint {
            objectName: "cardSourceTooltip"
            paletteTokens: card.tokens
            requested: headerHover.hovered && !cardDragHandler.active
                && (card.sourceDescription.length > 0 || card.nativeDragEnabled)
            delay: 600
            text: card.sourceDescription + (card.nativeDragEnabled
                ? (card.sourceDescription.length > 0 ? "\n" : "") + qsTr("拖动卡片标题到其他应用") : "")
        }
        HoverHandler {
            id: headerHover
            cursorShape: Qt.OpenHandCursor
        }

        GridLayout {
            objectName: "cardTypeTime"
            columns: card.compact ? 2 : 1
            rowSpacing: 0
            columnSpacing: 8
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.alignment: Qt.AlignVCenter
            Label {
                objectName: "cardType"
                text: card.typeName
                textFormat: Text.PlainText
                color: card.headerForeground
                font.pixelSize: tokens.cardTypeSize
                font.weight: Font.DemiBold
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.maximumWidth: card.compact ? implicitWidth : Number.POSITIVE_INFINITY
                Layout.alignment: card.compact ? Qt.AlignBaseline : Qt.AlignLeft
                elide: Text.ElideRight
            }
            Label {
                objectName: "cardTime"
                text: card.relativeTime(entry.copiedAt)
                textFormat: Text.PlainText
                color: card.headerSecondary
                font.pixelSize: tokens.cardTimeSize
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.alignment: card.compact ? Qt.AlignBaseline : Qt.AlignLeft
            }
        }
        PanelIcon {
            visible: entry.pinned
            name: "pin"
            color: card.headerForeground
            size: 14
            Layout.minimumWidth: 14
            Layout.alignment: Qt.AlignVCenter
        }
        Item {
            id: sourceIconSlot
            readonly property int iconExtent: card.coloredHeader ? Math.round(card.headerHeight) : 22
            readonly property bool integrated: card.lightReferenceLayout && !card.shortCard && !card.swatch
            Layout.preferredWidth: iconExtent
            Layout.minimumWidth: iconExtent
            Layout.maximumWidth: iconExtent
            Layout.preferredHeight: iconExtent
            Layout.minimumHeight: iconExtent
            Layout.maximumHeight: iconExtent
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            Image {
                id: sourceAppIcon
                readonly property int iconExtent: Math.round(width)
                objectName: "cardSourceAppIcon"
                anchors.fill: parent
                // A 6 DIP top/right inset keeps opaque icons inside the rounded corner.
                anchors.topMargin: card.coloredHeader ? 6 : 0
                anchors.rightMargin: card.coloredHeader ? 6 : 0
                anchors.leftMargin: sourceIconSlot.integrated ? 6 : 0
                anchors.bottomMargin: sourceIconSlot.integrated ? 6 : 0
                source: entry.iconUrl || ""
                visible: status === Image.Ready
                sourceSize: Qt.size(Math.ceil(iconExtent * Math.max(1.0, Screen.devicePixelRatio)),
                                    Math.ceil(iconExtent * Math.max(1.0, Screen.devicePixelRatio)))
                fillMode: Image.PreserveAspectFit
                Accessible.name: entry.sourceApp
            }
            Item {
                id: fallbackIcon
                objectName: "cardSourceFallbackIcon"
                visible: sourceAppIcon.status !== Image.Ready
                readonly property bool hasAppIcon: textAppIcon.status === Image.Ready
                readonly property real size: hasAppIcon ? sourceAppIcon.iconExtent
                    : card.coloredHeader ? Math.round(sourceIconSlot.iconExtent * 0.84) : 18
                readonly property color color: card.headerForeground
                width: size; height: size
                anchors.centerIn: hasAppIcon ? sourceAppIcon : sourceIconSlot
                Image {
                    id: textAppIcon
                    objectName: "cardTextFallbackAppIcon"
                    anchors.fill: parent
                    source: card.textContent && (sourceAppIcon.status === Image.Null || sourceAppIcon.status === Image.Error)
                        ? card.textFallbackIconUrl : ""
                    sourceSize: sourceAppIcon.sourceSize
                    fillMode: Image.PreserveAspectFit
                    visible: fallbackIcon.hasAppIcon
                    Accessible.ignored: true
                }
                PanelIcon {
                    objectName: "cardTypeFallbackGlyph"
                    visible: !fallbackIcon.hasAppIcon
                    anchors.fill: parent
                    Accessible.ignored: true
                    name: card.textContent ? (card.kind === tokens.contentTypeRichText ? "richText" : "text")
                        : card.photo ? "image" : card.link ? "link" : card.file ? "file"
                        : card.swatch ? "swatch" : "clipboard"
                    size: fallbackIcon.size
                    color: fallbackIcon.color
                }
            }
        }
    }
    Rectangle {
        objectName: "cardSelectionBorder"
        anchors.fill: parent
        radius: card.radius
        color: "transparent"
        border.width: card.border.width
        border.color: card.border.color
        z: 3
    }
    Rectangle {
        objectName: "cardOuterSelectionBorder"
        visible: card.outerSelectionEnabled
        x: -2
        y: -2
        width: card.width + 4
        height: card.height + 4
        radius: card.radius + 2
        color: "transparent"
        border.width: 2
        border.color: tokens.accent
        z: 4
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
        enabled: card.selectionEnabled
        acceptedButtons: Qt.LeftButton
        acceptedModifiers: Qt.NoModifier
        onTapped: function(eventPoint) {
            if (viewport.contains(viewport.mapFromItem(card, eventPoint.position)))
                return
            if (tapCount === 1) card.chosen()
        }
        onDoubleTapped: function(eventPoint) {
            if (viewport.contains(viewport.mapFromItem(card, eventPoint.position)))
                return
            card.activated()
        }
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
    Accessible.description: sourceDescription
    Accessible.role: Accessible.ListItem
    Accessible.selected: current || multiSelected
}
