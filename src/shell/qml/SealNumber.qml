// Номер стратагемы в виде небольшой печати (красный оттиск) — единственный «китайский» акцент в карточках.
import QtQuick
import P36

Rectangle {
    id: seal
    property int number: 0
    property int size: 26
    property bool dim: false
    width: Math.max(size, label.implicitWidth + 8); height: size
    radius: 4
    color: dim ? Theme.muted : Theme.seal
    rotation: -2
    Rectangle { // внутренняя рамка оттиска
        anchors.fill: parent; anchors.margins: 2; radius: 3
        color: "transparent"; border.color: Theme.sealInk; border.width: 1; opacity: 0.45
    }
    Text {
        id: label
        anchors.centerIn: parent
        text: seal.number
        font.pixelSize: Math.round(seal.size * 0.5); font.bold: true; font.family: Theme.serif
        color: Theme.sealInk
    }
}
