import QtQuick
import Ooze.Files

Item {
    id: root

    property var formats: []
    property string format: ""

    readonly property var target: App.archiveTarget(input.text, root.format, root.splitArchive)
    readonly property var selectedFormat: {
        for (var i = 0; i < root.formats.length; ++i) {
            if (root.formats[i].id === root.format)
                return root.formats[i]
        }
        return null
    }
    readonly property bool encryptable: root.selectedFormat !== null && root.selectedFormat.encryptable === true
    readonly property bool splittable: root.selectedFormat !== null && root.selectedFormat.splittable === true
    readonly property var volumePresets: [
        { label: qsTr("100 MB"), size: 100 },
        { label: qsTr("700 MB"), size: 700 },
        { label: qsTr("4 GB (FAT32)"), size: 4095 },
        { label: qsTr("Otro"), size: 0 }
    ]
    property int volumePreset: 100
    readonly property int volumeSize: root.volumePreset > 0 ? root.volumePreset : (parseInt(customSize.text) || 0)
    readonly property bool splitArchive: root.splittable && split.checked
    readonly property bool protectedArchive: root.encryptable && lock.checked
    readonly property bool passwordMatches: !root.protectedArchive
        || (password.text.length > 0 && password.text === confirm.text)
    readonly property bool valid: root.target.fileName.length > 0 && root.passwordMatches
        && (!root.splitArchive || root.volumeSize > 0)

    signal accepted(string name, string formatId, string password, int volumeMegabytes)
    signal cancelled()

    anchors.fill: parent
    visible: false
    z: 300

    function open(defaultName) {
        root.formats = App.compressFormats()

        var known = false
        for (var i = 0; i < root.formats.length; ++i) {
            if (root.formats[i].id === root.format)
                known = true
        }
        if (!known)
            root.format = root.formats.length > 0 ? root.formats[0].id : ""

        input.text = defaultName
        lock.checked = false
        password.text = ""
        confirm.text = ""
        split.checked = false
        root.volumePreset = 100
        customSize.text = ""
        root.visible = true
        input.forceActiveFocus()
        input.selectAll()
    }

    function accept() {
        if (!root.valid)
            return
        root.visible = false
        root.accepted(input.text.trim(), root.format, root.protectedArchive ? password.text : "",
                      root.splitArchive ? root.volumeSize : 0)
    }

    function cancel() {
        root.visible = false
        root.cancelled()
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    MouseArea {
        anchors.fill: parent
        onClicked: root.cancel()
    }

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(460, root.width - 4 * Theme.pad)
        height: content.implicitHeight + 2 * Theme.pad
        radius: Theme.radius
        color: Theme.popup
        border.width: Theme.borderWidth
        border.color: Theme.border

        MouseArea {
            anchors.fill: parent
        }

        Column {
            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Theme.pad
            spacing: Theme.pad

            Text {
                width: parent.width
                text: qsTr("Comprimir")
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 1
                font.bold: true
                elide: Text.ElideRight
            }

            Text {
                text: qsTr("Nombre")
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
            }

            Rectangle {
                width: parent.width
                height: Theme.rowHeight
                radius: Theme.radiusSmall
                color: Theme.bg
                border.width: Theme.borderWidth
                border.color: input.activeFocus ? Theme.accent : Theme.border

                TextInput {
                    id: input
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.textOnAccent
                    selectByMouse: true

                    onAccepted: root.accept()
                    Keys.onEscapePressed: root.cancel()
                }
            }

            Text {
                text: qsTr("Formato")
                color: Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
            }

            Flow {
                width: parent.width
                spacing: 6

                Repeater {
                    model: root.formats

                    delegate: Rectangle {
                        id: chip

                        required property var modelData

                        readonly property bool selected: root.format === chip.modelData.id

                        width: chipLabel.implicitWidth + 20
                        height: Theme.rowHeight - 6
                        radius: Theme.radiusSmall
                        color: chipHover.hovered
                            ? Theme.surfaceHover
                            : (chip.selected ? Theme.surfaceActive : "transparent")
                        border.width: Theme.borderWidth
                        border.color: chip.selected ? Theme.accent : Theme.border

                        Text {
                            id: chipLabel
                            anchors.centerIn: parent
                            text: chip.modelData.suffix
                            color: chip.selected ? Theme.fg : Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 1
                        }

                        HoverHandler {
                            id: chipHover
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.format = chip.modelData.id
                                input.forceActiveFocus()
                            }
                        }
                    }
                }
            }


            Row {
                id: lockRow
                width: parent.width
                spacing: 10
                opacity: root.encryptable ? 1.0 : 0.5

                Rectangle {
                    id: lock

                    property bool checked: false

                    width: 36
                    height: 20
                    radius: height / 2
                    anchors.verticalCenter: parent.verticalCenter
                    color: lock.checked && root.encryptable ? Theme.accent : Theme.surfaceActive
                    border.width: Theme.borderWidth
                    border.color: Theme.border

                    Rectangle {
                        width: 14
                        height: 14
                        radius: 7
                        y: 3
                        x: lock.checked && root.encryptable ? parent.width - width - 3 : 3
                        color: lock.checked && root.encryptable ? Theme.textOnAccent : Theme.fgMuted

                        Behavior on x {
                            NumberAnimation { duration: 120 }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: root.encryptable
                        cursorShape: root.encryptable ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            lock.checked = !lock.checked
                            if (lock.checked)
                                password.forceActiveFocus()
                        }
                    }
                }

                Text {
                    width: parent.width - lock.width - parent.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.encryptable
                        ? qsTr("Proteger con contraseña")
                        : qsTr("Proteger con contraseña (solo .zip y .7z)")
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    elide: Text.ElideRight
                }
            }

            Rectangle {
                visible: root.protectedArchive
                width: parent.width
                height: Theme.rowHeight
                radius: Theme.radiusSmall
                color: Theme.bg
                border.width: Theme.borderWidth
                border.color: password.activeFocus ? Theme.accent : Theme.border

                TextInput {
                    id: password
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    echoMode: TextInput.Password
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.textOnAccent

                    onAccepted: confirm.forceActiveFocus()
                    Keys.onEscapePressed: root.cancel()
                    KeyNavigation.tab: confirm

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        visible: password.text.length === 0
                        text: qsTr("Contraseña")
                        color: Theme.fgMuted
                        font: password.font
                    }
                }
            }

            Rectangle {
                visible: root.protectedArchive
                width: parent.width
                height: Theme.rowHeight
                radius: Theme.radiusSmall
                color: Theme.bg
                border.width: Theme.borderWidth
                border.color: confirm.activeFocus ? Theme.accent
                    : (confirm.text.length > 0 && !root.passwordMatches ? Theme.danger : Theme.border)

                TextInput {
                    id: confirm
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    echoMode: TextInput.Password
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.textOnAccent

                    onAccepted: root.accept()
                    Keys.onEscapePressed: root.cancel()
                    KeyNavigation.backtab: password

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        visible: confirm.text.length === 0
                        text: qsTr("Repetir contraseña")
                        color: Theme.fgMuted
                        font: confirm.font
                    }
                }
            }

            Text {
                visible: root.protectedArchive && confirm.text.length > 0 && !root.passwordMatches
                width: parent.width
                text: qsTr("Las contraseñas no coinciden")
                color: Theme.danger
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
            }

            Row {
                width: parent.width
                spacing: 10
                opacity: root.splittable ? 1.0 : 0.5

                ToggleSwitch {
                    id: split

                    anchors.verticalCenter: parent.verticalCenter
                    enabled: root.splittable
                    label: qsTr("Guardar en varios archivos")
                    onToggled: split.checked = !split.checked
                }

                Text {
                    width: parent.width - split.width - parent.spacing
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.splittable
                        ? qsTr("Guardar en varios archivos")
                        : qsTr("Guardar en varios archivos (solo .zip y .7z)")
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    elide: Text.ElideRight
                }
            }

            Flow {
                visible: root.splitArchive
                width: parent.width
                spacing: 6

                Repeater {
                    model: root.volumePresets

                    delegate: Rectangle {
                        id: sizeChip

                        required property var modelData

                        readonly property bool selected: root.volumePreset === sizeChip.modelData.size

                        width: sizeLabel.implicitWidth + 20
                        height: Theme.rowHeight - 6
                        radius: Theme.radiusSmall
                        color: sizeHover.hovered
                            ? Theme.surfaceHover
                            : (sizeChip.selected ? Theme.surfaceActive : "transparent")
                        border.width: Theme.borderWidth
                        border.color: sizeChip.selected ? Theme.accent : Theme.border

                        Text {
                            id: sizeLabel
                            anchors.centerIn: parent
                            text: sizeChip.modelData.label
                            color: sizeChip.selected ? Theme.fg : Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 1
                        }

                        HoverHandler {
                            id: sizeHover
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.volumePreset = sizeChip.modelData.size
                                if (sizeChip.modelData.size === 0)
                                    customSize.forceActiveFocus()
                            }
                        }
                    }
                }
            }

            Rectangle {
                visible: root.splitArchive && root.volumePreset === 0
                width: parent.width
                height: Theme.rowHeight
                radius: Theme.radiusSmall
                color: Theme.bg
                border.width: Theme.borderWidth
                border.color: customSize.activeFocus ? Theme.accent : Theme.border

                TextInput {
                    id: customSize
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: TextInput.AlignVCenter
                    clip: true
                    inputMethodHints: Qt.ImhDigitsOnly
                    validator: IntValidator { bottom: 1; top: 1000000 }
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.textOnAccent

                    onAccepted: root.accept()
                    Keys.onEscapePressed: root.cancel()

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        visible: customSize.text.length === 0
                        text: qsTr("Tamaño de cada parte en MB")
                        color: Theme.fgMuted
                        font: customSize.font
                    }
                }
            }

            Text {
                width: parent.width
                text: root.target.error.length > 0
                    ? root.target.error
                    : (root.target.exists
                        ? qsTr("Ya existe un archivo con ese nombre; se creará «%1»").arg(root.target.fileName)
                        : qsTr("Se creará «%1»").arg(root.target.fileName))
                color: root.target.error.length > 0 ? Theme.danger : Theme.fgMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
                wrapMode: Text.WrapAnywhere
                maximumLineCount: 3
                elide: Text.ElideRight
            }

            Row {
                width: parent.width
                spacing: 8
                layoutDirection: Qt.RightToLeft

                Rectangle {
                    width: 110
                    height: Theme.rowHeight
                    radius: Theme.radiusSmall
                    opacity: root.valid ? 1.0 : 0.5
                    color: root.valid && acceptHover.hovered ? Theme.accent : Theme.surfaceActive

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Comprimir")
                        color: root.valid && acceptHover.hovered ? Theme.textOnAccent : Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                    }

                    HoverHandler {
                        id: acceptHover
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: root.valid ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.accept()
                    }
                }

                Rectangle {
                    width: 96
                    height: Theme.rowHeight
                    radius: Theme.radiusSmall
                    color: cancelHover.hovered ? Theme.surfaceHover : "transparent"
                    border.width: Theme.borderWidth
                    border.color: Theme.border

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Cancelar")
                        color: Theme.fg
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize
                    }

                    HoverHandler {
                        id: cancelHover
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.cancel()
                    }
                }
            }
        }
    }
}
