import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    id: root
    anchors.fill: parent
    spacing: Kirigami.Units.smallSpacing

    property int cfg_IconStyles: 13
    property int cfg_IconCount: 0
    property int cfg_SkullCount: 0
    property int cfg_SpeedPixelsPerSecond: 0
    property int cfg_SpeedPercent: 0
    property bool cfg_RandomizeSpeed: true
    property int cfg_MinimumSpeedPixelsPerSecond: 20
    property int cfg_MaximumSpeedPixelsPerSecond: 500
    property int cfg_SizePercent: 100
    property bool cfg_RandomizeSize: true
    property int cfg_MinimumSizePercent: 10
    property int cfg_MaximumSizePercent: 200
    property string cfg_Multicolor: ""
    property int cfg_ColorMode: -1
    property int cfg_BackgroundMode: 0
    property color cfg_BackgroundColor: "#000000"
    property string cfg_BackgroundImage: ""
    property string cfg_IconColor: ""
    property color cfg_SkullColor: "#ff5b70"

    Item {
        Layout.fillWidth: true
        implicitHeight: tabs.implicitHeight

        Controls.TabBar {
            id: tabs
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            width: implicitWidth

            Controls.TabButton { text: qsTr("Motion") }
            Controls.TabButton { text: qsTr("Styles") }
            Controls.TabButton { text: qsTr("Colors") }
            Controls.TabButton { text: qsTr("Background") }
        }
    }

    StackLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 300
        Layout.alignment: Qt.AlignTop
        currentIndex: tabs.currentIndex

        Kirigami.FormLayout {
            Layout.alignment: Qt.AlignTop

            Controls.SpinBox {
                id: count
                Kirigami.FormData.label: qsTr("Icons on screen")
                from: 1
                to: 150
                value: root.cfg_IconCount || root.cfg_SkullCount || 60
                onValueModified: root.cfg_IconCount = value
                editable: true
            }
            Controls.SpinBox {
                id: speed
                Kirigami.FormData.label: qsTr("Speed (px/s)")
                enabled: !root.cfg_RandomizeSpeed
                from: 1
                to: 3000
                value: root.cfg_SpeedPixelsPerSecond ||
                    (root.cfg_SpeedPercent > 0 ? Math.round(root.cfg_SpeedPercent * 1.5) : 450)
                onValueModified: root.cfg_SpeedPixelsPerSecond = value
                editable: true
            }
            Controls.CheckBox {
                text: qsTr("Randomize each icon’s speed")
                checked: root.cfg_RandomizeSpeed
                onToggled: root.cfg_RandomizeSpeed = checked
            }
            Controls.SpinBox {
                Kirigami.FormData.label: qsTr("Minimum speed (px/s)")
                enabled: root.cfg_RandomizeSpeed
                from: 1
                to: 3000
                value: root.cfg_MinimumSpeedPixelsPerSecond
                onValueModified: {
                    root.cfg_MinimumSpeedPixelsPerSecond = value
                    if (value > root.cfg_MaximumSpeedPixelsPerSecond)
                        root.cfg_MaximumSpeedPixelsPerSecond = value
                }
                editable: true
            }
            Controls.SpinBox {
                Kirigami.FormData.label: qsTr("Maximum speed (px/s)")
                enabled: root.cfg_RandomizeSpeed
                from: 1
                to: 3000
                value: root.cfg_MaximumSpeedPixelsPerSecond
                onValueModified: {
                    root.cfg_MaximumSpeedPixelsPerSecond = value
                    if (value < root.cfg_MinimumSpeedPixelsPerSecond)
                        root.cfg_MinimumSpeedPixelsPerSecond = value
                }
                editable: true
            }
            Controls.SpinBox {
                Kirigami.FormData.label: qsTr("Icon size (%)")
                enabled: !root.cfg_RandomizeSize
                from: 10
                to: 300
                value: root.cfg_SizePercent
                onValueModified: root.cfg_SizePercent = value
                editable: true
            }
            Controls.CheckBox {
                text: qsTr("Randomize each icon’s size")
                checked: root.cfg_RandomizeSize
                onToggled: root.cfg_RandomizeSize = checked
            }
            Controls.SpinBox {
                Kirigami.FormData.label: qsTr("Minimum size (%)")
                enabled: root.cfg_RandomizeSize
                from: 10
                to: 300
                value: root.cfg_MinimumSizePercent
                onValueModified: {
                    root.cfg_MinimumSizePercent = value
                    if (value > root.cfg_MaximumSizePercent)
                        root.cfg_MaximumSizePercent = value
                }
                editable: true
            }
            Controls.SpinBox {
                Kirigami.FormData.label: qsTr("Maximum size (%)")
                enabled: root.cfg_RandomizeSize
                from: 10
                to: 300
                value: root.cfg_MaximumSizePercent
                onValueModified: {
                    root.cfg_MaximumSizePercent = value
                    if (value < root.cfg_MinimumSizePercent)
                        root.cfg_MinimumSizePercent = value
                }
                editable: true
            }
        }

        Controls.ScrollView {
            id: stylesScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            contentWidth: availableWidth

            ColumnLayout {
                id: stylesList
                width: Math.min(implicitWidth, stylesScroll.availableWidth)
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: [qsTr("Skull and crossbones"), qsTr("Skull"), qsTr("Anarchy symbol"),
                        qsTr("Flat-top lightning bolt"), qsTr("X and O"), qsTr("Flags"),
                        qsTr("Matrix-style symbols"), qsTr("Smiley face"),
                        qsTr("Pirate smiley (eyepatch)")]

                    delegate: Controls.CheckBox {
                        required property int index
                        required property string modelData
                        Layout.fillWidth: true
                        readonly property int bit: 1 << index
                        text: modelData
                        checked: ((root.cfg_IconStyles || 13) & bit) !== 0
                        enabled: !checked || (root.cfg_IconStyles || 13) !== bit
                        onToggled: {
                            const mask = root.cfg_IconStyles || 13
                            const next = checked ? (mask | bit) : (mask & ~bit)
                            if (next)
                                root.cfg_IconStyles = next
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }

        Kirigami.FormLayout {
            Layout.alignment: Qt.AlignTop

            Controls.ComboBox {
                id: colorMode
                Kirigami.FormData.label: qsTr("Color mode")
                model: [qsTr("Multicolor"), qsTr("Single color"), qsTr("Color cycle"), qsTr("Pride rainbow"), qsTr("Pride flags (random)")]
                currentIndex: root.cfg_ColorMode < 0 ?
                    (root.cfg_Multicolor === "" ? 2 : (root.cfg_Multicolor === "false" || root.cfg_Multicolor === "0" ? 1 : 0)) :
                    root.cfg_ColorMode
                onActivated: index => root.cfg_ColorMode = index
            }
            Controls.Button {
                Kirigami.FormData.label: qsTr("Selected color")
                enabled: colorMode.currentIndex === 1
                text: root.cfg_IconColor || root.cfg_SkullColor.toString()
                onClicked: picker.choose("cfg_IconColor", text)
            }
        }

        Kirigami.FormLayout {
            Layout.alignment: Qt.AlignTop

            Controls.ComboBox {
                id: backgroundMode
                Kirigami.FormData.label: qsTr("Background")
                model: [qsTr("Solid color"), qsTr("Random colors"), qsTr("Image")]
                currentIndex: root.cfg_BackgroundMode
                onActivated: index => root.cfg_BackgroundMode = index
            }
            Controls.Button {
                Kirigami.FormData.label: qsTr("Background color")
                enabled: backgroundMode.currentIndex === 0
                text: root.cfg_BackgroundColor.toString()
                onClicked: picker.choose("cfg_BackgroundColor")
            }
            Controls.Button {
                Kirigami.FormData.label: qsTr("Background image")
                enabled: backgroundMode.currentIndex === 2
                text: root.cfg_BackgroundImage ? root.cfg_BackgroundImage.split("/").pop() : qsTr("Choose image…")
                onClicked: filePicker.open()
            }
        }
    }

    FileDialog {
        id: filePicker
        title: qsTr("Select Background Image")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp *.svg *.tif *.tiff)"),
            qsTr("All files (*)")]
        onAccepted: root.cfg_BackgroundImage = selectedFile.toString()
    }
    ColorDialog {
        id: picker
        property string setting

        function choose(name, initialColor) {
            setting = name
            selectedColor = initialColor ?? root[name]
            open()
        }

        onAccepted: root[setting] = setting === "cfg_IconColor" ? selectedColor.toString() : selectedColor
    }
}
