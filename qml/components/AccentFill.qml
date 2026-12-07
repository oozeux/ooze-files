import QtQuick
import Ooze.Files

Rectangle {
    id: root

    gradient: Gradient {
        GradientStop { position: 0.0; color: Theme.accentFillTop }
        GradientStop { position: 1.0; color: Theme.accentFillBottom }
    }
    border.width: 1
    border.color: Theme.accentRing
}
