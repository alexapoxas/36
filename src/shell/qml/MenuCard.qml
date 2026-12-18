// Крупный пункт меню: иконка в круге, название с засечками, подпись и стрелка. muted — раздел закрыт.
import QtQuick
import P36

Card {
    id: mc
    property string title: ""
    property string subtitle: ""
    property string iconName: ""
    property bool muted: false
    property bool primary: false
    signal clicked()
    width: parent ? parent.width : 300
    height: Math.max(84, textCol.implicitHeight + 2 * Theme.pad)
    radius: Theme.radius + 4
    color: area.pressed ? Theme.paperDeep : Theme.card
    border.color: primary && !muted ? Theme.accent : Theme.line
    opacity: muted ? 0.75 : 1
    scale: area.pressed ? 0.985 : 1
    Behavior on scale { NumberAnimation { duration: Theme.animFast } }

    Rectangle { // акцентная полоска слева
        visible: mc.primary && !mc.muted
        x: 0; y: Theme.radius; width: 4; height: parent.height - 2 * Theme.radius
        radius: 2; color: Theme.accent
    }
    Rectangle {
        id: badge
        x: Theme.pad + 2; anchors.verticalCenter: parent.verticalCenter
        width: 52; height: 52; radius: 26
        color: mc.muted ? Theme.paperDeep : Theme.accentSoft
        border.color: mc.muted ? Theme.line : Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.35)
        LineIcon { anchors.centerIn: parent; name: mc.muted ? "lock" : mc.iconName; size: 26; stroke: 1.8
            color: mc.muted ? Theme.muted : Theme.accent }
    }
    Column {
        id: textCol
        anchors.left: badge.right; anchors.leftMargin: Theme.pad
        anchors.right: arrow.left; anchors.rightMargin: Theme.gap
        anchors.verticalCenter: parent.verticalCenter
        spacing: 3
        Text { width: parent.width; text: mc.title; wrapMode: Text.Wrap
            font.pixelSize: Theme.fontTitle + 1; font.family: Theme.serif; font.bold: true
            color: mc.muted ? Theme.inkSoft : Theme.ink }
        Text { width: parent.width; visible: text.length > 0; text: mc.subtitle; wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
    }
    LineIcon { id: arrow; anchors.right: parent.right; anchors.rightMargin: Theme.pad
        anchors.verticalCenter: parent.verticalCenter; name: "forward"; size: 20; stroke: 2
        color: mc.muted ? Theme.muted : Theme.accent }
    MouseArea { id: area; anchors.fill: parent; onClicked: mc.clicked() }
}
