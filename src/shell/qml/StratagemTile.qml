// Плитка стратагемы для сеток (режимы 1, 2, 3.1): картинка на светлой подложке, печать с номером, название.
// selected — выбрана; mark — короткая метка в углу («осн.» / «доп.»); dim — не изучена.
import QtQuick
import P36

Card {
    id: tile
    property var stratagem: ({})
    property real pictureRatio: 1.0
    property bool dim: false
    property string mark: ""
    property int nameLines: 2
    signal clicked()
    color: selected ? Theme.accentSoft : Theme.card
    opacity: dim ? 0.6 : 1
    scale: area.pressed ? 0.97 : 1
    Behavior on scale { NumberAnimation { duration: Theme.animFast } }
    implicitHeight: col.implicitHeight + 12

    Column {
        id: col
        x: 6; y: 6; width: parent.width - 12; spacing: 5
        PictureBox { width: parent.width; height: width * tile.pictureRatio
            source: tile.stratagem.image || ""; dim: tile.dim; label: String(tile.stratagem.id || "") }
        Text { width: parent.width; text: tile.stratagem.name || ""; wrapMode: Text.Wrap
            maximumLineCount: tile.nameLines; elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSmall; color: Theme.ink; lineHeight: 1.05 }
    }
    SealNumber { x: 2; y: 2; number: tile.stratagem.id || 0; size: 24; dim: tile.dim }
    Rectangle {
        visible: tile.mark.length > 0
        anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 4
        width: markText.implicitWidth + 10; height: 20; radius: 10
        color: Theme.accent
        Text { id: markText; anchors.centerIn: parent; text: tile.mark
            font.pixelSize: Theme.fontTiny; font.bold: true; color: Theme.accentInk }
    }
    MouseArea { id: area; anchors.fill: parent; onClicked: tile.clicked() }
}
