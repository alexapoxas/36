// Карточка на бумаге: светлый лист с тонкой рамкой и мягкой тенью. selected — рамка акцента.
import QtQuick
import P36

Rectangle {
    id: card
    property bool selected: false
    property bool raised: true
    radius: Theme.radius
    color: Theme.card
    border.color: selected ? Theme.accent : Theme.line
    border.width: selected ? 2 : 1
    Rectangle { // тень (рисуется под карточкой)
        z: -1
        visible: card.raised
        x: 0; y: Theme.shadowOffset; width: card.width; height: card.height
        radius: card.radius
        color: Theme.shadow; opacity: Theme.shadowOpacity
    }
    Behavior on border.color { ColorAnimation { duration: Theme.animFast } }
}
