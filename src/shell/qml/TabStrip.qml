// Вкладки-переключатель: светлая «пилюля» под выбранной вкладкой плавно переезжает.
// Закрытая вкладка приглушена; нажатие на неё показывает подсказку.
import QtQuick
import QtQuick.Controls.Basic
import P36

Item {
    id: strip
    // [{ title, enabled, hint }]
    property var tabs: []
    property int currentIndex: 0
    property bool large: false
    readonly property real inset: 4
    height: (large ? 60 : Theme.touch) + 2 * Theme.gap * (large ? 0.5 : 0.66)

    Rectangle {
        id: track
        anchors.fill: parent
        anchors.leftMargin: Theme.pad; anchors.rightMargin: Theme.pad
        anchors.topMargin: strip.large ? Theme.gap / 2 : Theme.gap * 0.66
        anchors.bottomMargin: anchors.topMargin
        radius: height / 2
        color: Theme.paperDeep
        border.color: Theme.line
        readonly property real cell: (width - 2 * strip.inset) / Math.max(1, strip.tabs.length)

        Card { // выбранная вкладка
            x: strip.inset + strip.currentIndex * track.cell
            y: strip.inset
            width: track.cell; height: track.height - 2 * strip.inset
            radius: height / 2
            Behavior on x { NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic } }
        }
        Row {
            x: strip.inset; y: strip.inset
            Repeater {
                model: strip.tabs
                delegate: Item {
                    width: track.cell; height: track.height - 2 * strip.inset
                    readonly property bool locked: modelData.enabled === false
                    Row {
                        anchors.centerIn: parent
                        spacing: 4
                        LineIcon { visible: parent.parent.locked; name: "lock"; size: 14; stroke: 1.8
                            color: Theme.muted; anchors.verticalCenter: parent.verticalCenter }
                        Text {
                            width: Math.min(implicitWidth, track.cell - 16 - (parent.parent.locked ? 18 : 0))
                            height: track.height - 2 * strip.inset - 4
                            text: modelData.title; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            fontSizeMode: Text.Fit; minimumPixelSize: Theme.fontTiny
                            font.pixelSize: strip.large ? Theme.fontBody : Theme.fontSmall + 1
                            font.bold: index === strip.currentIndex
                            color: parent.parent.locked ? Theme.muted
                                 : (index === strip.currentIndex ? Theme.ink : Theme.inkSoft)
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (modelData.enabled === false) ApplicationWindow.window.showToast(modelData.hint || "")
                            else strip.currentIndex = index
                        }
                    }
                }
            }
        }
    }
}
