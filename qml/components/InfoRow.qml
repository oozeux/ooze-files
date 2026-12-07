import QtQuick
import Ooze.Files

Item {
    id: root

    property string label: ""
    property string value: ""

    width: parent ? parent.width : 0
    implicitHeight: Math.max(labelText.implicitHeight, valueText.implicitHeight)
    height: implicitHeight

    Text {
        id: labelText

        anchors.left: parent.left
        anchors.top: parent.top
        text: root.label
        color: Theme.fgMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize - 1
    }

    Text {
        id: valueText

        anchors.left: labelText.right
        anchors.leftMargin: Theme.pad
        anchors.right: parent.right
        anchors.top: parent.top
        text: root.value
        horizontalAlignment: Text.AlignRight
        color: Theme.fg
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize - 1
        wrapMode: Text.WrapAnywhere
    }
}
