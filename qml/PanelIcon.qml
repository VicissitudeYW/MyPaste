// input: A toolbar/card/menu icon name, color and DIP size.
// output: Scalable toolbar, card-type and menu line icons without a font or image file.
// pos: Quick presentation; contains no commands or clipboard data.
// update: Keep qml/README.md in sync.
import QtQuick

Canvas {
    id: icon
    property string name: "search"
    property color color: "#26262c"
    property real size: 18
    implicitWidth: size
    implicitHeight: size
    onNameChanged: requestPaint()
    onColorChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.clearRect(0, 0, width, height)
        ctx.scale(width / 18, height / 18)
        ctx.strokeStyle = icon.color
        ctx.lineWidth = 1.5
        ctx.lineCap = "round"
        ctx.lineJoin = "round"
        ctx.beginPath()
        if (name === "search") {
            ctx.arc(7.5, 7.5, 5.25, 0, 2 * Math.PI)
            ctx.moveTo(11.4, 11.4); ctx.lineTo(16, 16)
        } else if (name === "filter") {
            ctx.moveTo(2.5, 3.5); ctx.lineTo(15.5, 3.5)
            ctx.lineTo(10.5, 9); ctx.lineTo(10.5, 14.5); ctx.lineTo(7.5, 16)
            ctx.lineTo(7.5, 9); ctx.closePath()
        } else if (name === "history") {
            ctx.arc(9, 9, 6, -2.7, 2.9)
            ctx.moveTo(2.3, 3.3); ctx.lineTo(2.3, 6.8); ctx.lineTo(5.6, 6.8)
            ctx.moveTo(9, 5.5); ctx.lineTo(9, 9); ctx.lineTo(11.4, 10.6)
        } else if (name === "clear") {
            ctx.moveTo(5, 5); ctx.lineTo(13, 13)
            ctx.moveTo(13, 5); ctx.lineTo(5, 13)
        } else if (name === "collapse") {
            ctx.moveTo(4, 7); ctx.lineTo(9, 12); ctx.lineTo(14, 7)
        } else if (name === "text" || name === "richText") {
            ctx.roundedRect(3, 2, 12, 14, 2, 2)
            if (name === "richText") {
                ctx.moveTo(6, 5.5); ctx.lineTo(12, 5.5)
                ctx.moveTo(6, 7); ctx.lineTo(12, 7)
            } else {
                ctx.moveTo(6, 6); ctx.lineTo(12, 6)
            }
            ctx.moveTo(6, 10); ctx.lineTo(12, 10)
            ctx.moveTo(6, 13); ctx.lineTo(10, 13)
        } else if (name === "swatch") {
            ctx.roundedRect(2, 2, 14, 14, 3, 3)
            ctx.moveTo(3.5, 14.5); ctx.lineTo(14.5, 3.5)
        } else if (name === "file") {
            ctx.moveTo(4, 2); ctx.lineTo(10, 2); ctx.lineTo(14, 6); ctx.lineTo(14, 16)
            ctx.lineTo(4, 16); ctx.closePath()
            ctx.moveTo(10, 2); ctx.lineTo(10, 6); ctx.lineTo(14, 6)
            ctx.moveTo(6.5, 10); ctx.lineTo(11.5, 10)
            ctx.moveTo(6.5, 12.5); ctx.lineTo(10, 12.5)
        } else if (name === "image") {
            ctx.roundedRect(2, 3, 14, 12, 2, 2)
            ctx.moveTo(3, 13); ctx.lineTo(7, 9); ctx.lineTo(10, 12); ctx.lineTo(12, 10); ctx.lineTo(16, 14)
            ctx.moveTo(12, 6); ctx.arc(11, 6, 1, 0, 2 * Math.PI)
        } else if (name === "link") {
            ctx.moveTo(7, 11); ctx.lineTo(11, 7)
            ctx.moveTo(6, 8); ctx.bezierCurveTo(1, 10, 4, 17, 8, 13); ctx.lineTo(10, 11)
            ctx.moveTo(8, 7); ctx.lineTo(10, 5); ctx.bezierCurveTo(14, 1, 18, 8, 12, 10)
        } else if (name === "pin") {
            ctx.moveTo(6, 2); ctx.lineTo(12, 2); ctx.lineTo(11, 7); ctx.lineTo(14, 10)
            ctx.lineTo(4, 10); ctx.lineTo(7, 7); ctx.closePath()
            ctx.moveTo(9, 10); ctx.lineTo(9, 16)
        } else if (name === "clipboard") {
            ctx.roundedRect(3, 3, 12, 13, 2, 2)
            ctx.roundedRect(6, 1, 6, 4, 1, 1)
        } else if (name === "edit") {
            ctx.moveTo(3, 15); ctx.lineTo(4, 11); ctx.lineTo(12, 3)
            ctx.lineTo(15, 6); ctx.lineTo(7, 14); ctx.closePath()
            ctx.moveTo(10.5, 4.5); ctx.lineTo(13.5, 7.5)
        } else if (name === "rename") {
            ctx.moveTo(11, 6); ctx.lineTo(3, 6); ctx.lineTo(3, 14); ctx.lineTo(14, 14)
            ctx.lineTo(14, 11)
            ctx.moveTo(10, 2); ctx.lineTo(16, 2)
            ctx.moveTo(13, 2); ctx.lineTo(13, 10)
            ctx.moveTo(10, 10); ctx.lineTo(16, 10)
            ctx.moveTo(6, 10); ctx.lineTo(7, 10)
        } else if (name === "undo") {
            ctx.moveTo(6, 4); ctx.lineTo(2, 8); ctx.lineTo(6, 12)
            ctx.moveTo(2, 8); ctx.lineTo(11, 8)
            ctx.bezierCurveTo(17, 8, 17, 15, 11, 15)
        } else if (name === "preview") {
            ctx.moveTo(1.5, 9)
            ctx.bezierCurveTo(5, 3, 13, 3, 16.5, 9)
            ctx.bezierCurveTo(13, 15, 5, 15, 1.5, 9)
            ctx.closePath()
            ctx.moveTo(11.5, 9); ctx.arc(9, 9, 2.5, 0, 2 * Math.PI)
        } else if (name === "copy") {
            ctx.roundedRect(2, 5, 10, 11, 1.5, 1.5)
            ctx.moveTo(6, 5); ctx.lineTo(6, 2); ctx.lineTo(15, 2)
            ctx.lineTo(15, 12); ctx.lineTo(12, 12)
        } else if (name === "save") {
            ctx.moveTo(3, 2); ctx.lineTo(12, 2); ctx.lineTo(15, 5)
            ctx.lineTo(15, 16); ctx.lineTo(3, 16); ctx.closePath()
            ctx.rect(6, 2, 6, 5)
            ctx.rect(6, 11, 6, 5)
        } else if (name === "stack") {
            ctx.moveTo(2, 6); ctx.lineTo(9, 2); ctx.lineTo(16, 6)
            ctx.lineTo(9, 10); ctx.closePath()
            ctx.moveTo(2, 10); ctx.lineTo(9, 14); ctx.lineTo(16, 10)
            ctx.moveTo(2, 13); ctx.lineTo(9, 17); ctx.lineTo(16, 13)
        } else if (name === "sparkles") {
            ctx.moveTo(10, 2); ctx.lineTo(11.5, 6.5); ctx.lineTo(16, 8)
            ctx.lineTo(11.5, 9.5); ctx.lineTo(10, 14); ctx.lineTo(8.5, 9.5)
            ctx.lineTo(4, 8); ctx.lineTo(8.5, 6.5); ctx.closePath()
            ctx.moveTo(3, 12); ctx.lineTo(3, 16)
            ctx.moveTo(1, 14); ctx.lineTo(5, 14)
        } else if (name === "scanText") {
            ctx.moveTo(2, 6); ctx.lineTo(2, 2); ctx.lineTo(6, 2)
            ctx.moveTo(12, 2); ctx.lineTo(16, 2); ctx.lineTo(16, 6)
            ctx.moveTo(16, 12); ctx.lineTo(16, 16); ctx.lineTo(12, 16)
            ctx.moveTo(6, 16); ctx.lineTo(2, 16); ctx.lineTo(2, 12)
            ctx.moveTo(6, 6); ctx.lineTo(12, 6)
            ctx.moveTo(9, 6); ctx.lineTo(9, 12)
            ctx.moveTo(7, 12); ctx.lineTo(11, 12)
        } else if (name === "rotateRight" || name === "rotateLeft") {
            if (name === "rotateLeft") {
                ctx.translate(18, 0)
                ctx.scale(-1, 1)
            }
            ctx.arc(9, 10, 5.5, -Math.PI / 2, Math.PI)
            ctx.moveTo(9, 1); ctx.lineTo(13, 4.5); ctx.lineTo(9, 8)
        } else if (name === "flipHorizontal" || name === "flipVertical") {
            if (name === "flipVertical") {
                ctx.translate(18, 0)
                ctx.rotate(Math.PI / 2)
            }
            ctx.moveTo(9, 2); ctx.lineTo(9, 16)
            ctx.moveTo(2, 13); ctx.lineTo(6, 5); ctx.lineTo(6, 13); ctx.closePath()
            ctx.moveTo(16, 13); ctx.lineTo(12, 5); ctx.lineTo(12, 13); ctx.closePath()
        }
        ctx.stroke()
    }
}
