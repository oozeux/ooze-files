import QtQuick
import Ooze.Files

Rectangle {
    id: root

    property string text: ""

    implicitWidth: label.implicitWidth + 20
    implicitHeight: label.implicitHeight + 8
    width: implicitWidth
    height: implicitHeight
    radius: height / 2
    color: Theme.controlFill

    Text {
        id: label

        anchors.centerIn: parent
        text: root.text
        color: Theme.fg
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize - 2
    }
}
