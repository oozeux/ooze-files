import QtQuick
import Ooze.Files

Item {
    id: root

    property bool credentialsOnly: false
    property string problem: ""
    property bool saveLocation: true
    property bool knownLocation: false
    property bool rememberPassword: true
    property bool showResults: false

    // La contraseña solo se puede recordar si hay llavero y la ubicación queda guardada en la barra lateral.
    readonly property bool canRemember: App.networkSecretsAvailable && (root.saveLocation || root.knownLocation)

    anchors.fill: parent
    visible: false
    z: 300

    function open(url, needsCredentials, keepUser) {
        root.credentialsOnly = needsCredentials === true
        root.problem = ""
        root.showResults = false
        addressInput.text = url
        userInput.text = keepUser === true ? App.networkUserFor(url) : ""
        passwordInput.text = ""
        nameInput.text = ""
        var known = false
        var items = App.networkItems
        for (var i = 0; i < items.length; ++i) {
            if (items[i].saved && items[i].url === url)
                known = true
        }
        root.knownLocation = known
        root.saveLocation = !known
        root.rememberPassword = true
        root.visible = true
        if (root.credentialsOnly && userInput.text.length > 0)
            passwordInput.forceActiveFocus()
        else if (root.credentialsOnly)
            userInput.forceActiveFocus()
        else
            addressInput.forceActiveFocus()
    }
    function clear() {
        passwordInput.text = ""
        root.showResults = false
        root.visible = false
    }
    function pick(url) {
        addressInput.text = url
        root.problem = ""
        userInput.forceActiveFocus()
    }
    function search() {
        root.showResults = true
        App.discoverNetwork()
    }

    function accept() {
        var check = App.checkNetworkUrl(addressInput.text)
        if (check.error.length > 0) {
            root.problem = check.error
            addressInput.forceActiveFocus()
            return
        }
        App.connectNetwork(check.url, userInput.text, passwordInput.text, root.saveLocation, nameInput.text,
                           root.canRemember && root.rememberPassword)
        root.clear()
    }

    function cancel() {
        root.clear()
    }

    component Field: Rectangle {
        id: field

        property alias text: input.text
        property alias input: input
        property string placeholder: ""
        property bool secret: false
        property Item next: null

        signal accepted()

        width: parent.width
        height: Theme.rowHeight
        radius: height / 2
        color: Theme.controlFill
        border.width: 1
        border.color: input.activeFocus ? Theme.accent : Theme.hairline

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text.length === 0
            text: field.placeholder
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }

        TextInput {
            id: input

            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            selectionColor: Theme.accent
            selectedTextColor: Theme.textOnAccent
            selectByMouse: true
            echoMode: field.secret ? TextInput.Password : TextInput.Normal
            KeyNavigation.tab: field.next
            onAccepted: field.accepted()
            Keys.onEscapePressed: root.cancel()
        }
    }

    component SwitchRow: Item {
        id: switchRow

        property string label: ""
        property bool checked: false
        signal toggled()

        width: parent.width
        height: Theme.rowHeight - 8

        Text {
            anchors.left: parent.left
            anchors.right: knob.left
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: switchRow.label
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }

        Rectangle {
            id: knob

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 38
            height: 20
            radius: height / 2
            color: switchRow.checked ? Theme.accent : Theme.controlFillHover

            Rectangle {
                x: switchRow.checked ? parent.width - width - 2 : 2
                anchors.verticalCenter: parent.verticalCenter
                width: 16
                height: 16
                radius: 8
                color: switchRow.checked ? Theme.textOnAccent : Theme.fg
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: switchRow.toggled()
            }
        }
    }

    component Label: Text {
        width: parent.width
        color: Theme.fgMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize - 1
        wrapMode: Text.WordWrap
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
            anchors.margins: Theme.pad + 4
            spacing: Theme.pad

            Text {
                width: parent.width
                text: root.credentialsOnly ? qsTr("Se necesitan credenciales") : qsTr("Conectar a un servidor")
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize + 2
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Label {
                text: root.credentialsOnly
                    ? qsTr("El servidor ha rechazado el acceso. Indica usuario y contraseña.")
                    : qsTr("smb://servidor/recurso · nfs://servidor/ruta · sftp://servidor · dav://servidor/ruta · davs:// · ftp://servidor")
            }

            Field {
                id: addressInput

                placeholder: qsTr("Dirección del servidor")
                onAccepted: userInput.forceActiveFocus()
                next: userInput.input
            }

            Field {
                id: userInput

                placeholder: qsTr("Usuario (opcional)")
                onAccepted: passwordInput.forceActiveFocus()
                next: passwordInput.input
            }

            Field {
                id: passwordInput

                placeholder: qsTr("Contraseña (opcional)")
                secret: true
                onAccepted: root.accept()
                next: nameInput.input
            }

            Field {
                id: nameInput

                visible: root.saveLocation && !root.credentialsOnly
                placeholder: qsTr("Nombre en la barra lateral (opcional)")
                onAccepted: root.accept()
                next: addressInput.input
            }

            SwitchRow {
                visible: !root.credentialsOnly
                label: qsTr("Mostrar en la barra lateral")
                checked: root.saveLocation
                onToggled: root.saveLocation = !root.saveLocation
            }

            SwitchRow {
                visible: root.canRemember
                label: qsTr("Recordar contraseña en el llavero del sistema")
                checked: root.rememberPassword
                onToggled: root.rememberPassword = !root.rememberPassword
            }

            Label {
                visible: !App.networkSecretsAvailable && passwordInput.text.length > 0
                text: qsTr("La contraseña no se recordará: falta «secret-tool» (libsecret) y un llavero del sistema.")
            }

            Column {
                id: results

                visible: root.showResults && !root.credentialsOnly
                width: parent.width
                spacing: 4

                Label {
                    text: App.networkDiscovering ? qsTr("Buscando equipos en la red…")
                        : App.networkDiscoveryError.length > 0 ? App.networkDiscoveryError
                        : App.networkDiscovered.length > 0 ? qsTr("Equipos encontrados")
                        : qsTr("No se encontró ningún equipo. Puedes escribir la dirección a mano.")
                    color: !App.networkDiscovering && App.networkDiscoveryError.length > 0 ? Theme.danger : Theme.fgMuted
                }

                ListView {
                    id: resultList

                    readonly property int rowH: Theme.rowHeight - 6

                    width: parent.width
                    height: Math.min(count, 4) * rowH
                    visible: count > 0
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: App.networkDiscovered

                    delegate: Rectangle {
                        id: found

                        required property var modelData

                        width: ListView.view.width
                        height: resultList.rowH
                        radius: height / 2
                        color: foundArea.containsMouse ? Theme.accentSoft : "transparent"

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 14
                            anchors.right: protocol.left
                            anchors.rightMargin: Theme.pad
                            anchors.verticalCenter: parent.verticalCenter
                            text: found.modelData.name
                            color: Theme.fg
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize
                            elide: Text.ElideRight
                        }

                        Text {
                            id: protocol

                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            anchors.verticalCenter: parent.verticalCenter
                            text: found.modelData.scheme
                            color: Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 2
                        }

                        MouseArea {
                            id: foundArea

                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.pick(found.modelData.url)
                        }
                    }
                }
            }

            Text {
                visible: root.problem.length > 0
                width: parent.width
                text: root.problem
                color: Theme.danger
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize - 1
                wrapMode: Text.WordWrap
            }

            Row {
                width: parent.width
                spacing: 8
                layoutDirection: Qt.RightToLeft

                PillButton {
                    primary: true
                    width: Math.max(104, implicitWidth)
                    text: qsTr("Conectar")
                    onClicked: root.accept()
                }

                PillButton {
                    width: Math.max(96, implicitWidth)
                    text: qsTr("Cancelar")
                    onClicked: root.cancel()
                }
                PillButton {
                    visible: !root.credentialsOnly
                    enabled: !App.networkDiscovering
                    width: Math.max(96, implicitWidth)
                    text: qsTr("Buscar en la red")
                    onClicked: root.search()
                }
            }
        }
    }
}
