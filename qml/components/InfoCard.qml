import QtQuick
import Ooze.Files

Rectangle {
    id: root

    property string title: ""
    default property alias content: body.data

    readonly property int inner: Theme.pad + 2

    implicitHeight: column.implicitHeight + 2 * inner
    radius: Theme.radiusCard
    color: Theme.cardFill
    border.width: 1
    border.color: Theme.hairline

    Column {
        id: column

        x: root.inner
        y: root.inner
        width: root.width - 2 * root.inner
        spacing: Theme.pad

        Text {
            visible: root.title.length > 0
            width: parent.width
            text: root.title
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 3
            font.bold: true
            font.letterSpacing: 0.8
            font.capitalization: Font.AllUppercase
            elide: Text.ElideRight
        }

        Column {
            id: body

            width: parent.width
            spacing: Theme.pad - 1
        }
    }
}
