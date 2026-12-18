// Картинка или заглушка. Цветные картинки рассчитаны на светлый фон, поэтому всегда лежат
// на светлой «бумажной» подложке (Theme.pictureMat) — и в тёмной теме тоже. Заглушка — номер, без текста бренда.
import QtQuick
import P36

Rectangle {
    id: box
    property string source: ""
    property string label: ""
    property bool dim: false
    radius: Theme.radiusSmall
    color: Theme.pictureMat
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
        color: Theme.artInk
        opacity: box.dim ? 0.4 : 0.75
    }
}
