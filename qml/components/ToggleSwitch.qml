import QtQuick
import Ooze.Files

Item {
    id: root

    property bool checked: false
    property string label: ""

    signal toggled(bool value)

    implicitWidth: 38
    implicitHeight: 20
    width: implicitWidth
    height: implicitHeight
    opacity: enabled ? 1 : 0.4

    Accessible.role: Accessible.CheckBox
    Accessible.name: root.label
    Accessible.checked: root.checked
    Accessible.onToggleAction: root.toggled(!root.checked)

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.checked ? Theme.accent : Theme.controlFillHover

        Rectangle {
            x: root.checked ? parent.width - width - 2 : 2
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            radius: 8
            color: root.checked ? Theme.textOnAccent : Theme.fg

            Behavior on x {
                NumberAnimation { duration: 90 }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled(!root.checked)
    }
}
