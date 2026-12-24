import QtQuick
import Ooze.Files

Rectangle {
    id: root

    readonly property bool shown: App.operationPercent >= 0
    readonly property string item: {
        var text = App.operationItem
        var base = App.operationTitle
        if (base.length > 0 && text.indexOf(base) === 0)
            text = text.substring(base.length)
        text = text.trim()
        if (text.charAt(text.length - 1) === "\u2026")
            text = text.substring(0, text.length - 1).trim()
        return text
    }
    property double startedAt: 0
    property double elapsed: 0

    readonly property real speed: elapsed > 0 ? App.operationDoneBytes / (elapsed / 1000) : 0
    readonly property int remainingSeconds: speed > 0
        ? Math.ceil(Math.max(0, App.operationTotalBytes - App.operationDoneBytes) / speed)
        : -1

    function remainingText(seconds) {
        if (seconds < 0 || elapsed < 2000)
            return ""
        if (seconds < 60)
            return qsTr("%1 s restantes").arg(seconds)
        return qsTr("%1 min restantes").arg(Math.ceil(seconds / 60))
    }

    width: 360
    height: content.implicitHeight + 2 * (Theme.pad + 2)
    radius: Theme.radiusCard
    color: Theme.popup
    border.width: 1
    border.color: Theme.hairline
    opacity: shown ? 1 : 0
    visible: opacity > 0
    enabled: false

    Behavior on opacity {
        NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
    }

    onShownChanged: {
        if (shown) {
            startedAt = Date.now()
            elapsed = 0
        }
    }

    Timer {
        interval: 500
        repeat: true
        running: root.shown
        onTriggered: root.elapsed = Date.now() - root.startedAt
    }

    Column {
        id: content

        x: Theme.pad + 2
        y: Theme.pad + 2
        width: root.width - 2 * (Theme.pad + 2)
        spacing: 8

        Item {
            width: parent.width
            height: titleText.implicitHeight

            Text {
                id: titleText

                anchors.left: parent.left
                anchors.right: percentText.left
                anchors.rightMargin: Theme.pad
                text: App.operationTitle
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 1
                font.bold: true
                elide: Text.ElideRight
            }

            Text {
                id: percentText

                anchors.right: parent.right
                text: Math.max(0, App.operationPercent) + "%"
                color: Theme.accent
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 1
                font.bold: true
            }
        }

        Text {
            width: parent.width
            visible: root.item.length > 0
            text: root.item
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
            elide: Text.ElideMiddle
        }

        Rectangle {
            width: parent.width
            height: 8
            radius: height / 2
            color: Theme.controlFillHover

            Rectangle {
                height: parent.height
                radius: parent.radius
                width: parent.width * Math.max(0, App.operationPercent) / 100
                color: Theme.accent

                Behavior on width {
                    NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                }
            }
        }

        Text {
            width: parent.width
            visible: App.operationTotalBytes > 0
            text: {
                var counting = App.operationCountsItems
                var amounts = qsTr("%1 de %2")
                    .arg(counting ? App.operationDoneBytes : App.formatBytes(App.operationDoneBytes))
                    .arg(counting ? App.operationTotalBytes : App.formatBytes(App.operationTotalBytes))
                var parts = [counting ? qsTr("%1 elementos").arg(amounts) : amounts]
                var left = root.remainingText(root.remainingSeconds)
                if (left.length > 0)
                    parts.push(left)
                return parts.join("  \u00b7  ")
            }
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 2
            elide: Text.ElideRight
        }
    }
}
