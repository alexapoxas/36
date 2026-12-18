// Заголовок раздела и текст. С tint — текст на цветной подложке. Пустой текст — блок скрыт.
import QtQuick
import P36

Column {
    id: block
    property string heading: ""
    property string body: ""
    property color tint: "transparent"
    readonly property bool tinted: tint.a > 0
    width: parent ? parent.width : 300
    spacing: 6
    visible: body.length > 0
    SectionLabel { visible: block.heading.length > 0; text: block.heading }
    Rectangle {
        width: parent.width
        height: bodyText.implicitHeight + (block.tinted ? 2 * Theme.gap + 2 : 0)
        color: block.tint; radius: Theme.radius
        border.width: block.tinted ? 1 : 0
        border.color: Qt.rgba(Theme.line.r, Theme.line.g, Theme.line.b, 0.6)
        Text {
            id: bodyText
            x: block.tinted ? Theme.pad - 2 : 0
            y: block.tinted ? Theme.gap + 1 : 0
            width: parent.width - 2 * x
            text: block.body; wrapMode: Text.Wrap
            font.pixelSize: Theme.fontBody; color: Theme.ink; lineHeight: 1.22
        }
    }
}
