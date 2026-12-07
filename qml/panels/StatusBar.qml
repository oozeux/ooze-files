import QtQuick
import QtQuick.Layouts
import Ooze.Files

Item {
    id: bar

    property Item activeView: null
    property var info: ({})

    readonly property bool single: App.selectionCount === 1
    readonly property string kind: info.kind !== undefined ? info.kind : "none"
    readonly property string mime: info.mime ? String(info.mime) : ""
    readonly property real thumbSize: Theme.statusHeight - 14
    readonly property string thumbSource: single && App.thumbnails && mime.indexOf("image/") === 0 && info.path
        ? "file://" + String(info.path).split("/").map(encodeURIComponent).join("/")
        : ""
    readonly property string iconName: kind === "directory"
        ? "folder"
        : (mime.length > 0 ? mime.replace("/", "-") : "text-x-generic")
    readonly property string detailText: {
        var parts = []
        if (kind === "directory") {
            if (info.itemCountText !== undefined)
                parts.push(info.itemCountText === "1" ? qsTr("1 elemento") : qsTr("%1 elementos").arg(info.itemCountText))
        } else if (info.sizeText) {
            parts.push(info.sizeText)
        }
        if (info.mimeDescription)
            parts.push(info.mimeDescription)
        return parts.join(" · ")
    }

    function refresh() {
        bar.info = App.selectionCount === 1 ? App.previewRow(App.selectedRows()[0]) : ({})
    }

    Component.onCompleted: refresh()

    Timer {
        id: debounce

        interval: 120
        onTriggered: bar.refresh()
    }

    Connections {
        target: App

        function onSelectionChanged() { debounce.restart() }
        function onCurrentUrlChanged() { debounce.restart() }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: Theme.pad
        anchors.rightMargin: Theme.pad
        height: 1
        color: Theme.hairline
    }

    RowLayout {
        anchors.fill: parent
        anchors.topMargin: 1
        anchors.leftMargin: Theme.pad + 8
        anchors.rightMargin: Theme.pad + 8
        spacing: 14

        Row {
            visible: bar.single
            Layout.alignment: Qt.AlignVCenter
            spacing: 10

            Rectangle {
                width: bar.thumbSize
                height: bar.thumbSize
                radius: 10
                color: Theme.cardFillHover
                border.width: 1
                border.color: Theme.hairline

                FileIcon {
                    anchors.centerIn: parent
                    visible: thumb.status !== Image.Ready
                    icon: bar.iconName
                    size: Math.round(bar.thumbSize * 0.62)
                    tint: bar.kind === "directory" ? Theme.accent : "transparent"
                    tintStrength: bar.kind === "directory" ? 30 : 0
                }

                Image {
                    id: thumb

                    anchors.fill: parent
                    anchors.margins: 3
                    visible: thumb.status === Image.Ready
                    source: bar.thumbSource
                    sourceSize.width: bar.thumbSize * 2
                    sourceSize.height: bar.thumbSize * 2
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    smooth: true
                }
            }

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 1

                Text {
                    width: Math.min(implicitWidth, 320)
                    text: bar.info.name ? bar.info.name : ""
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 1
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }

                Text {
                    width: Math.min(implicitWidth, 320)
                    text: bar.detailText
                    color: Theme.fgMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 2
                    elide: Text.ElideRight
                }
            }
        }

        Text {
            visible: App.selectionCount > 1
            Layout.alignment: Qt.AlignVCenter
            text: qsTr("%1 seleccionados").arg(App.selectionCount)
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
            font.weight: Font.DemiBold
        }

        Text {
            visible: App.selectionCount === 0
            Layout.alignment: Qt.AlignVCenter
            text: bar.itemSummary
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
        }

        Item {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: statusText.implicitHeight

            Text {
                id: statusText

                property bool errored: false

                anchors.fill: parent
                verticalAlignment: Text.AlignVCenter
                text: App.statusMessage
                color: errored ? Theme.danger : Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
                elide: Text.ElideRight

                Connections {
                    target: App

                    function onStatusMessageChanged() { statusText.errored = false }
                    function onErrorOccurred(message) {
                        statusText.errored = message === App.statusMessage
                    }
                }
            }
        }

        Item {
            id: transfer

            readonly property bool active: App.operationPercent >= 0

            visible: active
            Layout.alignment: Qt.AlignVCenter
            implicitWidth: transferRow.implicitWidth
            implicitHeight: transferRow.implicitHeight

            Row {
                id: transferRow

                spacing: 8

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 120
                    height: 6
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
                    anchors.verticalCenter: parent.verticalCenter
                    width: percentMetrics.width
                    horizontalAlignment: Text.AlignRight
                    text: App.operationPercent + "%"
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 1

                    TextMetrics {
                        id: percentMetrics

                        text: "100%"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                    }
                }
            }
        }

        Text {
            text: qsTr("Archivo comprimido · solo lectura")
            Layout.alignment: Qt.AlignVCenter
            color: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
            visible: App.inArchive
        }

        Text {
            visible: App.selectionCount > 0
            Layout.alignment: Qt.AlignVCenter
            text: bar.itemSummary
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
        }

        Rectangle {
            visible: App.selectionCount > 0 && App.freeSpaceText.length > 0
            Layout.alignment: Qt.AlignVCenter
            width: 1
            height: 18
            color: Theme.hairline
        }

        Row {
            visible: App.freeSpaceText.length > 0
            Layout.alignment: Qt.AlignVCenter
            spacing: 10

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: App.freeSpaceText
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
            }

            Rectangle {
                visible: App.usedSpaceFraction >= 0
                anchors.verticalCenter: parent.verticalCenter
                width: 84
                height: 6
                radius: height / 2
                color: Theme.controlFillHover

                Rectangle {
                    height: parent.height
                    radius: parent.radius
                    width: Math.max(parent.height, parent.width * Math.min(1, Math.max(0, App.usedSpaceFraction)))
                    color: Theme.accent
                }
            }
        }

        IconButton {
            Layout.alignment: Qt.AlignVCenter
            circle: true
            buttonSize: Theme.controlSize - 4
            active: App.infoPanel
            icon: "dialog-information"
            label: qsTr("Panel de información")
            onClicked: App.infoPanel = !App.infoPanel
        }
    }

    readonly property string itemSummary: {
        if (App.loading)
            return qsTr("Cargando…")
        var count = App.itemCount
        if (count === 0)
            return qsTr("Vacío")
        return count === 1 ? qsTr("1 elemento") : qsTr("%1 elementos").arg(count)
    }
}
