// Верхняя полоса экрана: круглая кнопка «назад», заголовок (с засечками) и тонкая линия-кисть снизу.
import QtQuick
import QtQuick.Controls.Basic
import P36

Item {
    id: hdr
    property string title: ""
    property bool showBack: true
    property alias titleItem: titleText
    implicitHeight: Theme.headerHeight
    height: implicitHeight

    Rectangle { // круглая кнопка «назад»
        id: backBtn
        visible: hdr.showBack
        x: Theme.pad - 4
        anchors.verticalCenter: parent.verticalCenter
        width: 40; height: 40; radius: 20
        color: backArea.pressed ? Theme.accentSoft : "transparent"
        border.color: Theme.line; border.width: 1
        LineIcon { anchors.centerIn: parent; name: "back"; size: 20; color: Theme.ink; stroke: 2 }
        MouseArea { id: backArea; anchors.fill: parent; anchors.margins: -6
            onClicked: ApplicationWindow.window.back() }
        Behavior on color { ColorAnimation { duration: Theme.animFast } }
    }
    Text {
        id: titleText
        anchors.left: backBtn.visible ? backBtn.right : parent.left
        anchors.leftMargin: backBtn.visible ? Theme.gap : Theme.pad
        anchors.right: parent.right; anchors.rightMargin: Theme.pad
        anchors.verticalCenter: parent.verticalCenter
        text: hdr.title; elide: Text.ElideRight
        font.pixelSize: Theme.fontTitle + 2; font.family: Theme.serif; font.bold: true
        color: Theme.ink
    }
    Rectangle { // линия, затухающая вправо
        anchors.bottom: parent.bottom
        x: Theme.pad; width: parent.width - 2 * Theme.pad; height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Theme.accent }
            GradientStop { position: 0.25; color: Theme.line }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }
}
