// Фон «китайская бумага»: цвет листа темы + бесшовная накладка волокон + мягкая виньетка к краям.
// Текстура процедурная (tools/design/paper_texture.py), тонируется цветом темы, поэтому одна на обе темы.
import QtQuick
import P36

Rectangle {
    id: bg
    color: Theme.paper
    clip: true
    // размер плитки волокон в логических пикселях экрана
    readonly property real tile: 300 * Theme.paperGrain
    Image {
        readonly property real k: sourceSize.width > 0 ? sourceSize.width / bg.tile : 1
        width: bg.width * k; height: bg.height * k
        scale: 1 / k; transformOrigin: Item.TopLeft
        source: Theme.paperTexture
        fillMode: Image.Tile
        smooth: true
        opacity: Theme.fibersOpacity
    }
    Image {
        anchors.fill: parent
        source: Theme.vignetteTexture
        smooth: true
        opacity: Theme.vignetteOpacity
    }
}
