import QtQuick
import Ooze.Files

Item {
    id: root

    property alias text: input.text
    property string placeholder: qsTr("Filtrar")
    property int controlWidth: 200

    signal accepted()
    signal cancelled()

    function focusInput() {
        input.forceActiveFocus()
    }

    implicitWidth: controlWidth
    implicitHeight: Theme.controlSize
    width: controlWidth
    height: Theme.controlSize

    Rectangle {
        visible: input.activeFocus
        anchors.fill: parent
        anchors.margins: -2
        radius: height / 2
        color: "transparent"
        border.width: 2
        border.color: Theme.accentGlow
    }

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: input.activeFocus ? Theme.cardFillHover : Theme.controlFill
        border.width: input.activeFocus ? 1 : 0
        border.color: Theme.accent

        FileIcon {
            id: searchIcon
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            icon: "edit-find"
            size: 16
            opacity: input.activeFocus ? 1 : 0.65
            tint: input.activeFocus ? Theme.accent : "transparent"
            tintStrength: input.activeFocus ? 100 : 0
        }

        TextInput {
            id: input
            anchors.left: searchIcon.right
            anchors.leftMargin: 8
            anchors.right: clearButton.visible ? clearButton.left : parent.right
            anchors.rightMargin: clearButton.visible ? 0 : 14
            anchors.verticalCenter: parent.verticalCenter
            clip: true
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            selectionColor: Theme.accent
            selectedTextColor: Theme.textOnAccent
            verticalAlignment: TextInput.AlignVCenter
            selectByMouse: true

            onAccepted: root.accepted()
            Keys.onEscapePressed: {
                input.text = ""
                root.cancelled()
            }
        }

        Text {
            anchors.left: searchIcon.right
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text.length === 0
            text: root.placeholder
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }

        IconButton {
            id: clearButton
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text.length > 0
            circle: true
            icon: "edit-clear"
            buttonSize: root.height - 8
            onClicked: {
                input.text = ""
                input.forceActiveFocus()
            }
        }
    }
}
