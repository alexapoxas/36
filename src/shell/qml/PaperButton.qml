// Кнопка в стиле бумаги. muted — приглушена (раздел закрыт), но нажимается и показывает подсказку.
import QtQuick
import QtQuick.Controls.Basic
import P36

Button {
    id: b
    property bool muted: false
    property bool primary: false
    property bool big: false
    property bool danger: false
    implicitHeight: big ? 64 : Theme.touch
    implicitWidth: Math.max(120, contentItem.implicitWidth + 32)
    font.pixelSize: big ? Theme.fontTitle : Theme.fontBody
    font.family: big ? Theme.serif : font.family
    opacity: enabled ? 1 : 0.4
    contentItem: Text {
        text: b.text; font: b.font; wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        color: b.muted ? Theme.muted : (b.primary ? Theme.card : (b.danger ? Theme.seal : Theme.ink))
    }
    background: Rectangle {
        radius: Theme.radius
        color: b.primary && !b.muted ? (b.down ? Qt.darker(Theme.accent, 1.2) : Theme.accent)
                                     : (b.down ? Theme.paperDeep : Theme.card)
        border.color: b.muted ? Theme.line : (b.danger ? Theme.seal : Theme.accent)
        border.width: b.primary ? 0 : 1
        opacity: b.muted ? 0.7 : 1
    }
}
