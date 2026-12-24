pragma ComponentBehavior: Bound

import QtQuick
import Ooze.Files

Window {
    id: root

    property int tab: 0
    property var appStates: []
    property string chooserCategory: ""
    property var chooserItems: []
    property real chooserX: 0
    property real chooserY: 0

    property string query: ""

    readonly property var tabs: [qsTr("Apariencia"), qsTr("Vista"), qsTr("Comportamiento"),
                                 qsTr("Aplicaciones"), qsTr("Avanzado"), qsTr("Acerca de")]
    readonly property var tabIcons: ["preferences-desktop-theme", "view-grid", "preferences-system",
                                     "applications-other", "applications-utilities", "help-about"]
    readonly property var currentFlick: [appearancePage, viewPage, behaviorPage, appsPage,
                                         advancedPage, aboutPage][root.tab]
    readonly property var searchIndex: [
        { label: qsTr("Tema"), tab: 0 }, { label: qsTr("Paleta"), tab: 0 },
        { label: qsTr("Tipografía"), tab: 0 }, { label: qsTr("Tamaño del texto"), tab: 0 },
        { label: qsTr("Cristal"), tab: 0 },
        { label: qsTr("Vista de archivos"), tab: 1 }, { label: qsTr("Densidad"), tab: 1 }, { label: qsTr("Estilo de selección"), tab: 1 },
        { label: qsTr("Estilo de cuadrícula"), tab: 1 }, { label: qsTr("Tamaño de iconos"), tab: 1 },
        { label: qsTr("Miniaturas"), tab: 1 }, { label: qsTr("Panel de información"), tab: 1 },
        { label: qsTr("Idioma"), tab: 2 }, { label: qsTr("Mostrar ocultos"), tab: 2 },
        { label: qsTr("Abrir con un clic"), tab: 2 }, { label: qsTr("Pestañas"), tab: 2 },
        { label: qsTr("Restaurar sesión al iniciar"), tab: 2 }, { label: qsTr("Ventanas"), tab: 2 },
        { label: qsTr("Archivos comprimidos"), tab: 2 },
        { label: qsTr("Aplicaciones predeterminadas"), tab: 3 },
        { label: qsTr("Modo ligero"), tab: 4 }, { label: qsTr("Red"), tab: 4 },
        { label: qsTr("Ubicaciones de red"), tab: 4 }, { label: qsTr("SMB / NFS / SFTP / WebDAV / FTP"), tab: 4 }, { label: qsTr("Terminal"), tab: 4 },
        { label: qsTr("Dependencias opcionales"), tab: 4 }, { label: qsTr("Configuración"), tab: 4 },
        { label: qsTr("Versión"), tab: 5 }, { label: qsTr("Licencia"), tab: 5 }
    ]
    readonly property var searchResults: {
        var text = root.query.trim().toLowerCase()
        if (text.length === 0)
            return []
        var found = []
        for (var i = 0; i < root.searchIndex.length; ++i) {
            if (root.searchIndex[i].label.toLowerCase().indexOf(text) >= 0)
                found.push(root.searchIndex[i])
        }
        return found
    }

    signal closed()

    title: qsTr("Configuración")
    width: 820
    height: 600
    minimumWidth: 580
    minimumHeight: 400
    flags: Qt.Dialog
    color: Theme.bg
    visible: false

    function centerOnParent() {
        var host = root.transientParent
        if (!host)
            return
        root.x = Math.round(host.x + (host.width - root.width) / 2)
        root.y = Math.round(host.y + (host.height - root.height) / 2)
    }

    function open() {
        Palette.refreshChoices()
        root.query = ""
        searchInput.text = ""
        terminalInput.text = App.terminalCommand
        fontInput.text = App.fontFamilySetting
        root.appStates = App.defaultAppStates()
        chooser.visible = false
        root.centerOnParent()
        root.visible = true
        root.raise()
        root.requestActivate()
    }

    function openChooser(state, anchorItem) {
        var entries = []
        var apps = state.apps
        for (var i = 0; i < apps.length; ++i) {
            entries.push({
                appId: apps[i].id,
                label: apps[i].name,
                checked: apps[i].id === state.appId
            })
        }

        var point = anchorItem.mapToItem(surface, 0, anchorItem.height + 2)
        root.chooserCategory = state.id
        root.chooserItems = entries
        root.chooserX = point.x
        root.chooserY = point.y
        chooser.visible = true
    }

    onVisibleChanged: {
        if (!visible)
            root.closed()
    }

    component PageHeader: Column {
        property string title: ""
        property string subtitle: ""

        width: parent.width
        spacing: 4

        Text {
            width: parent.width
            text: parent.title
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize + 8
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }

        Text {
            visible: parent.subtitle.length > 0
            width: parent.width
            text: parent.subtitle
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            wrapMode: Text.WordWrap
        }
    }

    component Section: Column {
        id: section

        property string title: ""
        property string description: ""
        default property alias items: body.data

        width: parent.width
        spacing: 6

        Text {
            width: parent.width
            text: section.title
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize + 1
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }

        Text {
            visible: section.description.length > 0
            width: parent.width
            text: section.description
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
            wrapMode: Text.WordWrap
        }

        Item {
            width: 1
            height: 2
        }

        Rectangle {
            width: parent.width
            height: body.implicitHeight + 2 * Theme.pad + 6
            radius: Theme.radiusCard
            color: Theme.cardFill
            border.width: 1
            border.color: Theme.hairline

            Column {
                id: body

                x: Theme.pad + 8
                y: Theme.pad + 3
                width: parent.width - 2 * (Theme.pad + 8)
                spacing: Theme.pad
            }
        }
    }

    component FieldLabel: Text {
        color: Theme.fg
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
    }

    component Hint: Text {
        width: parent.width
        color: Theme.fgMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize - 1
        wrapMode: Text.WordWrap
    }

    component Divider: Rectangle {
        width: parent.width
        height: 1
        color: Theme.hairline
    }

    component PageView: Flickable {
        default property alias items: column.data

        contentWidth: width
        contentHeight: column.implicitHeight + 2 * Math.round(Theme.pad * 2.8)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: column

            x: Math.round(Theme.pad * 2.8)
            y: Math.round(Theme.pad * 2.4)
            width: Math.max(0, parent.width - 2 * Math.round(Theme.pad * 2.8))
            spacing: Math.round(Theme.pad * 2.2)
        }
    }

    component InfoRow: Item {
        property string label: ""
        property string value: ""

        width: parent.width
        height: Math.max(Theme.rowHeight - 8, valueText.implicitHeight + 4)

        Text {
            width: 176
            anchors.verticalCenter: parent.verticalCenter
            text: parent.label
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }

        Text {
            id: valueText

            x: 184
            width: parent.width - 184
            anchors.verticalCenter: parent.verticalCenter
            text: parent.value
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }
    }

    component LinkRow: Item {
        id: link

        property string label: ""
        property string url: ""

        width: parent.width
        height: Math.max(Theme.rowHeight - 8, linkText.implicitHeight + 4)

        Text {
            width: 176
            anchors.verticalCenter: parent.verticalCenter
            text: link.label
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }

        Text {
            id: linkText

            x: 184
            width: parent.width - 184
            anchors.verticalCenter: parent.verticalCenter
            text: link.url
            color: Theme.accent
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            font.underline: linkHover.hovered
            elide: Text.ElideRight

            HoverHandler {
                id: linkHover
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: Qt.openUrlExternally(link.url)
            }
        }
    }

    component StepButton: Rectangle {
        id: stepButton

        property string text: ""
        property bool active: true

        signal clicked()

        width: 28
        height: Theme.rowHeight - 8
        radius: height / 2
        opacity: stepButton.active ? 1 : 0.4
        color: stepHover.hovered && stepButton.active ? Theme.controlFillHover : Theme.controlFill

        Text {
            anchors.centerIn: parent
            text: stepButton.text
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize + 2
        }

        HoverHandler {
            id: stepHover
        }

        MouseArea {
            anchors.fill: parent
            enabled: stepButton.active
            cursorShape: Qt.PointingHandCursor
            onClicked: stepButton.clicked()
        }
    }

    component StepperOption: Item {
        id: stepper

        property string label: ""
        property string group: ""
        property int from: 9
        property int to: 24
        property string suffix: ""

        readonly property int current: App[stepper.group]

        width: parent.width
        height: Math.max(Theme.rowHeight - 8, 28)

        Text {
            anchors.left: parent.left
            anchors.right: stepControls.left
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: stepper.label
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }

        Row {
            id: stepControls

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            StepButton {
                text: "\u2212"
                active: stepper.current > stepper.from
                onClicked: App[stepper.group] = stepper.current - 1
            }

            Text {
                width: 56
                height: Theme.rowHeight - 8
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: stepper.current + stepper.suffix
                color: Theme.fg
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
            }

            StepButton {
                text: "+"
                active: stepper.current < stepper.to
                onClicked: App[stepper.group] = stepper.current + 1
            }
        }
    }

    component PercentSliderOption: Item {
        id: slider

        property string label: ""
        property string group: ""
        property int from: 0
        property int to: 100

        readonly property int current: App[slider.group]
        readonly property real ratio: (slider.current - slider.from) / Math.max(1, slider.to - slider.from)

        function commit(value) {
            App[slider.group] = Math.max(slider.from, Math.min(slider.to, Math.round(value)))
        }

        width: parent.width
        height: Math.max(Theme.rowHeight, 34)

        Text {
            anchors.left: parent.left
            anchors.right: sliderControls.left
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: slider.label
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }

        Row {
            id: sliderControls

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 12

            Item {
                id: track

                width: 180
                height: 24
                anchors.verticalCenter: parent.verticalCenter
                activeFocusOnTab: true
                Accessible.role: Accessible.Slider
                Accessible.name: slider.label

                Keys.onLeftPressed: slider.commit(slider.current - 1)
                Keys.onRightPressed: slider.commit(slider.current + 1)
                Keys.onDownPressed: slider.commit(slider.current - 1)
                Keys.onUpPressed: slider.commit(slider.current + 1)

                Rectangle {
                    id: rail

                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: 6
                    radius: 3
                    color: Theme.controlFillHover

                    Rectangle {
                        width: Math.max(handle.restSize / 2, slider.ratio * (rail.width - handle.restSize) + handle.restSize / 2)
                        height: parent.height
                        radius: parent.radius
                        color: Theme.accent
                    }
                }

                Rectangle {
                    id: handle

                    readonly property int restSize: 16
                    readonly property int diameter: dragArea.pressed || trackHover.hovered ? 18 : restSize

                    width: diameter
                    height: diameter
                    radius: diameter / 2
                    x: Math.round(restSize / 2 + slider.ratio * (track.width - restSize) - diameter / 2)
                    y: Math.round((track.height - diameter) / 2)
                    color: Theme.accent
                    antialiasing: true

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 2
                        radius: width / 2
                        color: Theme.textOnAccent
                        antialiasing: true
                    }
                }

                HoverHandler {
                    id: trackHover
                }

                MouseArea {
                    id: dragArea

                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    preventStealing: true

                    function setFrom(mouseX) {
                        var usable = Math.max(1, track.width - handle.restSize)
                        var r = Math.max(0, Math.min(1, (mouseX - handle.restSize / 2) / usable))
                        slider.commit(slider.from + r * (slider.to - slider.from))
                    }

                    onPressed: function (mouse) {
                        track.forceActiveFocus()
                        setFrom(mouse.x)
                    }
                    onPositionChanged: function (mouse) {
                        if (pressed)
                            setFrom(mouse.x)
                    }
                }
            }

            Rectangle {
                width: 64
                height: Theme.rowHeight - 8
                anchors.verticalCenter: parent.verticalCenter
                radius: height / 2
                color: Theme.controlFill
                border.width: 1
                border.color: percentInput.activeFocus ? Theme.accent : Theme.hairline

                TextInput {
                    id: percentInput

                    anchors.left: parent.left
                    anchors.right: percentSign.left
                    anchors.rightMargin: 2
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: TextInput.AlignRight
                    color: Theme.fg
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.textOnAccent
                    selectByMouse: true
                    inputMethodHints: Qt.ImhDigitsOnly
                    validator: IntValidator { bottom: 0; top: 999 }
                    text: String(slider.current)
                    Accessible.name: slider.label

                    function apply() {
                        var value = parseInt(text)
                        if (!isNaN(value))
                            slider.commit(value)
                        text = String(slider.current)
                    }

                    onAccepted: {
                        apply()
                        track.forceActiveFocus()
                    }
                    onActiveFocusChanged: {
                        if (!activeFocus)
                            apply()
                    }
                    Connections {
                        target: slider
                        function onCurrentChanged() {
                            if (!percentInput.activeFocus)
                                percentInput.text = String(slider.current)
                        }
                    }
                }

                Text {
                    id: percentSign

                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: "%"
                    color: Theme.fgMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                }
            }
        }
    }

    component ChoiceOption: Item {
        id: option

        property string group: ""
        property string value: ""
        property string label: ""

        readonly property bool checkedValue: App[option.group] === option.value

        width: optionLabel.width + 22
        height: Theme.rowHeight - 14

        Rectangle {
            anchors.fill: parent
            radius: height / 2
            visible: !option.checkedValue && optionMouse.hovered
            color: Theme.controlFillHover
        }

        AccentFill {
            anchors.fill: parent
            radius: height / 2
            visible: option.checkedValue
        }

        Text {
            id: optionLabel
            anchors.centerIn: parent
            width: Math.min(implicitWidth, 170)
            text: option.label
            elide: Text.ElideRight
            color: option.checkedValue ? Theme.fg : Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
            font.weight: option.checkedValue ? Font.DemiBold : Font.Normal
        }

        HoverHandler {
            id: optionMouse
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: App[option.group] = option.value
        }
    }

    component ChoiceRow: Item {
        id: row

        property string label: ""
        property string group: ""
        property var options: []

        width: parent.width
        height: Theme.rowHeight

        Text {
            anchors.left: parent.left
            anchors.right: track.left
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: row.label
            elide: Text.ElideRight
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }

        Rectangle {
            id: track

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: optionRow.implicitWidth + 6
            height: Theme.rowHeight - 8
            radius: height / 2
            color: Theme.controlFill

            Row {
                id: optionRow

                x: 3
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Repeater {
                    model: row.options

                    ChoiceOption {
                        required property var modelData
                        group: row.group
                        value: modelData.value
                        label: modelData.label
                    }
                }
            }
        }
    }

    component ToggleOption: Item {
        id: toggleRow

        property string label: ""
        property string group: ""

        readonly property bool checkedValue: App[toggleRow.group]

        width: parent.width
        height: Math.max(Theme.rowHeight - 8, toggleLabel.implicitHeight + 6)

        Text {
            id: toggleLabel
            anchors.left: parent.left
            anchors.right: toggleSwitch.left
            anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: toggleRow.label
            wrapMode: Text.WordWrap
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }

        Rectangle {
            id: toggleSwitch
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 38
            height: 20
            radius: height / 2
            color: toggleRow.checkedValue ? Theme.accent : Theme.controlFillHover

            Rectangle {
                x: toggleRow.checkedValue ? parent.width - width - 2 : 2
                anchors.verticalCenter: parent.verticalCenter
                width: 16
                height: 16
                radius: 8
                color: toggleRow.checkedValue ? Theme.textOnAccent : Theme.fg
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: App[toggleRow.group] = !App[toggleRow.group]
            }
        }
    }

    component TextField: Rectangle {
        id: field

        property alias text: input.text
        property alias input: input
        property string placeholder: ""

        signal accepted(string value)

        width: parent.width
        height: Theme.rowHeight
        radius: height / 2
        color: Theme.controlFill
        border.width: 1
        border.color: input.activeFocus ? Theme.accent : Theme.hairline

        Text {
            anchors.fill: input
            visible: input.text.length === 0
            verticalAlignment: Text.AlignVCenter
            text: field.placeholder
            color: Theme.fgMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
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

            onAccepted: field.accepted(text)
        }
    }

    component ActionButton: Rectangle {
        id: actionButton

        property string text: ""

        signal clicked()

        width: Math.max(96, actionLabel.implicitWidth + 28)
        height: Theme.rowHeight - 6
        radius: height / 2
        color: actionHover.hovered ? Theme.controlFillHover : Theme.controlFill

        Text {
            id: actionLabel
            anchors.centerIn: parent
            text: actionButton.text
            color: Theme.fg
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize - 1
        }

        HoverHandler {
            id: actionHover
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: actionButton.clicked()
        }
    }

    Shortcut {
        sequence: "Escape"
        enabled: root.visible && !chooser.visible
        onActivated: root.close()
    }

    Shortcut {
        sequence: "Escape"
        enabled: root.visible && chooser.visible
        onActivated: chooser.visible = false
    }

    Item {
        id: surface

        anchors.fill: parent

        Rectangle {
            id: nav

            anchors.top: parent.top
            anchors.bottom: footer.top
            anchors.left: parent.left
            width: 220
            color: Theme.sidebarFill

            Rectangle {
                anchors.right: parent.right
                width: 1
                height: parent.height
                color: Theme.hairline
            }

            Column {
                anchors.fill: parent
                anchors.margins: Theme.pad + 4
                anchors.topMargin: Theme.pad + 8
                spacing: 4

                TextField {
                    id: searchInput

                    placeholder: qsTr("Buscar ajuste")
                    onTextChanged: root.query = text
                }

                Item {
                    width: 1
                    height: 6
                }

                Repeater {
                    model: root.query.trim().length > 0 ? [] : root.tabs

                    delegate: Item {
                        id: tabRow

                        required property int index
                        required property string modelData

                        width: parent.width
                        height: Theme.rowHeight + 4

                        Rectangle {
                            anchors.fill: parent
                            radius: height / 2
                            visible: root.tab !== tabRow.index && tabHover.hovered
                            color: Theme.controlFillHover
                        }

                        AccentFill {
                            anchors.fill: parent
                            radius: height / 2
                            visible: root.tab === tabRow.index
                        }

                        FileIcon {
                            id: tabIcon
                            anchors.left: parent.left
                            anchors.leftMargin: Theme.pad + 4
                            anchors.verticalCenter: parent.verticalCenter
                            icon: root.tabIcons[tabRow.index]
                            size: 16
                            tint: Theme.accent
                            tintStrength: 92
                        }

                        Text {
                            anchors.left: tabIcon.right
                            anchors.leftMargin: 10
                            anchors.right: parent.right
                            anchors.rightMargin: Theme.pad
                            anchors.verticalCenter: parent.verticalCenter
                            text: tabRow.modelData
                            color: Theme.fg
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize
                            font.weight: root.tab === tabRow.index ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                        }

                        HoverHandler {
                            id: tabHover
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.tab = tabRow.index
                        }
                    }
                }

                Repeater {
                    model: root.searchResults

                    delegate: Item {
                        id: resultRow

                        required property var modelData

                        width: parent.width
                        height: Theme.rowHeight + 4

                        Rectangle {
                            anchors.fill: parent
                            radius: height / 2
                            visible: resultHover.hovered
                            color: Theme.controlFillHover
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: Theme.pad + 6
                            anchors.right: resultPage.left
                            anchors.rightMargin: 6
                            anchors.verticalCenter: parent.verticalCenter
                            text: resultRow.modelData.label
                            color: Theme.fg
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize
                            elide: Text.ElideRight
                        }

                        Text {
                            id: resultPage
                            anchors.right: parent.right
                            anchors.rightMargin: Theme.pad
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.tabs[resultRow.modelData.tab]
                            color: Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 2
                        }

                        HoverHandler {
                            id: resultHover
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.tab = resultRow.modelData.tab
                                searchInput.text = ""
                            }
                        }
                    }
                }

                Text {
                    visible: root.query.trim().length > 0 && root.searchResults.length === 0
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    topPadding: Theme.pad
                    text: qsTr("Sin resultados")
                    color: Theme.fgMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize - 1
                }
            }
        }

        Item {
            id: pages

            anchors.top: parent.top
            anchors.bottom: footer.top
            anchors.left: nav.right
            anchors.right: parent.right

            PageView {
                id: appearancePage

                anchors.fill: parent
                visible: root.tab === 0

                PageHeader {
                    title: qsTr("Apariencia")
                    subtitle: qsTr("Tema, colores, tipografía y efectos de la ventana.")
                }

                Section {
                    title: qsTr("Tema y colores")
                    description: qsTr("Elige el esquema claro u oscuro y la paleta de la interfaz.")

                    ChoiceRow {
                        label: qsTr("Tema")
                        group: "themeMode"
                        options: [
                            { label: qsTr("Claro"), value: "light" },
                            { label: qsTr("Oscuro"), value: "dark" },
                            { label: qsTr("Sistema"), value: "system" }
                        ]
                    }

                    FieldLabel {
                        text: qsTr("Paleta")
                    }

                    Flow {
                        id: paletteGrid

                        readonly property int columns: width >= 520 ? 4 : 3
                        readonly property real cardWidth: (width - (columns - 1) * spacing) / columns

                        width: parent.width
                        spacing: 10

                        Repeater {
                            model: Palette.choices

                            delegate: Item {
                                id: paletteCard

                                required property var modelData

                                readonly property bool selected: App.paletteId === modelData.value
                                readonly property var swatch: {
                                    var colors = Theme.dark ? modelData.swatchDark : modelData.swatchLight
                                    if (colors && colors.length === 3)
                                        return colors
                                    if (selected)
                                        return [String(Palette.bg), String(Palette.accent), String(Palette.danger)]
                                    return []
                                }

                                width: paletteGrid.cardWidth
                                height: 62

                                Rectangle {
                                    anchors.fill: parent
                                    radius: 14
                                    visible: !paletteCard.selected
                                    color: paletteHover.hovered ? Theme.cardFillHover : Theme.cardFill
                                    border.width: 1
                                    border.color: Theme.hairline
                                }

                                AccentFill {
                                    anchors.fill: parent
                                    radius: 14
                                    visible: paletteCard.selected
                                }

                                Rectangle {
                                    id: strip

                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 8
                                    height: 24
                                    radius: 9
                                    color: paletteCard.swatch.length === 3 ? paletteCard.swatch[0] : Theme.controlFillHover
                                    border.width: 1
                                    border.color: Theme.hairline

                                    Rectangle {
                                        visible: paletteCard.swatch.length === 3
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.right: parent.right
                                        anchors.rightMargin: 30
                                        width: 14
                                        height: 14
                                        radius: 7
                                        color: paletteCard.swatch.length === 3 ? paletteCard.swatch[1] : "transparent"
                                    }

                                    Rectangle {
                                        visible: paletteCard.swatch.length === 3
                                        anchors.verticalCenter: parent.verticalCenter
                                        anchors.right: parent.right
                                        anchors.rightMargin: 10
                                        width: 14
                                        height: 14
                                        radius: 7
                                        color: paletteCard.swatch.length === 3 ? paletteCard.swatch[2] : "transparent"
                                    }
                                }

                                Text {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.bottom: parent.bottom
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    anchors.bottomMargin: 8
                                    text: paletteCard.modelData.label
                                    elide: Text.ElideRight
                                    color: paletteCard.selected ? Theme.fg : Theme.fgMuted
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.fontSize - 1
                                    font.weight: paletteCard.selected ? Font.DemiBold : Font.Normal
                                }

                                HoverHandler {
                                    id: paletteHover
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: App.paletteId = paletteCard.modelData.value
                                }
                            }
                        }
                    }

                    Row {
                        spacing: 8

                        ActionButton {
                            text: qsTr("Abrir carpeta de paletas")
                            onClicked: App.openThemesFolder()
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: Palette.paletteName
                            color: Theme.fgMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize - 1
                            elide: Text.ElideRight
                            width: 200
                        }
                    }
                }

                Section {
                    title: qsTr("Tipografía")
                    description: qsTr("Familia y tamaño del texto de la interfaz.")

                    FieldLabel {
                        text: qsTr("Familia")
                    }

                    TextField {
                        id: fontInput

                        placeholder: qsTr("Sistema")
                        onAccepted: function (value) { App.fontFamilySetting = value }
                    }

                    Text {
                        width: parent.width
                        text: qsTr("El veloz murciélago hindú comía feliz cardillo y kiwi")
                        elide: Text.ElideRight
                        color: Theme.fg
                        font.family: fontInput.text.length > 0 ? fontInput.text : Theme.fontFamily
                        font.pixelSize: Theme.fontSize + 2
                    }

                    Hint {
                        text: qsTr("Vacío usa la tipografía del sistema. Enter para aplicar.")
                    }

                    Divider {}

                    StepperOption {
                        label: qsTr("Tamaño del texto")
                        group: "fontSizeSetting"
                        from: 9
                        to: 24
                        suffix: " px"
                    }

                    Hint {
                        text: qsTr("No depende de la densidad: la densidad solo cambia los espacios y las alturas.")
                    }
                }

                Section {
                    title: qsTr("Cristal")
                    description: qsTr("Fondo, menús y diálogos translúcidos.")

                    ToggleOption {
                        label: qsTr("Fondo y menús translúcidos")
                        group: "glass"
                    }

                    PercentSliderOption {
                        visible: App.glass
                        label: qsTr("Opacidad del fondo")
                        group: "glassOpacity"
                        from: 30
                        to: 100
                    }

                    Hint {
                        text: qsTr("Hace translúcida la ventana. El desenfoque del fondo lo aplica tu compositor (por ejemplo, el blur de Hyprland).")
                    }
                }
            }

            PageView {
                id: viewPage

                anchors.fill: parent
                visible: root.tab === 1

                PageHeader {
                    title: qsTr("Vista")
                    subtitle: qsTr("Cómo se muestran los archivos y qué paneles aparecen.")
                }

                Section {
                    title: qsTr("Vista de archivos")
                    description: qsTr("Disposición, espacios y tamaño de los elementos.")

                    ChoiceRow {
                        label: qsTr("Vista")
                        group: "viewMode"
                        options: [
                            { label: qsTr("Automático"), value: "auto" },
                            { label: qsTr("Cuadrícula"), value: "grid" },
                            { label: qsTr("Lista"), value: "list" }
                        ]
                    }

                    ChoiceRow {
                        label: qsTr("Estilo de selección")
                        group: "activeStyle"
                        options: [
                            { label: qsTr("Elegante"), value: "elegant" },
                            { label: qsTr("Plano"), value: "flat" },
                            { label: qsTr("Degradado"), value: "gradient" }
                        ]
                    }

                    ChoiceRow {
                        label: qsTr("Densidad")
                        group: "density"
                        options: [
                            { label: qsTr("Compacto"), value: "compact" },
                            { label: qsTr("Normal"), value: "normal" },
                            { label: qsTr("Cómodo"), value: "comfortable" }
                        ]
                    }

                    Hint {
                        text: qsTr("La densidad ajusta los espacios y las alturas. El tamaño del texto se cambia en Apariencia.")
                    }

                    Divider {}

                    ChoiceRow {
                        label: qsTr("Estilo de cuadrícula")
                        group: "gridStyle"
                        options: [
                            { label: qsTr("Tarjetas"), value: "cards" },
                            { label: qsTr("Clásico"), value: "classic" }
                        ]
                    }

                    ChoiceRow {
                        label: qsTr("Tamaño de iconos")
                        group: "iconSize"
                        options: [
                            { label: qsTr("Pequeños"), value: "small" },
                            { label: qsTr("Normales"), value: "normal" },
                            { label: qsTr("Grandes"), value: "large" },
                            { label: qsTr("Muy grandes"), value: "huge" }
                        ]
                    }
                }

                Section {
                    title: qsTr("Paneles")
                    description: qsTr("Información adicional junto a los archivos.")

                    ToggleOption {
                        label: qsTr("Miniaturas")
                        group: "thumbnails"
                    }

                    ToggleOption {
                        label: qsTr("Panel de información")
                        group: "infoPanel"
                    }
                }
            }

            PageView {
                id: behaviorPage

                anchors.fill: parent
                visible: root.tab === 2

                PageHeader {
                    title: qsTr("Comportamiento")
                    subtitle: qsTr("Idioma, archivos, pestañas y ventanas.")
                }

                Section {
                    title: qsTr("Idioma")

                    ChoiceRow {
                        label: qsTr("Idioma de la interfaz")
                        group: "language"
                        options: [
                            { label: qsTr("Sistema"), value: "system" },
                            { label: "Español", value: "es" },
                            { label: "English", value: "en" }
                        ]
                    }
                }

                Section {
                    title: qsTr("Archivos")
                    description: qsTr("Qué se muestra y cómo se abren los elementos.")

                    ToggleOption {
                        label: qsTr("Mostrar ocultos")
                        group: "showHidden"
                    }

                    ToggleOption {
                        label: qsTr("Abrir con un clic")
                        group: "singleClickOpen"
                    }
                }

                Section {
                    title: qsTr("Pestañas")

                    ToggleOption {
                        label: qsTr("Restaurar sesión al iniciar")
                        group: "restoreSession"
                    }

                    ToggleOption {
                        label: qsTr("Mostrar siempre la barra")
                        group: "alwaysShowTabBar"
                    }

                    Hint {
                        text: qsTr("La sesión guarda hasta 16 pestañas. Las rutas que ya no existan se omiten al restaurar.")
                    }
                }

                Section {
                    title: qsTr("Ventanas")

                    ToggleOption {
                        label: qsTr("Reutilizar la ventana abierta")
                        group: "singleInstance"
                    }

                    Hint {
                        text: qsTr("Si lo desactivas (valor por defecto), cada lanzamiento abre una ventana nueva. También puedes usar Ctrl+N. Las ventanas adicionales no guardan cambios de configuración.")
                    }
                }

                Section {
                    title: qsTr("Archivos comprimidos")

                    ToggleOption {
                        label: qsTr("Abrir archivos comprimidos dentro de Ooze")
                        group: "openArchivesInside"
                    }

                    Hint {
                        text: qsTr("Al abrir un .zip, .rar, .7z o .tar se navega por su contenido sin extraerlo. Si lo desactivas se usa la aplicación predeterminada del sistema.")
                    }
                }
            }

            PageView {
                id: appsPage

                anchors.fill: parent
                visible: root.tab === 3

                PageHeader {
                    title: qsTr("Aplicaciones")
                    subtitle: qsTr("Qué aplicación abre cada tipo de archivo.")
                }

                Section {
                    title: qsTr("Aplicaciones predeterminadas")
                    description: qsTr("La preferencia se guarda en tu mimeapps.list y la comparten el resto de aplicaciones.")

                    Repeater {
                        model: root.appStates

                        delegate: Row {
                            id: appRow

                            required property var modelData

                            spacing: Theme.pad

                            Text {
                                width: 200
                                height: Theme.rowHeight - 4
                                verticalAlignment: Text.AlignVCenter
                                text: appRow.modelData.label
                                color: Theme.fg
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                id: appButton

                                readonly property bool usable: appRow.modelData.apps.length > 0

                                width: 240
                                height: Theme.rowHeight - 4
                                radius: height / 2
                                color: appHover.hovered && usable ? Theme.controlFillHover : Theme.controlFill
                                opacity: usable ? 1 : 0.6

                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: 10
                                    anchors.right: arrow.left
                                    anchors.rightMargin: 6
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: appRow.modelData.appName.length > 0
                                        ? appRow.modelData.appName
                                        : (appButton.usable ? qsTr("Sin predeterminada")
                                                            : qsTr("Sin aplicaciones"))
                                    color: Theme.fg
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.fontSize
                                    elide: Text.ElideRight
                                }

                                Text {
                                    id: arrow

                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "▾"
                                    color: Theme.fgMuted
                                    font.pixelSize: Theme.fontSize
                                }

                                HoverHandler {
                                    id: appHover
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    enabled: appButton.usable
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.openChooser(appRow.modelData, appButton)
                                }
                            }
                        }
                    }
                }
            }

            PageView {
                id: advancedPage

                anchors.fill: parent
                visible: root.tab === 4

                PageHeader {
                    title: qsTr("Avanzado")
                    subtitle: qsTr("Rendimiento, terminal, dependencias y archivos de configuración.")
                }

                Section {
                    title: qsTr("Rendimiento")
                    description: qsTr("Ahorro de memoria a costa de más CPU al desplazar.")

                    ToggleOption {
                        label: qsTr("Modo ligero")
                        group: "lightweight"
                    }

                    Hint {
                        text: qsTr("Dibuja la interfaz por software para ahorrar memoria (unos 70 MB con controladores NVIDIA). Requiere reiniciar Ooze Files.")
                    }
                }

                Section {
                    title: qsTr("Red")
                    description: qsTr("Módulo opcional para conectar a servidores SMB, NFS, SFTP, WebDAV y FTP.")

                    ToggleOption {
                        label: qsTr("Ubicaciones de red")
                        group: "networkSetting"
                    }

                    Hint {
                        text: qsTr("Desactivado, el módulo no se carga ni ejecuta nada. Usa GVfs (el programa «gio»). Requiere reiniciar Ooze Files.")
                    }

                    Hint {
                        visible: App.networkProblem.length > 0
                        color: Theme.danger
                        text: App.networkProblem
                    }

                    Hint {
                        visible: App.networkRestartNeeded
                        color: Theme.fg
                        text: App.networkSetting
                            ? qsTr("Reinicia para activar el módulo.")
                            : qsTr("Reinicia para desactivar el módulo.")
                    }

                    ActionButton {
                        visible: App.networkRestartNeeded
                        text: qsTr("Reiniciar ahora")
                        onClicked: App.restartApplication()
                    }
                }

                Section {
                    title: qsTr("Terminal")
                    description: qsTr("Programa que se usa para «Abrir terminal aquí» y «Ejecutar en terminal».")

                    TextField {
                        id: terminalInput

                        onAccepted: function (value) { App.terminalCommand = value }
                    }

                    Hint {
                        text: qsTr("Se aplica al confirmar con Enter")
                    }
                }

                Section {
                    title: qsTr("Dependencias opcionales")
                    description: qsTr("Ooze Files funciona sin ellas, pero estas herramientas añaden miniaturas y vistas previas.")

                    Repeater {
                        model: Tools.optional

                        delegate: Row {
                            id: dependencyRow

                            required property var modelData

                            spacing: Theme.pad

                            Text {
                                width: 110
                                anchors.verticalCenter: parent.verticalCenter
                                text: dependencyRow.modelData.label
                                color: Theme.fg
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize
                            }

                            Text {
                                width: 200
                                anchors.verticalCenter: parent.verticalCenter
                                text: dependencyRow.modelData.found
                                    ? qsTr("Instalado")
                                    : qsTr("Falta · instala %1").arg(dependencyRow.modelData.package)
                                color: dependencyRow.modelData.found ? Theme.fgMuted : Theme.danger
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 1
                                elide: Text.ElideRight
                            }

                            Text {
                                width: Math.max(0, parent.width - 310 - 2 * Theme.pad)
                                anchors.verticalCenter: parent.verticalCenter
                                text: dependencyRow.modelData.purpose
                                color: Theme.fgMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize - 1
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
                Section {
                    title: qsTr("Configuración")
                    description: qsTr("La configuración se guarda en un archivo JSON legible y editable a mano.")

                    Row {
                        spacing: 8

                        ActionButton {
                            text: qsTr("Abrir config.json")
                            onClicked: App.openConfigFile()
                        }

                        ActionButton {
                            text: qsTr("Mostrar carpeta")
                            onClicked: App.openConfigFolder()
                        }
                    }
                }
            }

            PageView {
                id: aboutPage

                anchors.fill: parent
                visible: root.tab === 5

                PageHeader {
                    title: qsTr("Acerca de")
                    subtitle: qsTr("Información sobre esta aplicación.")
                }

                Section {
                    title: qsTr("Ooze Files")
                    description: qsTr("Administrador de archivos minimalista para Wayland.")

                    InfoRow {
                        label: qsTr("Versión")
                        value: App.version
                    }

                    InfoRow {
                        label: qsTr("Licencia")
                        value: "GPL-3.0-or-later"
                    }
                }

                Section {
                    title: qsTr("Proyecto")
                    description: qsTr("Código fuente, avisos de errores y sugerencias.")

                    LinkRow {
                        label: qsTr("Repositorio")
                        url: App.homepage
                    }

                    LinkRow {
                        label: qsTr("Errores y sugerencias")
                        url: App.homepage + "/issues"
                    }
                }
            }

            ScrollIndicator {
                autoHide: true
                flickable: root.currentFlick
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.margins: 2
            }
        }

        Rectangle {
            id: footer

            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: Theme.rowHeight + Theme.pad + 4
            color: Theme.bg

            Rectangle {
                anchors.top: parent.top
                width: parent.width
                height: 1
                color: Theme.hairline
            }

            ActionButton {
                anchors.right: parent.right
                anchors.rightMargin: Theme.pad + 6
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Cerrar")
                onClicked: root.close()
            }
        }

        MouseArea {
            anchors.fill: parent
            z: 100
            visible: chooser.visible
            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
            hoverEnabled: true
            onWheel: function (wheel) { wheel.accepted = true }
            onClicked: chooser.visible = false
        }

        PopupMenu {
            id: chooser

            z: 101
            boundsWidth: surface.width
            boundsHeight: surface.height
            menuWidth: 240
            items: root.chooserItems
            x: Math.max(edgeMargin, Math.min(surface.width - width - edgeMargin, root.chooserX))
            y: Math.max(edgeMargin, Math.min(surface.height - height - edgeMargin, root.chooserY))

            onTriggeredItem: function (item) {
                if (item.appId !== undefined && App.setDefaultApp(root.chooserCategory, item.appId))
                    root.appStates = App.defaultAppStates()
            }
            onClosed: chooser.visible = false
        }
    }
}
