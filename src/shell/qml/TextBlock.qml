// Заголовок раздела и текст. Пустой текст — блок скрыт.
import QtQuick
import P36

Column {
    property string heading: ""
    property string body: ""
    property color tint: "transparent"
    width: parent ? parent.width : 300
    spacing: 4
    visible: body.length > 0
    Text {
        visible: parent.heading.length > 0
        width: parent.width; text: parent.heading; wrapMode: Text.Wrap
        font.pixelSize: Theme.fontBody; font.bold: true; color: Theme.accent
    }
    Rectangle {
        width: parent.width
        height: bodyText.implicitHeight + (parent.tint.a > 0 ? 2 * Theme.gap : 0)
        color: parent.tint; radius: Theme.radius
        Text {
            id: bodyText
            x: parent.parent.tint.a > 0 ? Theme.gap : 0
            y: parent.parent.tint.a > 0 ? Theme.gap : 0
            width: parent.width - 2 * x
            text: parent.parent.body; wrapMode: Text.Wrap
            font.pixelSize: Theme.fontBody; color: Theme.ink; lineHeight: 1.15
        }
    }
}
