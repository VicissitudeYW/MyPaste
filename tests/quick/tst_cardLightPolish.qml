// input: Synthetic display roles, explicit presentation modes and dynamic viewport sizes.
// output: Source contracts for mode restoration, card icon recovery, photo pixels, captions and overflow.
// pos: Hidden offscreen/software Qt Quick Test; no clipboard or production profile access.
import QtQuick
import QtTest
import "../../qml" as Panel

Item {
    id: fixture
    width: 360
    height: 420
    readonly property string prose: "Paste extends system clipboard capacity and stores everything you copy on your Mac, iPhone, and iPad so you can use it whenever you need it again.\n\nAll data is securely stored locally on your devices and in your private iCloud for a real-time sync."
    FontLoader { source: "file:///C:/Windows/Fonts/msyh.ttc" }
    FontLoader { source: "file:///C:/Windows/Fonts/segoeui.ttf" }
    FontLoader { source: "file:///C:/Windows/Fonts/seguisb.ttf" }
    Panel.PanelTokens { id: presentationTokens; regularLayout: true; uiFontFamily: "Microsoft YaHei UI" }
    function roles(text, kind, image, iconAccent) {
        return {itemId: "polish", contentType: kind || 1, imageUrl: image || "", iconUrl: "",
            previewState: 0, title: "", alias: "", previewText: text, characterCount: text.length,
            itemColor: "#000000", sourceApp: "Notes", copiedAt: new Date(0), pinned: false,
            displayDetail: "example.com", fileCount: 0, iconAccentColor: iconAccent || ""}
    }
    Panel.ClipboardCard {
        id: card
        x: 12; y: 12; width: 255; height: 255
        tokens: presentationTokens
        sourceBoardId: "synthetic"
        entry: fixture.roles(fixture.prose)
        displayTimeMs: 180000
    }
    TestCase {
        name: "CardLightPolish"
        when: windowShown
        function viewport() { return findChild(card, "cardContentViewport") }
        function fade() {
            const item = findChild(card, "cardTextOverflowFade")
            verify(item !== null, "Production fixed viewport fade must exist")
            return item
        }
        function init() {
            presentationTokens.regularLayout = true
            if ("compactLayout" in presentationTokens) presentationTokens.compactLayout = false
            presentationTokens.dark = false
            presentationTokens.contrastPalette = ({})
            card.compact = false
            card.width = 255
            card.height = 255
            card.entry = fixture.roles(fixture.prose)
            card.current = false
            card.keyboardFocused = false
            card.textFallbackIconUrl = ""
            card.textFallbackIconAccent = ""
            viewport().contentY = 0
            wait(20)
        }
        function test_sourceIconPrecedenceAndRecovery() {
            const real = findChild(card, "cardSourceAppIcon")
            const substitute = findChild(card, "cardTextFallbackAppIcon")
            const glyph = findChild(card, "cardTypeFallbackGlyph")
            const red = "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr/AAA="
            const blue = "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQoAAP8="
            function setEntry(kind, url) {
                const row = fixture.roles("Example", kind)
                row.sourceApp = "Microsoft Word"; row.iconUrl = url
                card.entry = row
            }
            function bitmap(image, expected) {
                tryCompare(image, "visible", true)
                compare(glyph.visible, false)
                const p = image.mapToItem(card, image.width / 2, image.height / 2)
                tryVerify(() => Qt.colorEqual(grabImage(card).pixel(Math.floor(p.x), Math.floor(p.y)), expected))
                compare(card.sourceDescription, "Microsoft Word")
            }
            function drawnGlyph(expected) {
                tryCompare(glyph, "visible", true)
                compare(glyph.name, expected)
                verify(!real.visible && !substitute.visible)
                const p = glyph.mapToItem(card, 0, 0)
                tryVerify(function() {
                    const frame = grabImage(card)
                    let ink = 0
                    for (let y = Math.ceil(p.y); y < p.y + glyph.height - 1; ++y)
                        for (let x = Math.ceil(p.x); x < p.x + glyph.width - 1; ++x)
                            if (Qt.colorEqual(frame.pixel(x, y), glyph.color)) ++ink
                    return ink >= 8
                })
            }
            card.textFallbackIconUrl = blue
            setEntry(4, red); bitmap(real, "#ff0000")
            setEntry(4, ""); bitmap(substitute, "#0000ff")
            setEntry(4, undefined); bitmap(substitute, "#0000ff")
            setEntry(1, ""); bitmap(substitute, "#0000ff")
            ignoreWarning(/.*Cannot open:.*p03t-absent-source.png.*/)
            setEntry(4, "qrc:/p03t-absent-source.png"); bitmap(substitute, "#0000ff")
            ignoreWarning(/.*Cannot open:.*p03t-absent-substitute.png.*/)
            card.textFallbackIconUrl = "qrc:/p03t-absent-substitute.png"; drawnGlyph("richText")
            card.textFallbackIconUrl = ""
            setEntry(1, ""); drawnGlyph("text")
            setEntry(4, red); bitmap(real, "#ff0000")
            card.textFallbackIconUrl = blue
            for (const [kind, name] of [[2,"link"],[3,"image"],[5,"file"],[6,"swatch"],[7,"file"]]) {
                setEntry(kind, ""); drawnGlyph(name)
            }
            // Hold the real Image in its loading state for this event turn.
            // The local file completes asynchronously, without network or timers.
            real.cache = false; real.asynchronous = true
            try {
                setEntry(4, Qt.resolvedUrl("fixtures/p03q-coast.png").toString())
                compare(real.status, Image.Loading)
                verify(!real.visible && (glyph.visible || substitute.visible))
                tryCompare(real, "status", Image.Ready)
                verify(real.visible && !glyph.visible && !substitute.visible)
            } finally {
                real.asynchronous = false; real.cache = true
            }
        }
        function test_iconAccentInfluencesHeaderAndPreservesContrastGates() {
            const base = Qt.color("#f2b600")
            const accent = Qt.color("#2563eb")
            const luminance = color => 0.2126 * card.linear(color.r)
                + 0.7152 * card.linear(color.g) + 0.0722 * card.linear(color.b)
            const contrast = (a, b) => {
                const l1 = luminance(a), l2 = luminance(b)
                return (Math.max(l1, l2) + 0.05) / (Math.min(l1, l2) + 0.05)
            }
            const closeColor = (a, b) => Math.abs(a.r - b.r) < 0.005
                && Math.abs(a.g - b.g) < 0.005 && Math.abs(a.b - b.b) < 0.005
            const iconUrl = Qt.resolvedUrl("fixtures/p03y-transparent-app-icon.svg").toString()
            function showSource(row) {
                row.iconUrl = iconUrl
                card.entry = row
                tryCompare(findChild(card, "cardSourceAppIcon"), "status", Image.Ready)
            }
            showSource(fixture.roles("Icon-colored source", 1, "", "#2563eb"))
            verify(card.iconTintedHeader)
            verify(closeColor(card.headerColor, accent))
            verify(contrast(card.headerForeground, card.headerColor) >= 4.5)
            verify(contrast(card.headerSecondary, card.headerColor) >= 4.5)

            const darkAccent = Qt.color("#1a0022")
            const darkEntry = fixture.roles("Dark accent source", 5, "", "#1a0022")
            darkEntry.sourceApp = "OneNote"
            showSource(darkEntry)
            verify(card.iconTintedHeader)
            verify(closeColor(card.headerColor, darkAccent))
            verify(luminance(card.headerColor) <= 0.179)
            compare(card.headerForeground, "#ffffff")
            compare(card.headerSecondary, "#ffffff")
            verify(contrast(card.headerForeground, card.headerColor) >= 4.5)

            card.entry = fixture.roles("No source icon")
            verify(!card.iconTintedHeader)
            compare(card.headerColor, base)

            showSource(fixture.roles("Invalid color role", 1, "", "nonsense"))
            verify(!card.iconTintedHeader)
            compare(card.headerColor, base)

            card.textFallbackIconUrl = iconUrl
            card.textFallbackIconAccent = "#2563eb"
            card.entry = fixture.roles("Fallback uses its own color", 1, "", "#ff0000")
            tryCompare(findChild(card, "cardTextFallbackAppIcon"), "status", Image.Ready)
            verify(closeColor(card.headerColor, accent))

            const grayscaleEntry = fixture.roles("Achromatic source")
            grayscaleEntry.iconUrl = "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr///8="
            card.entry = grayscaleEntry
            tryCompare(findChild(card, "cardSourceAppIcon"), "status", Image.Ready)
            verify(!card.iconTintedHeader)
            compare(card.headerColor, base)
            card.textFallbackIconUrl = ""
            card.textFallbackIconAccent = ""

            const colorEntry = fixture.roles("Color content", 6, "", "#2563eb")
            colorEntry.itemColor = "#d7edbf"
            card.entry = colorEntry
            verify(!card.iconTintedHeader)
            verify(Qt.colorEqual(card.headerColor, Qt.color("#d7edbf")))

            presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff",
                highlight:"#ff00ff", highlightedText:"#00ffff"})
            showSource(fixture.roles("High contrast", 1, "", "#2563eb"))
            verify(!card.iconTintedHeader)
            compare(card.headerColor, presentationTokens.accent)
            compare(card.headerForeground, presentationTokens.highlightedText)
            presentationTokens.contrastPalette = ({})

            showSource(fixture.roles("Compact fallback", 1, "", "#2563eb"))
            card.compact = true
            verify(!card.iconTintedHeader)
            compare(card.headerColor, base)
        }
        function test_transparentAppIconShowsHeaderThroughItsEmptyPixels() {
            const accent = Qt.color("#2563eb")
            const entry = fixture.roles("Transparent source icon", 1, "", "#2563eb")
            entry.iconUrl = Qt.resolvedUrl("fixtures/p03y-transparent-app-icon.svg").toString()
            card.entry = entry
            const image = findChild(card, "cardSourceAppIcon")
            tryCompare(image, "status", Image.Ready)
            function headerThroughCenter(icon) {
                const center = icon.mapToItem(card, icon.width / 2, icon.height / 2)
                tryVerify(function() {
                    return Qt.colorEqual(grabImage(card).pixel(Math.floor(center.x), Math.floor(center.y)), accent)
                })
            }
            headerThroughCenter(image)
            card.textFallbackIconUrl = entry.iconUrl
            card.textFallbackIconAccent = "#2563eb"
            card.entry = fixture.roles("Transparent fallback icon", 1, "", "")
            const substitute = findChild(card, "cardTextFallbackAppIcon")
            tryCompare(substitute, "visible", true)
            headerThroughCenter(substitute)
        }
        function test_horizontalPadding_data() {
            return [{tag:"ordinary-light", regular:true, dark:false, contrast:false, padding:25},
                {tag:"compact-panel", regular:false, dark:false, contrast:false, padding:18},
                {tag:"dark", regular:true, dark:true, contrast:false, padding:25},
                {tag:"high-contrast", regular:true, dark:false, contrast:true, padding:18}]
        }
        function test_horizontalPadding(data) {
            presentationTokens.regularLayout = data.regular; presentationTokens.dark = data.dark
            if (data.contrast) presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            compare(presentationTokens.panelPadding, data.padding)
        }
        function test_originalParagraphsAndRhythm() {
            const text = findChild(card, "cardText")
            compare(text.text, fixture.prose)
            compare(text.textFormat, Text.PlainText)
            compare(text.lineHeightMode, Text.FixedHeight)
            compare(text.lineHeight, 19)
            compare(text.font.pixelSize, 15)
            compare(findChild(card,"cardCharacterCount").text, "248 个字符")
            // Compare actual layout heights with the same text/font/width and no line callback.
            const control = Qt.createQmlObject('import QtQuick; Text {}', fixture)
            control.font = text.font; control.width = text.width
            control.wrapMode = Text.Wrap; control.maximumLineCount = 9; control.elide = Text.ElideRight
            control.lineHeightMode = Text.FixedHeight; control.lineHeight = 19; control.text = fixture.prose
            tryVerify(function() { return control.implicitHeight > text.implicitHeight + 9 })
            verify(Math.abs(control.implicitHeight - text.implicitHeight - 9.5) <= 0.6)
            control.destroy()
        }
        function test_textTopInset_data() {
            return [{tag:"plain-body", inset:11}, {tag:"rich-summary", kind:4, inset:11},
                {tag:"with-alias", alias:"Synthetic caption", inset:14},
                {tag:"rich-with-media", kind:4, image:true, inset:14},
                {tag:"link", kind:2, inset:14}, {tag:"dark", dark:true, inset:11},
                {tag:"high-contrast", contrast:true, inset:14},
                {tag:"compact", compact:true, inset:20}, {tag:"short", height:160, inset:6}]
        }
        function test_textTopInset(data) {
            if (data.height) card.height = data.height
            if (data.compact) {
                card.compact = true
                presentationTokens.regularLayout = false
                if ("compactLayout" in presentationTokens) presentationTokens.compactLayout = true
            }
            if (data.dark) presentationTokens.dark = true
            if (data.contrast) presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            const image = data.image ? "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr/AAA=" : ""
            const entry = fixture.roles(fixture.prose, data.kind || 1, image)
            entry.alias = data.alias || ""
            card.entry = entry
            if (data.image) tryCompare(card, "imageAvailable", true)
            tryVerify(function() {
                return Math.abs(viewport().mapToItem(card, 0, 0).y - card.headerHeight - data.inset) < 0.1
            })
            compare(findChild(card, "cardText").text, fixture.prose)
        }
        function test_fadeFixedAndScrollsThrough() {
            const v = viewport(), f = fade()
            tryVerify(function() { return f.visible })
            compare(f.parent, v); compare(f.enabled, false)
            compare(f.x, 0); compare(f.y + f.height, v.height)
            compare(f.width, v.width)
            const initialY = f.y
            mouseWheel(v, v.width / 2, v.height - 5, 0, -120)
            tryVerify(function() { return v.contentY > 0 })
            compare(f.y, initialY)
            v.contentY = Math.max(0, v.contentHeight - v.height)
            tryCompare(v, "atYEnd", true); tryCompare(f, "visible", false)
            v.contentY = 0
            tryCompare(f, "visible", true)
            card.current = true; card.keyboardFocused = true
            compare(card.border.width, 3)
            compare(f.visible, true)
        }
        function test_dynamicContentAndHeight() {
            const f = fade()
            tryCompare(f, "visible", true)
            card.height = 390
            tryCompare(f, "visible", false)
            card.height = 255
            tryCompare(f, "visible", true)
            card.entry = fixture.roles("Short paragraph.\n\n中文与 English 🙂")
            tryCompare(f, "visible", false)
            compare(findChild(card, "cardText").text, card.entry.previewText)
            card.entry = fixture.roles(fixture.prose)
            tryCompare(f, "visible", true)
        }
        function test_exclusions_data() {
            return [{tag:"short", height:160}, {tag:"compact", compact:true, width:196, height:196, show:true, polished:true},
                {tag:"dark", dark:true, show:true, polished:true}, {tag:"high-contrast", contrast:true},
                {tag:"empty", text:""}, {tag:"link", kind:2}, {tag:"photo", kind:3},
                {tag:"file", kind:5}, {tag:"swatch", kind:6},
                {tag:"rich-with-media", kind:4, image:true}, {tag:"rich-summary", kind:4, show:true}]
        }
        function test_exclusions(data) {
            if (data.width) card.width = data.width
            if (data.height) card.height = data.height
            if (data.compact) {
                card.compact = true
                presentationTokens.regularLayout = false
                if ("compactLayout" in presentationTokens) presentationTokens.compactLayout = true
            }
            if (data.dark) presentationTokens.dark = true
            if (data.contrast) presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            const image = data.image ? "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr/AAA=" : ""
            card.entry = fixture.roles(data.text === undefined ? fixture.prose : data.text, data.kind || 1, image)
            if (data.image) tryCompare(card, "imageAvailable", true)
            tryCompare(fade(), "visible", !!data.show)
            compare(findChild(card,"cardText").text, card.entry.previewText)
            if (data.polished) {
                compare(findChild(card,"cardText").lineHeightMode, Text.FixedHeight)
                compare(findChild(card,"cardText").lineHeight, data.compact ? 20 : 19)
                compare(findChild(card,"cardText").font.pixelSize, data.compact ? 16 : 15)
            } else if (data.height || data.contrast) {
                compare(findChild(card,"cardText").lineHeightMode, Text.ProportionalHeight)
                compare(findChild(card,"cardText").font.family, presentationTokens.uiFontFamily)
            }
        }
        function test_modeTransitionsPreserveFallbacks_data() {
            return [{tag:"regular-light", regular:true, dark:false, compact:false, size:15, line:19},
                {tag:"regular-dark", regular:true, dark:true, compact:false, size:15, line:19},
                {tag:"compact-light", regular:false, dark:false, compact:true, size:16, line:20},
                {tag:"compact-dark", regular:false, dark:true, compact:true, size:16, line:20}]
        }
        function test_modeTransitionsPreserveFallbacks(data) {
            verify("compactLayout" in presentationTokens, "Compact input must differ from compressed regular layout")
            presentationTokens.regularLayout = data.regular
            presentationTokens.compactLayout = data.compact
            presentationTokens.dark = data.dark
            card.compact = data.compact
            card.width = data.compact ? 196 : 255
            card.height = data.compact ? 196 : 255
            const text = findChild(card, "cardText")
            tryCompare(text, "lineHeightMode", Text.FixedHeight)
            compare(text.lineHeight, data.line)
            compare(text.font.pixelSize, data.size)
            compare(text.text, fixture.prose)
            compare(text.maximumLineCount, 9)
            compare(card.outerSelectionEnabled, false)
            const normalFamily = text.font.family
            presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            tryCompare(text, "lineHeightMode", Text.ProportionalHeight)
            compare(text.font.pixelSize, 17)
            compare(text.font.family, presentationTokens.uiFontFamily)
            compare(fade().visible, false)
            compare(card.outerSelectionEnabled, false)
            presentationTokens.contrastPalette = ({})
            tryCompare(text, "lineHeightMode", Text.FixedHeight)
            compare(text.font.pixelSize, data.size)
            compare(text.font.family, normalFamily)
            card.height = 160
            tryCompare(text, "lineHeightMode", Text.ProportionalHeight)
            compare(text.font.pixelSize, data.regular && !data.dark ? 15 : 17)
            compare(text.font.family, presentationTokens.uiFontFamily)
            compare(fade().visible, false)
            // Filter-expanded 320..359 windows have neither regular nor Compact layout.
            card.compact = false
            card.height = 255
            presentationTokens.compactLayout = false
            presentationTokens.regularLayout = false
            tryCompare(text, "lineHeightMode", Text.ProportionalHeight)
            compare(text.font.pixelSize, 17)
            compare(text.font.family, presentationTokens.uiFontFamily)
            compare(presentationTokens.panelPadding, 18)
        }
        function test_photoCoverPaintsCenterAndKeepsCornersClear() {
            // Blue / red / green stripes. A centered cover shows only red;
            // stretching or fitting the thumbnail exposes its side stripes or blank bands.
            const entry = fixture.roles("", 3, "data:image/x-portable-pixmap;base64,UDYKNyAxCjI1NQoAAP8AAP//AAD/AAD/AAAA/wAA/wA=")
            entry.displayDetail = ""
            card.entry = entry
            tryCompare(card, "photoReady", true)
            compare(findChild(card, "photoDimensions").visible, false)
            tryVerify(function() {
                const shot = grabImage(card)
                const red = (x, y) => shot.red(x, y) > 235 && shot.green(x, y) < 20 && shot.blue(x, y) < 20
                return red(15, card.headerHeight + 3) && red(card.width - 15, card.height - 5)
                    && !red(card.width - 1, card.height - 1)
            })
        }
        function test_photoCaptionPreservesShortFallbacks_data() {
            return test_modeTransitionsPreserveFallbacks_data()
        }
        function test_photoCaptionPreservesShortFallbacks(data) {
            presentationTokens.regularLayout = data.regular
            presentationTokens.compactLayout = data.compact
            presentationTokens.dark = data.dark
            card.compact = data.compact
            card.width = data.compact ? 196 : 255
            card.height = 160
            const alias = "Synthetic photo caption"
            const entry = fixture.roles("", 3, "data:image/x-portable-pixmap;base64,UDYKMSAxCjI1NQr/AAA=")
            entry.alias = alias
            card.entry = entry
            tryCompare(card, "photoReady", true)
            const image = findChild(card, "cardImage")
            let caption = null
            for (const child of image.children) {
                if ("text" in child && child.text === alias) caption = child
            }
            verify(caption !== null)
            tryCompare(caption, "visible", true)
            compare(caption.textFormat, Text.PlainText)
            const shortSize = data.regular && !data.dark ? 15 : 17
            compare(caption.font.pixelSize, shortSize)
            presentationTokens.contrastPalette = ({active:true, window:"#000000", windowText:"#ffffff", highlight:"#ffff00", highlightedText:"#000000"})
            tryCompare(caption.font, "pixelSize", 17)
            presentationTokens.contrastPalette = ({})
            tryCompare(caption.font, "pixelSize", shortSize)
            card.height = data.compact ? 196 : 255
            tryCompare(caption.font, "pixelSize", data.size)
            compare(caption.text, alias)
        }
    }
}
