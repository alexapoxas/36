// Короткая подсказка внизу экрана.
import QtQuick
import P36

Rectangle {
    id: toast
    function show(text) { label.text = text; opacity = 1; timer.restart() }
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom; anchors.bottomMargin: 90
    width: Math.min(parent.width - 2 * Theme.pad, label.implicitWidth + 2 * Theme.pad)
    height: label.implicitHeight + 2 * Theme.gap
    radius: Theme.radius
    color: Theme.ink
    opacity: 0
    visible: opacity > 0
    z: 100
    Behavior on opacity { NumberAnimation { duration: 200 } }
    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, toast.parent.width - 4 * Theme.pad)
        wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
        color: Theme.card; font.pixelSize: Theme.fontBody
    }
    MouseArea { anchors.fill: parent; onClicked: toast.opacity = 0 }
    Timer { id: timer; interval: 3500; onTriggered: toast.opacity = 0 }
}
