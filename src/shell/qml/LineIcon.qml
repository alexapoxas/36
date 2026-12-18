// Линейная иконка: путь SVG в поле 24×24, цвет и толщина берутся из темы. Набор путей — ниже (icons).
import QtQuick
import P36

Item {
    id: icon
    property string name: ""
    property string path: icons[name] || ""
    property color color: Theme.ink
    property real stroke: 1.7
    property int size: 24
    width: size; height: size

    readonly property var icons: ({
        back:    "M15 5 L8 12 L15 19",
        forward: "M9 5 L16 12 L9 19",
        book:    "M12 6.5 C9.5 5 6 4.6 3 5.4 V19 C6 18.2 9.5 18.5 12 20 C14.5 18.5 18 18.2 21 19 V5.4 C18 4.6 14.5 5 12 6.5 Z M12 6.5 V20",
        compass: "M3 12 A9 9 0 1 0 21 12 A9 9 0 1 0 3 12 Z M15.6 8.4 L13.4 13.4 L8.4 15.6 L10.6 10.6 Z",
        summit:  "M2 20 L9 9 L12.5 14 L15.5 10.5 L22 20 Z M15.5 10.5 V3.5 L19.5 5 L15.5 6.6",
        lock:    "M6 11 H18 V20 H6 Z M8.5 11 V8.2 A3.5 3.5 0 0 1 15.5 8.2 V11",
        sun:     "M8 12 A4 4 0 1 0 16 12 A4 4 0 1 0 8 12 Z M12 2.5 V4.6 M12 19.4 V21.5 M2.5 12 H4.6 M19.4 12 H21.5 M5.3 5.3 L6.8 6.8 M17.2 17.2 L18.7 18.7 M5.3 18.7 L6.8 17.2 M17.2 6.8 L18.7 5.3",
        moon:    "M19.5 14.6 A8 8 0 1 1 9.4 4.5 A6.4 6.4 0 0 0 19.5 14.6 Z",
        check:   "M5 12.5 L10 17.5 L19 7",
        plus:    "M12 5 V19 M5 12 H19",
        close:   "M6 6 L18 18 M18 6 L6 18",
        up:      "M6 15 L12 9 L18 15",
        down:    "M6 9 L12 15 L18 9",
        grip:    "M5 8 H19 M5 12 H19 M5 16 H19",
        parallel:"M9 5 V19 M15 5 V19",
        seq:     "M12 4 V18 M7 13 L12 18 L17 13"
    })

    // Canvas, а не Shape: одинаково сглажено на любом графическом движке (OpenGL, Vulkan, программный).
    Canvas {
        id: cv
        anchors.fill: parent
        renderStrategy: Canvas.Cooperative
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            if (!icon.path) return
            ctx.scale(width / 24, height / 24)
            ctx.strokeStyle = icon.color
            ctx.lineWidth = icon.stroke * 24 / Math.max(1, width)
            ctx.lineCap = "round"; ctx.lineJoin = "round"
            ctx.path = icon.path
            ctx.stroke()
        }
    }
    onColorChanged: cv.requestPaint()
    onPathChanged: cv.requestPaint()
    onStrokeChanged: cv.requestPaint()
}
