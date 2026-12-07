pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Item {
    id: root

    property var info: ({})
    property int count: 1
    property string tab: "general"
    property var metadata: []
    property real folderBytes: 0
    property real folderOnDisk: 0
    property int folderFiles: 0
    property bool folderRunning: false
    property bool folderCancelled: false

    readonly property string kind: info.kind !== undefined ? info.kind : "none"
    readonly property string iconName: kind === "directory"
        ? "folder"
        : (info.mime ? String(info.mime).replace("/", "-") : "text-x-generic")
    readonly property bool isDirectory: kind === "directory"
    readonly property bool local: info.path !== undefined
    readonly property bool hasMode: info.mode !== undefined
    readonly property bool editable: hasMode && info.canChangeMode === true
    readonly property int mode: hasMode ? info.mode : 0
    readonly property int columnWidth: 64
    readonly property int gutter: Theme.pad + 6
    readonly property var tabOptions: hasMode
        ? [{ value: "general", label: qsTr("General") },
           { value: "permissions", label: qsTr("Permisos") },
           { value: "details", label: qsTr("Detalles") }]
        : [{ value: "general", label: qsTr("General") },
           { value: "details", label: qsTr("Detalles") }]
    readonly property var accessRows: [
        { label: qsTr("Propietario"), read: 256, write: 128, execute: 64 },
        { label: qsTr("Grupo"), read: 32, write: 16, execute: 8 },
        { label: qsTr("Otros"), read: 4, write: 2, execute: 1 }
    ]
    readonly property var accessHeaders: [
        qsTr("Leer"), qsTr("Escribir"), isDirectory ? qsTr("Acceder") : qsTr("Ejecutar")
    ]

    signal closed()

    anchors.fill: parent
    visible: false
    z: 285

    function open(row) {
        root.count = App.selectionCount
        root.info = row >= 0 ? App.previewRow(row) : App.previewCurrentFolder()
        root.tab = "general"
        root.metadata = root.info.dimensions && root.info.path ? App.imageMetadata(root.info.path) : []
        root.folderBytes = 0
        root.folderOnDisk = 0
        root.folderFiles = 0
        root.folderCancelled = false
        root.folderRunning = root.isDirectory && root.local
        if (root.folderRunning)
            App.startFolderSize(root.info.path)
        root.visible = true
        root.forceActiveFocus()
    }

    function close() {
        App.cancelFolderSize()
        root.folderRunning = false
        root.visible = false
        root.info = ({})
        root.metadata = []
        root.closed()
    }

    function cancelSize() {
        App.cancelFolderSize()
        root.folderRunning = false
        root.folderCancelled = true
    }

    function refreshMode() {
        var fresh = App.describePath(root.info.path)
        var next = Object.assign({}, root.info)
        next.mode = fresh.mode
        next.modeOctal = fresh.modeOctal
        next.permissions = fresh.permissions
        root.info = next
    }

    function toggleBit(bit) {
        if (App.setFileMode(root.info.path, root.mode ^ bit))
            root.refreshMode()
    }

    function setProgram(enabled) {
        if (App.setFileExecutable(root.info.path, enabled))
            root.refreshMode()
    }

    function sizeText(bytes) {
        var text = App.formatBytes(bytes)
        return root.folderRunning || root.folderCancelled ? "≥ " + text : text
    }

    function filesText(count) {
        var text = Number(count).toLocaleString(Qt.locale(), "f", 0)
        return count === 1 ? qsTr("1 archivo") : qsTr("%1 archivos").arg(text)
    }

    function sizeStatus() {
        var files = root.filesText(root.folderFiles)
        if (root.folderRunning)
            return qsTr("Calculando · %1").arg(files)
        if (root.folderCancelled)
            return qsTr("Cancelado · %1").arg(files)
        return qsTr("Calculado · %1").arg(files)
    }

    function itemsText(text) {
        return text === "1" ? qsTr("1 elemento") : qsTr("%1 elementos").arg(text)
    }

    function ownerName() {
        return root.info.owner ? root.info.owner : ""
    }

    Keys.onEscapePressed: root.close()
    Keys.onReturnPressed: root.close()
    Keys.onEnterPressed: root.close()

    Connections {
        target: App
        enabled: root.folderRunning

        function onFolderSizeProgress(bytes, onDisk, files, folders) {
            root.folderBytes = bytes
            root.folderOnDisk = onDisk
            root.folderFiles = files
        }

        function onFolderSizeFinished(bytes, onDisk, files, folders) {
            root.folderBytes = bytes
            root.folderOnDisk = onDisk
            root.folderFiles = files
            root.folderRunning = false
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        hoverEnabled: true
        onClicked: root.close()
        onWheel: function (wheel) { wheel.accepted = true }
    }

    Rectangle {
        id: card

        anchors.centerIn: parent
        width: Math.min(480, root.width - 4 * Theme.pad)
        height: Math.min(600, root.height - 4 * Theme.pad)
        radius: Theme.radiusCard + 6
        color: Theme.popup
        border.width: 1
        border.color: Theme.hairline
        clip: true

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
            hoverEnabled: true
            onWheel: function (wheel) { wheel.accepted = true }
        }

        // Header
        Column {
            id: head

            x: root.gutter
            y: root.gutter
            width: card.width - 2 * root.gutter
            spacing: Theme.pad + 4

            Row {
                width: parent.width
                spacing: Theme.pad + 4

                Rectangle {
                    width: 52
                    height: 52
                    radius: 18
                    color: Theme.controlFill

                    FileIcon {
                        anchors.centerIn: parent
                        icon: root.iconName
                        size: 32
                    }
                }

                Column {
                    width: parent.width - 52 - parent.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Text {
                        width: parent.width
                        text: root.info.name !== undefined ? root.info.name : ""
                        color: Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize + 3
                        font.bold: true
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: 2
                        elide: Text.ElideMiddle
                    }

                    Flow {
                        width: parent.width
                        spacing: 6

                        Chip {
                            visible: !!root.info.mimeDescription
                            text: root.info.mimeDescription || ""
                        }

                        Chip {
                            visible: root.isDirectory && !!root.info.itemCountText
                            text: root.itemsText(root.info.itemCountText || "")
                        }

                        Chip {
                            visible: !root.isDirectory && !!root.info.sizeText
                            text: root.info.sizeText || ""
                        }
                    }
                }
            }

            PillTabs {
                options: root.tabOptions
                current: root.tab
                onChosen: function (value) { root.tab = value }
            }
        }

        // Content
        Flickable {
            id: scroll

            anchors.top: head.bottom
            anchors.topMargin: Theme.pad + 4
            anchors.bottom: footer.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: root.gutter
            anchors.rightMargin: root.gutter
            contentWidth: width
            contentHeight: content.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: content

                width: scroll.width
                spacing: Theme.pad + 2

                // General
                InfoCard {
                    visible: root.tab === "general" && (root.isDirectory ? root.local : !!root.info.sizeText)
                    width: content.width
                    title: qsTr("Tamaño")

                    InfoRow {
                        label: root.isDirectory ? qsTr("Contenido") : qsTr("Tamaño")
                        value: root.isDirectory ? root.sizeText(root.folderBytes) : (root.info.sizeText || "")
                    }

                    InfoRow {
                        visible: root.isDirectory || !!root.info.onDiskText
                        label: qsTr("En disco")
                        value: root.isDirectory ? root.sizeText(root.folderOnDisk) : (root.info.onDiskText || "")
                    }

                    Rectangle {
                        id: track

                        visible: root.isDirectory
                        width: parent.width
                        height: 5
                        radius: 3
                        color: Theme.trackColor
                        clip: true

                        Rectangle {
                            visible: !root.folderRunning
                            width: parent.width
                            height: parent.height
                            radius: parent.radius
                            color: root.folderCancelled ? Theme.fgMuted : Theme.accent
                        }

                        Rectangle {
                            id: sweep

                            visible: root.folderRunning
                            width: parent.width * 0.3
                            height: parent.height
                            radius: parent.radius
                            color: Theme.accent

                            SequentialAnimation on x {
                                running: root.folderRunning && root.visible
                                loops: Animation.Infinite

                                NumberAnimation {
                                    from: 0
                                    to: track.width - sweep.width
                                    duration: 800
                                    easing.type: Easing.InOutQuad
                                }

                                NumberAnimation {
                                    from: track.width - sweep.width
                                    to: 0
                                    duration: 800
                                    easing.type: Easing.InOutQuad
                                }
                            }
                        }
                    }

                    Row {
                        visible: root.isDirectory
                        width: parent.width
                        spacing: Theme.pad

                        Text {
                            width: parent.width - (cancelButton.visible ? cancelButton.width + parent.spacing : 0)
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.sizeStatus()
                            color: Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 2
                            elide: Text.ElideRight
                        }

                        PillButton {
                            id: cancelButton

                            visible: root.folderRunning
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("Cancelar")
                            onClicked: root.cancelSize()
                        }
                    }
                }

                InfoCard {
                    visible: root.tab === "general"
                        && (!!root.info.modifiedText || !!root.info.createdText || !!root.info.accessedText)
                    width: content.width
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

                    InfoRow {
                        visible: !!root.info.accessedText
                        label: qsTr("Último acceso")
                        value: root.info.accessedText || ""
                    }
                }

                InfoCard {
                    visible: root.tab === "general" && root.local && !!root.info.parentPath
                    width: content.width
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

                        PillButton {
                            id: copyLocation

                            anchors.verticalCenter: parent.verticalCenter
                            icon: "edit-copy"
                            text: qsTr("Copiar")
                            onClicked: App.copyText(root.info.parentPath)
                        }
                    }
                }

                // Permissions
                InfoCard {
                    visible: root.tab === "permissions" && root.hasMode
                    width: content.width
                    title: qsTr("Acceso")
                    opacity: root.editable ? 1 : 0.6

                    Row {
                        width: parent.width

                        Item {
                            width: parent.width - 3 * root.columnWidth
                            height: 1
                        }

                        Repeater {
                            model: root.accessHeaders

                            delegate: Text {
                                required property string modelData

                                width: root.columnWidth
                                horizontalAlignment: Text.AlignHCenter
                                text: modelData
                                color: Theme.fgMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 2
                            }
                        }
                    }

                    Repeater {
                        model: root.accessRows

                        delegate: Row {
                            id: line

                            required property var modelData

                            width: content.width - 2 * (Theme.pad + 2)
                            height: Theme.controlSize - 6

                            Text {
                                width: parent.width - 3 * root.columnWidth
                                height: parent.height
                                verticalAlignment: Text.AlignVCenter
                                text: line.modelData.label
                                color: Theme.fg
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 1
                            }

                            Repeater {
                                model: [line.modelData.read, line.modelData.write, line.modelData.execute]

                                delegate: Item {
                                    id: cell

                                    required property int modelData
                                    required property int index

                                    width: root.columnWidth
                                    height: line.height

                                    ToggleSwitch {
                                        anchors.centerIn: parent
                                        enabled: root.editable
                                        checked: (root.mode & cell.modelData) !== 0
                                        label: line.modelData.label + " · " + root.accessHeaders[cell.index]
                                        onToggled: root.toggleBit(cell.modelData)
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        visible: !root.editable
                        width: parent.width
                        text: qsTr("Solo el propietario puede cambiar los permisos")
                        color: Theme.fgMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize - 2
                        wrapMode: Text.WordWrap
                    }
                }

                InfoCard {
                    visible: root.tab === "permissions" && root.hasMode
                    width: content.width
                    title: root.isDirectory ? qsTr("Modo") : qsTr("Programa")

                    Item {
                        visible: !root.isDirectory
                        width: parent.width
                        height: Theme.controlSize - 6

                        Text {
                            anchors.left: parent.left
                            anchors.right: programSwitch.left
                            anchors.rightMargin: Theme.pad
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("Permitir ejecutar como programa")
                            color: Theme.fg
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 1
                            wrapMode: Text.WordWrap
                        }

                        ToggleSwitch {
                            id: programSwitch

                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            enabled: root.editable
                            checked: (root.mode & 64) !== 0
                            label: qsTr("Permitir ejecutar como programa")
                            onToggled: function (value) { root.setProgram(value) }
                        }
                    }

                    InfoRow {
                        label: qsTr("Modo")
                        value: (root.info.permissions || "") + " (" + (root.info.modeOctal || "") + ")"
                    }
                }

                InfoCard {
                    visible: root.tab === "permissions" && root.hasMode && !!root.info.owner
                    width: content.width
                    title: qsTr("Propietario")

                    InfoRow {
                        label: qsTr("Usuario")
                        value: root.ownerName()
                    }

                    InfoRow {
                        visible: !!root.info.group
                        label: qsTr("Grupo")
                        value: root.info.group || ""
                    }
                }

                // Details
                InfoCard {
                    visible: root.tab === "details"
                    width: content.width
                    title: qsTr("Tipo")

                    InfoRow {
                        visible: !!root.info.mime
                        label: qsTr("Tipo MIME")
                        value: root.info.mime || ""
                    }

                    InfoRow {
                        visible: !!root.info.mimeDescription
                        label: qsTr("Descripción")
                        value: root.info.mimeDescription || ""
                    }

                    InfoRow {
                        visible: !!root.info.dimensions
                        label: qsTr("Dimensiones")
                        value: root.info.dimensions || ""
                    }

                    InfoRow {
                        visible: !!root.info.symlinkTarget
                        label: qsTr("Enlace a")
                        value: root.info.symlinkTarget || ""
                    }

                    InfoRow {
                        visible: !!root.info.path
                        label: qsTr("Ruta")
                        value: root.info.path || ""
                    }
                }

                InfoCard {
                    visible: root.tab === "details" && root.metadata.length > 0
                    width: content.width
                    title: qsTr("Metadatos de la imagen")

                    Repeater {
                        model: root.metadata

                        delegate: InfoRow {
                            required property var modelData

                            label: modelData.label
                            value: modelData.value
                        }
                    }
                }
            }
        }

        ScrollIndicator {
            flickable: scroll
            anchors.right: parent.right
            anchors.top: scroll.top
            anchors.bottom: scroll.bottom
            anchors.margins: 2
        }

        // Footer
        Item {
            id: footer

            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: Theme.rowHeight + 2 * Theme.pad

            Rectangle {
                anchors.top: parent.top
                width: parent.width
                height: 1
                color: Theme.hairline
            }

            PillButton {
                anchors.right: parent.right
                anchors.rightMargin: root.gutter
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Cerrar")
                onClicked: root.close()
            }
        }
    }
}
