// Экран на бумажном фоне с верхней полосой («назад» и заголовок). Содержимое — в content (прокручивается).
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

    background: PaperBackground {}
    header: PageHeader { title: page.title; showBack: page.showBack }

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
