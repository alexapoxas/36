// Экран с верхней полосой: «назад» и заголовок. Содержимое — в content (прокручивается).
import QtQuick
import QtQuick.Controls.Basic
import P36

Page {
    id: page
    property bool showBack: true
    property bool scrollable: true
    default property alias content: column.data
    property alias footerItem: footerHolder.data
    property alias flick: flick

    background: Rectangle { color: Theme.paper }

    header: Rectangle {
        height: Theme.touch + 8
        color: Theme.paperDeep
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
        ToolButton {
            id: backButton
            visible: page.showBack
            anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
            width: Theme.touch; height: Theme.touch
            contentItem: Text { text: "‹"; font.pixelSize: 32; color: Theme.ink
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            background: Item {}
            onClicked: ApplicationWindow.window.back()
        }
        Text {
            anchors.left: backButton.visible ? backButton.right : parent.left
            anchors.leftMargin: backButton.visible ? 0 : Theme.pad
            anchors.right: parent.right; anchors.rightMargin: Theme.pad
            anchors.verticalCenter: parent.verticalCenter
            text: page.title; elide: Text.ElideRight
            font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.bottomMargin: footerHolder.height
        contentWidth: width
        contentHeight: column.implicitHeight + 2 * Theme.pad
        interactive: page.scrollable
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator {}
        Column {
            id: column
            x: Theme.pad; y: Theme.pad
            width: flick.width - 2 * Theme.pad
            spacing: Theme.gap
        }
    }

    Item {
        id: footerHolder
        anchors.bottom: parent.bottom
        width: parent.width
        height: childrenRect.height
    }
}
