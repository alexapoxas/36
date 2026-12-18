// Короткая подсказка внизу экрана: тёмная «пилюля» (в тёмной теме — светлая).
import QtQuick
import P36

Rectangle {
    id: toast
    function show(text) { label.text = text; opacity = 1; timer.restart() }
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom; anchors.bottomMargin: 90 + (1 - opacity) * 12
    width: Math.min(parent.width - 2 * Theme.pad, label.implicitWidth + 2 * Theme.pad + 6)
    height: label.implicitHeight + 2 * Theme.gap
    radius: Math.min(height / 2, 22)
    color: Theme.ink
    opacity: 0
    visible: opacity > 0
    z: 100
    Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }
    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, toast.parent.width - 4 * Theme.pad)
        wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
        color: Theme.paper; font.pixelSize: Theme.fontBody - 1
    }
    MouseArea { anchors.fill: parent; onClicked: toast.opacity = 0 }
    Timer { id: timer; interval: 3500; onTriggered: toast.opacity = 0 }
}
