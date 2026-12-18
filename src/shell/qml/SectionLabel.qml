// Подпись раздела: капитель с разрядкой, цвет акцента и короткий штрих слева.
import QtQuick
import P36

Row {
    id: lbl
    property alias text: t.text
    property color color: Theme.accent
    spacing: 8
    width: parent ? parent.width : implicitWidth
    Rectangle { width: 14; height: 2; radius: 1; color: lbl.color; anchors.verticalCenter: t.verticalCenter }
    Text {
        id: t
        width: lbl.width - 22; wrapMode: Text.Wrap
        font.pixelSize: Theme.fontSmall; font.bold: true
        font.capitalization: Font.AllUppercase; font.letterSpacing: Theme.labelSpacing
        color: lbl.color
    }
}
