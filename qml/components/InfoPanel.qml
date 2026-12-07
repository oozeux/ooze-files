pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Rectangle {
    id: root

    property var info: ({})
    property var summary: ({})
    property bool multiple: false
    property int row: -1
    property bool permissionsOpen: false

    signal propertiesRequested(int row)
    signal compressRequested()

    readonly property string kind: info.kind !== undefined ? info.kind : "none"
    readonly property string iconName: kind === "directory"
        ? "folder"
        : (info.mime ? String(info.mime).replace("/", "-") : "text-x-generic")
    readonly property bool videoPreview: App.thumbnails
        && String(info.mime || "").indexOf("video/") === 0
    readonly property bool pdfPreview: kind === "pdf" && Tools.pdftoppm
    readonly property bool markdown: kind === "markdown"
    readonly property bool local: !multiple && info.path !== undefined
    readonly property bool actionsAvailable: !App.inVirtualLocation
    readonly property bool hasItem: info.name !== undefined

    function refresh() {
        if (!root.visible)
            return

        var count = App.selectionCount
        root.multiple = count > 1
        root.permissionsOpen = false
        if (count === 1) {
            root.row = App.selectedRows()[0]
            root.info = App.previewRow(root.row)
            root.summary = ({})
        } else if (count === 0) {
            root.row = -1
            root.info = App.previewCurrentFolder()
            root.summary = ({})
        } else {
            root.row = -1
            root.info = ({})
            root.summary = App.selectionSummary()
        }
    }

    function categoryLabel(id) {
        switch (id) {
        case "images":
            return qsTr("Imágenes")
        case "documents":
            return qsTr("Documentos")
        case "audio":
            return qsTr("Audio")
        case "video":
            return qsTr("Vídeos")
        case "archives":
            return qsTr("Comprimidos")
        }
        return qsTr("Otros")
    }

    function filesText(count) {
        return count === 1 ? qsTr("1 archivo") : qsTr("%1 archivos").arg(count)
    }

    function foldersText(count) {
        return count === 1 ? qsTr("1 carpeta") : qsTr("%1 carpetas").arg(count)
    }

    function itemsText(text) {
        return text === "1" ? qsTr("1 elemento") : qsTr("%1 elementos").arg(text)
    }

    function totalSizeText() {
        var text = root.summary.sizeText !== undefined ? root.summary.sizeText : ""
        return root.summary.incomplete ? "≥ " + text : text
    }

    function ownerText() {
        if (!root.info.owner)
            return ""
        return root.info.group ? root.info.owner + ":" + root.info.group : root.info.owner
    }

    color: Theme.surfaceAlt
    clip: true
    onVisibleChanged: refresh()
    Component.onCompleted: refresh()

    Timer {
        id: debounce

        interval: 120
        onTriggered: root.refresh()
    }

    Connections {
        target: App

        function onSelectionChanged() { debounce.restart() }
        function onCurrentUrlChanged() { debounce.restart() }
        function onItemCountChanged() { debounce.restart() }
    }

    Rectangle {
        anchors.left: parent.left
        width: Theme.borderWidth
        height: parent.height
        color: Theme.border
    }

    Flickable {
        id: scroll

        anchors.fill: parent
        anchors.leftMargin: Theme.pad + 1
        anchors.rightMargin: Theme.pad
        anchors.topMargin: Theme.pad
        anchors.bottomMargin: Theme.pad
        contentWidth: width
        contentHeight: body.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: body

            width: scroll.width
            spacing: Theme.pad + 2

            // Preview
            Rectangle {
                width: body.width
                height: 180
                radius: Theme.radiusCard
                color: Theme.cardFill
                border.width: 1
                border.color: Theme.hairline
                clip: true

                Image {
                    id: picture

                    visible: (root.kind === "image" || root.videoPreview || root.pdfPreview)
                        && !root.multiple
                    anchors.fill: parent
                    anchors.margins: 6
                    source: !visible
                        ? ""
                        : (root.pdfPreview
                            ? "image://previews/" + encodeURIComponent(root.info.url)
                            : (root.videoPreview
                                ? "image://thumbnails/" + encodeURIComponent(root.info.url)
                                : root.info.url))
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    autoTransform: true
                    smooth: true
                    sourceSize.width: 512
                    sourceSize.height: 512
                }

                Text {
                    visible: (root.kind === "text" || root.markdown) && !root.multiple
                    anchors.fill: parent
                    anchors.margins: Theme.pad
                    text: (root.kind === "text" || root.markdown) ? root.info.text : ""
                    textFormat: root.markdown ? Text.MarkdownText : Text.PlainText
                    wrapMode: root.markdown ? Text.WordWrap : Text.NoWrap
                    maximumLineCount: 14
                    elide: Text.ElideRight
                    color: Theme.fg
                    font.family: root.markdown ? Theme.fontFamily : "monospace"
                    font.pixelSize: Theme.fontSize - 2
                }

                FileIcon {
                    visible: !root.multiple
                        && root.kind !== "text" && !root.markdown
                        && !((root.kind === "image" || root.videoPreview || root.pdfPreview)
                             && picture.status === Image.Ready)
                    anchors.centerIn: parent
                    icon: root.iconName
                    size: 72
                }

                Item {
                    visible: root.multiple
                    anchors.centerIn: parent
                    width: 130
                    height: 130

                    Rectangle {
                        anchors.centerIn: parent
                        anchors.horizontalCenterOffset: -22
                        width: 84
                        height: 104
                        radius: Theme.radiusCard - 4
                        rotation: -8
                        color: Theme.controlFill
                        border.width: 1
                        border.color: Theme.hairline
                    }

                    Rectangle {
                        anchors.centerIn: parent
                        anchors.horizontalCenterOffset: 22
                        width: 84
                        height: 104
                        radius: Theme.radiusCard - 4
                        rotation: 6
                        color: Theme.controlFillHover
                        border.width: 1
                        border.color: Theme.hairline
                    }

                    AccentFill {
                        anchors.centerIn: parent
                        width: 84
                        height: 104
                        radius: Theme.radiusCard - 4

                        Text {
                            anchors.centerIn: parent
                            text: App.selectionCount
                            color: Theme.fg
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize + 12
                            font.bold: true
                        }
                    }
                }
            }

            // Title and chips
            Column {
                width: body.width
                spacing: Theme.pad - 2

                Text {
                    width: parent.width
                    text: root.multiple
                        ? qsTr("%1 elementos seleccionados").arg(App.selectionCount)
                        : (root.hasItem ? root.info.name : "")
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize + 2
                    font.bold: true
                    wrapMode: Text.WrapAnywhere
                }

                Flow {
                    width: parent.width
                    spacing: 6

                    Chip {
                        visible: !root.multiple && !!root.info.mimeDescription
                        text: root.info.mimeDescription || ""
                    }

                    Chip {
                        visible: !root.multiple && root.kind === "directory" && !!root.info.itemCountText
                        text: root.itemsText(root.info.itemCountText || "")
                    }

                    Chip {
                        visible: !root.multiple && !!root.info.sizeText
                        text: root.info.sizeText || ""
                    }

                    Chip {
                        visible: !root.multiple && !!root.info.dimensions
                        text: root.info.dimensions || ""
                    }

                    Chip {
                        visible: root.multiple && root.summary.files > 0
                        text: root.filesText(root.summary.files)
                    }

                    Chip {
                        visible: root.multiple && root.summary.folders > 0
                        text: root.foldersText(root.summary.folders)
                    }

                    Chip {
                        visible: root.multiple && root.summary.files > 0
                        text: root.totalSizeText()
                    }
                }
            }

            // Single item cards
            InfoCard {
                visible: !root.multiple && (!!root.info.modifiedText || !!root.info.createdText)
                width: body.width
                title: qsTr("Fechas")

                InfoRow {
                    visible: !!root.info.modifiedText
                    label: qsTr("Modificado")
                    value: root.info.modifiedText || ""
                }

                InfoRow {
                    visible: !!root.info.createdText
                    label: qsTr("Creado")
                    value: root.info.createdText || ""
                }
            }

            InfoCard {
                visible: root.local && !!root.info.parentPath
                width: body.width
                title: qsTr("Ubicación")

                Row {
                    width: parent.width
                    spacing: Theme.pad

                    Text {
                        width: parent.width - copyLocation.width - parent.spacing
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.info.parentPath || ""
                        color: Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 1
                        wrapMode: Text.WrapAnywhere
                    }

                    IconButton {
                        id: copyLocation

                        anchors.verticalCenter: parent.verticalCenter
                        icon: "edit-copy"
                        label: qsTr("Copiar ubicación")
                        circle: true
                        filled: true
                        buttonSize: Theme.controlSize - 4
                        onClicked: App.copyText(root.info.parentPath)
                    }
                }

                InfoRow {
                    visible: !!root.info.symlinkTarget
                    label: qsTr("Enlace a")
                    value: root.info.symlinkTarget || ""
                }
            }

            Rectangle {
                visible: root.local && !!root.info.permissions
                width: body.width
                height: permissionsColumn.implicitHeight + 2 * (Theme.pad + 2)
                radius: Theme.radiusCard
                color: permissionsHover.hovered ? Theme.cardFillHover : Theme.cardFill
                border.width: 1
                border.color: Theme.hairline

                Accessible.role: Accessible.Button
                Accessible.name: qsTr("Permisos y propietario")

                Column {
                    id: permissionsColumn

                    x: Theme.pad + 2
                    y: Theme.pad + 2
                    width: parent.width - 2 * (Theme.pad + 2)
                    spacing: Theme.pad

                    Row {
                        width: parent.width
                        spacing: Theme.pad

                        Text {
                            width: parent.width - summaryText.implicitWidth - chevron.width - 2 * parent.spacing
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("Permisos y propietario")
                            color: Theme.fg
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 1
                            elide: Text.ElideRight
                        }

                        Text {
                            id: summaryText

                            anchors.verticalCenter: parent.verticalCenter
                            visible: !root.permissionsOpen
                            text: (root.info.permissions || "") + (root.info.owner ? " · " + root.info.owner : "")
                            color: Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 2
                        }

                        FileIcon {
                            id: chevron

                            anchors.verticalCenter: parent.verticalCenter
                            icon: "go-next"
                            size: Theme.iconSize - 2
                            rotation: root.permissionsOpen ? 90 : 0
                        }
                    }

                    InfoRow {
                        visible: root.permissionsOpen
                        label: qsTr("Permisos")
                        value: root.info.permissions || ""
                    }

                    InfoRow {
                        visible: root.permissionsOpen && !!root.info.owner
                        label: qsTr("Propietario")
                        value: root.ownerText()
                    }
                }

                HoverHandler {
                    id: permissionsHover
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.permissionsOpen = !root.permissionsOpen
                }
            }

            // Multiple selection cards
            InfoCard {
                visible: root.multiple && root.summary.files > 0
                width: body.width
                title: qsTr("Contenido")

                Repeater {
                    model: root.summary.categories || []

                    delegate: InfoRow {
                        required property var modelData

                        label: root.categoryLabel(modelData.id)
                        value: String(modelData.count)
                    }
                }
            }

            InfoCard {
                visible: root.multiple && !!root.summary.newestText
                width: body.width
                title: qsTr("Fechas")

                InfoRow {
                    label: qsTr("Más reciente")
                    value: root.summary.newestText || ""
                }

                InfoRow {
                    label: qsTr("Más antiguo")
                    value: root.summary.oldestText || ""
                }
            }

            // Actions
            Row {
                id: singleActions

                visible: !root.multiple && root.local && root.actionsAvailable
                width: body.width
                spacing: 8

                readonly property int flexible: root.row >= 0 ? 2 : 1
                readonly property real share: (width - spacing * flexible - propertiesButton.width) / flexible

                PillButton {
                    visible: root.row >= 0
                    width: singleActions.share
                    primary: true
                    icon: "document-open"
                    text: qsTr("Abrir")
                    onClicked: App.openRow(root.row)
                }

                PillButton {
                    width: singleActions.share
                    icon: "edit-copy"
                    text: qsTr("Copiar ruta")
                    onClicked: App.copyPath(root.row)
                }

                PillButton {
                    id: propertiesButton

                    width: Theme.rowHeight + 6
                    icon: "document-properties"
                    onClicked: root.propertiesRequested(root.row)
                }
            }

            Row {
                id: multipleActions

                visible: root.multiple && root.actionsAvailable
                width: body.width
                spacing: 8

                readonly property real share: (width - spacing * 2) / 3

                PillButton {
                    width: multipleActions.share
                    primary: true
                    icon: "edit-copy"
                    text: qsTr("Copiar")
                    onClicked: App.copySelection()
                }

                PillButton {
                    width: multipleActions.share
                    icon: "archive-insert"
                    text: qsTr("Comprimir")
                    onClicked: root.compressRequested()
                }

                PillButton {
                    width: multipleActions.share
                    danger: true
                    icon: "user-trash"
                    text: qsTr("Eliminar")
                    onClicked: App.trashSelection()
                }
            }
        }
    }

    ScrollIndicator {
        flickable: scroll
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: 2
    }
}
