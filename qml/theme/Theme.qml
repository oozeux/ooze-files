pragma Singleton

import QtQuick
import Ooze.Files

QtObject {
    readonly property bool dark: App.effectiveDark

    readonly property bool glass: App.glass
    readonly property real glassAlpha: !glass ? 1.0
                                       : (App.glassLevel === "subtle" ? 0.92
                                          : (App.glassLevel === "strong" ? 0.62 : 0.78))
    readonly property real popupAlpha: !glass ? 1.0
                                       : (App.glassLevel === "subtle" ? 1.0
                                          : (App.glassLevel === "strong" ? 0.74 : 0.90))

    function withAlpha(color, alpha) {
        return Qt.rgba(color.r, color.g, color.b, alpha)
    }

    readonly property color bg: withAlpha(Palette.bg, glassAlpha)
    readonly property color surface: withAlpha(Palette.surface, glassAlpha)
    readonly property color surfaceAlt: withAlpha(Palette.surfaceAlt, glassAlpha)
    readonly property color popup: withAlpha(Palette.surface, popupAlpha)
    readonly property color surfaceHover: Palette.surfaceHover
    readonly property color surfaceActive: Palette.surfaceActive
    readonly property color border: Palette.border
    readonly property color fg: Palette.fg
    readonly property color fgMuted: Palette.fgMuted
    readonly property color accent: Palette.accent
    readonly property color danger: Palette.danger

    readonly property color selectionBg: Palette.selectionBg
    readonly property color marqueeFill: Qt.rgba(accent.r, accent.g, accent.b, dark ? 0.20 : 0.14)
    readonly property color marqueeBorder: Qt.rgba(accent.r, accent.g, accent.b, 0.85)

    readonly property int radius: Palette.radius
    readonly property int radiusSmall: Palette.radiusSmall
    readonly property int radiusCard: Math.max(14, Palette.radius + 4)
    readonly property int borderWidth: Palette.borderWidth

    readonly property real scale: App.uiFontScale

    readonly property int pad: Math.round((App.density === "compact" ? 6
                                        : App.density === "comfortable" ? 14
                                        : 10) * scale)
    readonly property int rowHeight: Math.round((App.density === "compact" ? 28
                                               : App.density === "comfortable" ? 40
                                               : 34) * scale)
    readonly property int headerHeight: Math.round((App.density === "compact" ? 48
                                                  : App.density === "comfortable" ? 68
                                                  : 58) * scale)
    readonly property int statusHeight: Math.round((App.density === "compact" ? 40 : 46) * scale)
    readonly property int controlSize: Math.round((App.density === "compact" ? 30
                                                 : App.density === "comfortable" ? 40
                                                 : 36) * scale)
    readonly property int sidebarRowHeight: rowHeight + 6
    readonly property int sidebarIconSize: iconSize + 2
    readonly property int tabHeight: Math.round((App.density === "compact" ? 30
                                               : App.density === "comfortable" ? 38
                                               : 34) * scale)
    readonly property int sidebarWidth: Math.round((App.density === "compact" ? 200 : 228) * scale)
    readonly property int fontSize: Math.max(9, Math.round(App.fontSizeSetting * scale))
    readonly property string fontFamily: App.uiFontFamily

    readonly property color accentSoft: Qt.rgba(accent.r, accent.g, accent.b, dark ? 0.16 : 0.12)
    readonly property color accentGlow: Qt.rgba(accent.r, accent.g, accent.b, dark ? 0.38 : 0.26)
    readonly property color accentHairline: Qt.rgba(accent.r, accent.g, accent.b, dark ? 0.55 : 0.45)
    readonly property color trackColor: Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.07 : 0.06)

    readonly property color hairline: Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.08 : 0.10)
    readonly property color controlFill: Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.06 : 0.05)
    readonly property color controlFillHover: Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.12 : 0.09)
    readonly property color cardFill: Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.05 : 0.035)
    readonly property color cardFillHover: Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.09 : 0.065)
    readonly property color sidebarFill: dark ? Qt.rgba(0, 0, 0, 0.16) : Qt.rgba(0, 0, 0, 0.035)
    readonly property color accentFillTop: App.activeStyle === "elegant" ? Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.09 : 0.07)
        : Qt.rgba(accent.r, accent.g, accent.b, App.activeStyle === "flat" ? (dark ? 0.26 : 0.20) : (dark ? 0.40 : 0.30))
    readonly property color accentFillBottom: App.activeStyle === "elegant" ? Qt.rgba(fg.r, fg.g, fg.b, dark ? 0.09 : 0.07)
        : Qt.rgba(accent.r, accent.g, accent.b, App.activeStyle === "flat" ? (dark ? 0.26 : 0.20) : (dark ? 0.20 : 0.16))
    readonly property color accentRing: Qt.rgba(accent.r, accent.g, accent.b, App.activeStyle === "gradient" ? (dark ? 0.50 : 0.42) : 0)

    readonly property int scrollStep: Math.round(rowHeight * 2.5)
    readonly property int scrollDuration: 170
    readonly property int scrollFadeDelay: 900

    readonly property var folderHueSteps: [0, 0.05, -0.05, 0.10, -0.10, 0.15, -0.15, 0.20]
    readonly property int folderTintStrength: 34
    function channelLuminance(value) {
        return value <= 0.03928 ? value / 12.92 : Math.pow((value + 0.055) / 1.055, 2.4)
    }

    function luminance(color) {
        return 0.2126 * channelLuminance(color.r) + 0.7152 * channelLuminance(color.g)
             + 0.0722 * channelLuminance(color.b)
    }

    readonly property color textOnAccent: luminance(accent) > 0.18 ? "#14151a" : "#ffffff"
    readonly property var folderCategories: ({
        "documents": 1, "documentos": 1, "docs": 1,
        "downloads": 2, "descargas": 2,
        "pictures": 3, "imágenes": 3, "imagenes": 3,
        "music": 4, "música": 4, "musica": 4,
        "videos": 5, "vídeos": 5,
        "desktop": 6, "escritorio": 6,
        "projects": 7, "proyectos": 7, "dev": 7, "src": 7,
        "games": 0, "juegos": 0
    })

    function nameHash(text) {
        var value = 5381
        for (var i = 0; i < text.length; ++i)
            value = ((value << 5) + value + text.charCodeAt(i)) | 0
        return Math.abs(value)
    }

    function folderAccent(name) {
        var key = String(name).toLowerCase()
        var step = folderCategories[key] !== undefined
            ? folderCategories[key]
            : nameHash(key) % folderHueSteps.length
        var base = accent.hslHue >= 0 ? accent.hslHue : 0.72
        var hue = (base + folderHueSteps[step] + 1) % 1
        var saturation = Math.max(0.35, Math.min(0.55, accent.hslSaturation))
        return Qt.hsla(hue, saturation, dark ? 0.70 : 0.48, 1)
    }

    readonly property real hiddenOpacity: 0.5
    readonly property real cutOpacity: 0.4
    readonly property real inactiveOpacity: 0.55
    readonly property int iconSize: App.density === "compact" ? 16 : 18

    readonly property int gridIconSize: App.iconSize === "small" ? 40
                                        : App.iconSize === "large" ? 80
                                        : App.iconSize === "huge" ? 112
                                        : 56
    readonly property int gridFolderSize: Math.round(gridIconSize * 1.25)
    readonly property bool cards: App.gridStyle === "cards"
    readonly property int gridCaptionHeight: Math.round(fontSize * 1.5)
    readonly property int cardPreviewHeight: gridFolderSize + 24
    readonly property int gridCellWidth: cards ? Math.round(gridIconSize * 2.1) + 44
                                               : gridFolderSize + 58
    readonly property int gridTextTop: cards ? cardPreviewHeight + 21 : gridFolderSize + 20
    readonly property int gridCellHeight: cards ? gridTextTop + gridCaptionHeight * 2 + 14
                                                : gridFolderSize + 72

    readonly property int listIconSize: App.iconSize === "small" ? 16
                                        : App.iconSize === "large" ? 28
                                        : App.iconSize === "huge" ? 40
                                        : iconSize
    readonly property int listRowHeight: Math.max(rowHeight, listIconSize + 10)

    readonly property int dragHotSpot: Math.round(fontSize * 1.45)

    function dragImageUrl(label, iconName, emblem, count) {
        var url = "image://dragpreview/" + encodeURIComponent(label)
        url += "?icon=" + encodeURIComponent(iconName)
        if (emblem.length > 0)
            url += "&emblem=" + encodeURIComponent(emblem)
        url += "&count=" + count
        url += "&fg=" + encodeURIComponent(String(fg))
        url += "&family=" + encodeURIComponent(fontFamily)
        url += "&size=" + fontSize
        url += "&v=" + App.iconRevision
        return url
    }
}
