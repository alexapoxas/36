// Картинка или заглушка. Заглушка — рамка с подписью (номер), без текста бренда.
import QtQuick
import P36

Rectangle {
    id: box
    property string source: ""
    property string label: ""
    property bool dim: false
    radius: Theme.radius
    color: Theme.paperDeep
    border.color: Theme.line
    clip: true
    Image {
        id: img
        anchors.fill: parent
        anchors.margins: 2
        source: box.source
        fillMode: Image.PreserveAspectFit
        sourceSize.width: width * 2
        sourceSize.height: height * 2
        visible: status === Image.Ready
        opacity: box.dim ? 0.4 : 1
    }
    Text {
        anchors.centerIn: parent
        visible: img.status !== Image.Ready
        text: box.label
        font.pixelSize: Math.max(12, box.height / 4); font.family: Theme.serif
        color: Theme.inkSoft
        opacity: box.dim ? 0.5 : 0.9
        style: Text.Outline; styleColor: Theme.card
    }
}
