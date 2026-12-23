// input: Preview-scoped image URLs, dimensions, optional OCR words and UTF-16 search matches.
// output: Height-aware image controls, pointer-centered zoom, bounded panning and viewport-sized word highlights.
// pos: Shared Quick image surface, independent of clipboard payload access.
// update: Keep qml/README.md in sync.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: preview
    objectName: "expandedPreviewImageViewer"
    required property var tokens
    property bool previewActive: false
    property bool compact: height < 240
    property string itemKey: ""
    property string thumbnailUrl: ""
    property string originalImageUrl: ""
    property bool imageLoading: false
    property string imageError: ""
    property int imageWidth: 0
    property int imageHeight: 0
    property var words: []
    property var searchMatches: []
    property int activeMatch: -1
    property bool fitToWindow: true
    property real zoomFactor: 1
    property real panX: 0
    property real panY: 0
    readonly property string imageSource: previewActive ? (originalImageUrl || thumbnailUrl) : ""
    // PreserveAspectFit updates implicit size while evaluating display geometry.
    // Read the loaded pixel size so fitScale never feeds back through that geometry.
    readonly property real naturalWidth: imageWidth > 0 ? imageWidth : previewImage.sourceSize.width
    readonly property real naturalHeight: imageHeight > 0 ? imageHeight : previewImage.sourceSize.height
    readonly property real fitScale: naturalWidth > 0 && naturalHeight > 0
        ? Math.max(0.000001, Math.min(1, imageViewport.width / naturalWidth, imageViewport.height / naturalHeight)) : 1
    readonly property real imageScale: fitToWindow ? fitScale : zoomFactor
    readonly property bool imageReady: previewImage.status === Image.Ready
    readonly property bool canPan: previewImage.width > imageViewport.width + 0.5
        || previewImage.height > imageViewport.height + 0.5
    readonly property bool loading: imageLoading || previewImage.status === Image.Loading
    readonly property bool interactionEnabled: imageReady && !loading
    readonly property string errorText: imageError || (previewImage.status === Image.Error
        ? qsTr("图片预览不可用") : "")
    readonly property color overlayAccent: tokens.accent
    clip: true

    function resetView() {
        fitToWindow = true
        zoomFactor = 1
        panX = 0
        panY = 0
    }
    function clampPan() {
        const maximumX = Math.max(0, (naturalWidth * imageScale - imageViewport.width) / 2)
        const maximumY = Math.max(0, (naturalHeight * imageScale - imageViewport.height) / 2)
        panX = Math.max(-maximumX, Math.min(maximumX, panX))
        panY = Math.max(-maximumY, Math.min(maximumY, panY))
    }
    function showOriginalSize() {
        if (!interactionEnabled) return
        fitToWindow = false
        zoomFactor = 1
        panX = 0
        panY = 0
    }
    function zoomAt(factor, pointerX, pointerY) {
        if (!interactionEnabled || factor <= 0) return
        const previousScale = imageScale
        const nextScale = Math.max(Math.min(fitScale, 0.05), Math.min(8, previousScale * factor))
        const ratio = nextScale / previousScale
        const offsetX = pointerX - imageViewport.width / 2
        const offsetY = pointerY - imageViewport.height / 2
        const nextPanX = offsetX - (offsetX - panX) * ratio
        const nextPanY = offsetY - (offsetY - panY) * ratio
        fitToWindow = false
        zoomFactor = nextScale
        panX = nextPanX
        panY = nextPanY
        clampPan()
    }
    function repaintWords() {
        if (wordBoxOverlay) wordBoxOverlay.requestPaint()
    }

    onPreviewActiveChanged: resetView()
    onItemKeyChanged: resetView()
    onImageSourceChanged: resetView()
    onNaturalWidthChanged: clampPan()
    onNaturalHeightChanged: clampPan()
    onWordsChanged: repaintWords()
    onSearchMatchesChanged: repaintWords()
    onActiveMatchChanged: repaintWords()
    onImageScaleChanged: repaintWords()
    onPanXChanged: repaintWords()
    onPanYChanged: repaintWords()
    onImageReadyChanged: repaintWords()
    onOverlayAccentChanged: repaintWords()

    component ImageActionButton: Button {
        id: actionButton
        property bool selected: false
        hoverEnabled: true
        font.family: preview.tokens.uiFontFamily
        font.pixelSize: preview.tokens.smallSize
        contentItem: Text {
            text: actionButton.text
            textFormat: Text.PlainText
            font: actionButton.font
            color: labelTint.value
            PanelMotion.Tint {
                id: labelTint
                motionEnabled: preview.tokens.motionEnabled
                destination: actionButton.selected ? preview.tokens.highlightedText : preview.tokens.ink
            }
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            opacity: actionButton.enabled ? 1 : preview.tokens.disabledOpacity
        }
        background: PanelMotion.Surface {
            paletteTokens: preview.tokens
            pressed: actionButton.down
            radius: height / 2
            fillColor: actionButton.selected ? preview.tokens.accent
                : actionButton.down ? preview.tokens.toolbarPressed
                : actionButton.hovered ? preview.tokens.toolbarHover : preview.tokens.control
            opacity: actionButton.enabled ? 1 : preview.tokens.disabledOpacity
            outlineWidth: actionButton.visualFocus || preview.tokens.highContrast ? 1 : 0
            border.color: preview.tokens.ink
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: preview.compact ? 3 : 6
        Rectangle {
            id: imageViewport
            objectName: "expandedPreviewImageViewport"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            color: preview.tokens.previewWell
            radius: preview.tokens.floatingInnerRadius
            clip: true
            onWidthChanged: preview.clampPan()
            onHeightChanged: preview.clampPan()

            Image {
                id: previewImage
                objectName: "expandedPreviewImage"
                x: (imageViewport.width - width) / 2 + preview.panX
                y: (imageViewport.height - height) / 2 + preview.panY
                width: preview.naturalWidth * preview.imageScale
                height: preview.naturalHeight * preview.imageScale
                source: preview.imageSource
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                cache: false
                Accessible.name: qsTr("图片预览")
            }
            Canvas {
                id: wordBoxOverlay
                objectName: "imageWordBoxOverlay"
                anchors.fill: parent
                canvasSize: Qt.size(width, height)
                visible: preview.previewActive && preview.imageReady
                    && preview.words.length > 0 && preview.searchMatches.length > 0
                onAvailableChanged: if (available) requestPaint()
                onVisibleChanged: if (visible) requestPaint()
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
                onPaint: {
                    const context = getContext("2d")
                    context.reset()
                    context.clearRect(0, 0, width, height)
                    if (!visible) return
                    for (const word of preview.words) {
                        if (!word.polygon || word.polygon.length !== 4) continue
                        let matched = false
                        let active = false
                        for (let index = 0; index < preview.searchMatches.length; ++index) {
                            const hit = preview.searchMatches[index]
                            if (word.start < hit.start + hit.length
                                && hit.start < word.start + word.length) {
                                matched = true
                                if (index === preview.activeMatch) active = true
                            }
                        }
                        if (!matched) continue
                        context.beginPath()
                        for (let pointIndex = 0; pointIndex < word.polygon.length; ++pointIndex) {
                            const point = word.polygon[pointIndex]
                            const x = previewImage.x + point.x * preview.imageScale
                            const y = previewImage.y + point.y * preview.imageScale
                            if (pointIndex === 0) context.moveTo(x, y)
                            else context.lineTo(x, y)
                        }
                        context.closePath()
                        const accent = preview.overlayAccent
                        context.fillStyle = Qt.rgba(accent.r, accent.g, accent.b, active ? 0.34 : 0.12)
                        context.strokeStyle = Qt.rgba(accent.r, accent.g, accent.b, active ? 1 : 0.45)
                        context.lineWidth = active ? 2 : 1
                        context.fill()
                        context.stroke()
                    }
                }
            }
            MouseArea {
                id: imagePointer
                objectName: "expandedPreviewImagePointer"
                anchors.fill: parent
                enabled: preview.previewActive && preview.interactionEnabled
                acceptedButtons: Qt.LeftButton
                hoverEnabled: true
                preventStealing: true
                cursorShape: preview.canPan ? (pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor) : Qt.ArrowCursor
                property real pressX: 0
                property real pressY: 0
                property real initialPanX: 0
                property real initialPanY: 0
                onPressed: function(mouse) {
                    pressX = mouse.x
                    pressY = mouse.y
                    initialPanX = preview.panX
                    initialPanY = preview.panY
                }
                onPositionChanged: function(mouse) {
                    if (!preview.interactionEnabled || !(pressedButtons & Qt.LeftButton)) return
                    preview.panX = initialPanX + mouse.x - pressX
                    preview.panY = initialPanY + mouse.y - pressY
                    preview.clampPan()
                }
                onWheel: function(wheel) {
                    const steps = wheel.pixelDelta.y !== 0 ? wheel.pixelDelta.y / 40 : wheel.angleDelta.y / 120
                    if (steps === 0) {
                        wheel.accepted = false
                        return
                    }
                    preview.zoomAt(Math.pow(1.2, steps), wheel.x, wheel.y)
                    wheel.accepted = true
                }
            }
            Label {
                objectName: "expandedPreviewImageStatus"
                anchors.centerIn: parent
                width: Math.max(0, Math.min(implicitWidth, parent.width - 12))
                visible: preview.previewActive && (preview.loading || preview.errorText.length > 0
                    || preview.imageSource.length === 0)
                text: preview.loading ? qsTr("正在载入原图")
                    : preview.errorText || qsTr("图片预览不可用")
                textFormat: Text.PlainText
                color: preview.errorText.length > 0 && !preview.loading ? preview.tokens.error : preview.tokens.muted
                font.pixelSize: preview.tokens.smallSize
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                padding: 6
                background: Rectangle {
                    color: preview.tokens.floatingSurface
                    radius: 10
                    border.width: 1
                    border.color: preview.tokens.floatingBorder
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: preview.compact ? 26 : 30
            spacing: preview.compact ? 4 : 6
            ImageActionButton {
                objectName: "expandedPreviewFitButton"
                selected: preview.fitToWindow
                Layout.fillWidth: true
                Layout.minimumWidth: 36
                Layout.maximumWidth: 112
                Layout.preferredHeight: preview.compact ? 26 : 30
                text: preview.width < 210 ? qsTr("适应") : qsTr("适应窗口")
                enabled: preview.interactionEnabled
                leftPadding: 6
                rightPadding: 6
                Accessible.name: qsTr("图片适应窗口")
                onClicked: preview.resetView()
            }
            ImageActionButton {
                objectName: "expandedPreviewOriginalSizeButton"
                selected: !preview.fitToWindow && Math.abs(preview.zoomFactor - 1) < 0.0001
                Layout.fillWidth: true
                Layout.minimumWidth: 36
                Layout.maximumWidth: 80
                Layout.preferredHeight: preview.compact ? 26 : 30
                text: "100%"
                enabled: preview.interactionEnabled
                leftPadding: 6
                rightPadding: 6
                Accessible.name: qsTr("图片原始尺寸")
                onClicked: preview.showOriginalSize()
            }
            Label {
                objectName: "expandedPreviewZoomLabel"
                Layout.fillWidth: true
                Layout.minimumWidth: 32
                text: Math.round(preview.imageScale * 100) + "%"
                textFormat: Text.PlainText
                horizontalAlignment: Text.AlignRight
                color: preview.tokens.muted
                font.pixelSize: preview.tokens.smallSize
                elide: Text.ElideRight
                Accessible.name: qsTr("缩放比例 %1").arg(text)
            }
        }
    }
}
