// Акварельный стиль на светлой бумаге (docs/alpha-decisions.md, 1). Только оформление, без игровых чисел.
pragma Singleton
import QtQuick

QtObject {
    readonly property color paper: "#F5EFE3"
    readonly property color paperDeep: "#EDE4D3"
    readonly property color card: "#FBF8F1"
    readonly property color ink: "#2E2A24"
    readonly property color inkSoft: "#6B6255"
    readonly property color muted: "#A39A8A"
    readonly property color line: "#D9CDB6"
    readonly property color accent: "#3E5F7C"      // разбавленный индиго
    readonly property color accentSoft: "#D5E0EA"
    readonly property color seal: "#A8412F"        // красная печать
    readonly property color sealSoft: "#F1D9D2"
    readonly property color good: "#4F7A4A"
    readonly property color goodSoft: "#DCE9D5"
    readonly property color partial: "#A07A2C"
    readonly property color partialSoft: "#F2E5C6"

    readonly property int radius: 10
    readonly property int gap: 12
    readonly property int pad: 16
    readonly property int fontSmall: 13
    readonly property int fontBody: 16
    readonly property int fontTitle: 20
    readonly property int fontHuge: 30
    readonly property int touch: 48
    readonly property string serif: "serif"
}
