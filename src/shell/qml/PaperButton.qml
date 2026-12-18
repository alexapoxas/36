// Кнопка. primary — терракотовая (как «Начать» на стартовом экране), обычная — светлый лист с рамкой,
// danger — рамка и текст цвета печати. big — крупная, капителью. muted — раздел закрыт: приглушена,
// но нажимается и показывает подсказку.
import QtQuick
import QtQuick.Controls.Basic
import P36

Button {
    id: b
    property bool muted: false
    property bool primary: false
    property bool big: false
    property bool danger: false
    property string iconName: ""
    readonly property bool filled: primary && !muted
    implicitHeight: big ? Theme.buttonHeightBig : Theme.buttonHeight
    implicitWidth: Math.max(120, label.implicitWidth + 40)
    font.pixelSize: big ? Theme.fontBody + 2 : Theme.fontBody - 1
    font.bold: true
    font.capitalization: big ? Font.AllUppercase : Font.MixedCase
    font.letterSpacing: big ? Theme.labelSpacing * 1.5 : 0.2
    opacity: enabled ? 1 : 0.45
    scale: down ? 0.98 : 1
    Behavior on scale { NumberAnimation { duration: Theme.animFast } }

    contentItem: Item {
        implicitWidth: label.implicitWidth + (ic.visible ? ic.width + 8 : 0)
        implicitHeight: label.implicitHeight
        Row {
            anchors.centerIn: parent
            width: Math.min(implicitWidth, parent.width)
            spacing: 8
            LineIcon { id: ic; visible: b.iconName.length > 0; name: b.iconName; size: 20
                anchors.verticalCenter: parent.verticalCenter; color: label.color; stroke: 2 }
            Text {
                id: label
                width: Math.min(implicitWidth, b.availableWidth - (ic.visible ? ic.width + 8 : 0))
                text: b.text; font: b.font; wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                color: b.muted ? Theme.muted : (b.filled ? Theme.accentInk : (b.danger ? Theme.seal : Theme.ink))
            }
        }
    }
    background: Item {
        Rectangle { // тень
            x: 0; y: Theme.shadowOffset; width: parent.width; height: parent.height
            radius: face.radius; color: Theme.shadow
            opacity: b.muted ? 0 : Theme.shadowOpacity * (b.filled ? 1.6 : 1)
        }
        Rectangle {
            id: face
            anchors.fill: parent
            radius: b.big ? Theme.radius + 2 : Theme.radius
            color: b.down ? Theme.paperDeep : Theme.card
            gradient: b.filled ? fill : null
            border.color: b.muted ? Theme.line : (b.danger ? Theme.seal : (b.filled ? Theme.accentBottom : Theme.line))
            border.width: 1
            Gradient {
                id: fill
                GradientStop { position: 0.0; color: b.down ? Theme.accentBottom : Theme.accentTop }
                GradientStop { position: 1.0; color: Theme.accentBottom }
            }
            Rectangle { // внутренняя тонкая рамка, как у кнопок на стартовом экране
                anchors.fill: parent; anchors.margins: 3
                radius: parent.radius - 3
                color: "transparent"
                border.width: 1
                border.color: b.filled ? Qt.rgba(1, 1, 1, 0.35) : Theme.line
                opacity: b.muted ? 0.4 : (b.filled ? 1 : 0.7)
            }
        }
    }
}
