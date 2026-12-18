// Тема оформления (0.0.34): «современная акварель на китайской бумаге».
// ЕДИНСТВЕННОЕ место, где задаются цвета, шрифты, размеры и фон. Чтобы поправить вид, правьте этот файл.
// Здесь только оформление: игровых чисел (порогов, лимитов) здесь нет — они в config/game_config.json.
//
// Светлая и тёмная палитры лежат рядом (lightPalette / darkPalette). Активная выбирается свойством dark,
// которое Main.qml связывает с настройкой App.darkTheme (экран «Настройки»).
pragma Singleton
import QtQuick

QtObject {
    id: theme

    // ---------------------------------------------------------------- выбор палитры
    property bool dark: false
    readonly property var p: dark ? darkPalette : lightPalette

    readonly property var lightPalette: ({
        paper:        "#F3EBDD",  // фон листа (под текстурой волокон)
        paperDeep:    "#E9DECB",  // полосы, подвалы, неактивные области
        card:         "#FBF7EF",  // карточки и поля ввода
        ink:          "#3B2A1E",  // основной текст (коричневые чернила, как заголовок стартового экрана)
        inkSoft:      "#6F5E4F",  // вторичный текст
        muted:        "#A7998A",  // подсказки, закрытые разделы
        line:         "#DCCDB6",  // тонкие линии и рамки
        accent:       "#B5653D",  // терракота — основной акцент
        accentSoft:   "#F1DDCD",  // фон выбранного / параллельного блока
        accentInk:    "#3A2216",  // текст на терракотовой кнопке
        accentTop:    "#DE9C6E",  // градиент основной кнопки: верх
        accentBottom: "#C27648",  //                            низ
        seal:         "#A8412F",  // красная печать: номера стратагем, ошибки
        sealSoft:     "#F2D9D1",
        sealInk:      "#FFF6EE",  // текст на печати
        good:         "#557A45",
        goodSoft:     "#DFE9D3",
        partial:      "#A07A2C",
        partialSoft:  "#F3E6C6",
        silver:       "#8D9193",  // серебро эмблемы: декоративные линии
        shadow:       "#5A4330",  // цвет мягких теней
        pictureMat:   "#F7F1E5",  // светлая подложка под цветные картинки
        fibers:       0.55,       // заметность волокон бумаги (0…1)
        vignette:     0.22        // затемнение краёв листа (0…1)
    })

    readonly property var darkPalette: ({
        paper:        "#1F1B17",  // «тушь»: тёплый почти чёрный
        paperDeep:    "#272119",
        card:         "#2E2721",
        ink:          "#EFE6D6",
        inkSoft:      "#C2B4A1",
        muted:        "#86796A",
        line:         "#463B31",
        accent:       "#D88A5C",
        accentSoft:   "#45302A",
        accentInk:    "#2A170E",
        accentTop:    "#E3A276",
        accentBottom: "#C47A4C",
        seal:         "#D9644D",
        sealSoft:     "#4A2A24",
        sealInk:      "#FFF6EE",
        good:         "#93B580",
        goodSoft:     "#2D3A27",
        partial:      "#D8B163",
        partialSoft:  "#40351F",
        silver:       "#9EA3A5",
        shadow:       "#000000",
        pictureMat:   "#EFE7D8",  // картинки рассчитаны на светлый фон — всегда светлая подложка
        fibers:       0.32,
        vignette:     0.45
    })

    // ---------------------------------------------------------------- цвета (имена прежние — экраны не меняются)
    readonly property color paper: p.paper
    readonly property color paperDeep: p.paperDeep
    readonly property color card: p.card
    readonly property color ink: p.ink
    readonly property color inkSoft: p.inkSoft
    readonly property color muted: p.muted
    readonly property color line: p.line
    readonly property color accent: p.accent
    readonly property color accentSoft: p.accentSoft
    readonly property color accentInk: p.accentInk
    readonly property color accentTop: p.accentTop
    readonly property color accentBottom: p.accentBottom
    readonly property color seal: p.seal
    readonly property color sealSoft: p.sealSoft
    readonly property color sealInk: p.sealInk
    readonly property color good: p.good
    readonly property color goodSoft: p.goodSoft
    readonly property color partial: p.partial
    readonly property color partialSoft: p.partialSoft
    readonly property color silver: p.silver
    readonly property color shadow: p.shadow
    readonly property color pictureMat: p.pictureMat
    readonly property real fibersOpacity: p.fibers
    readonly property real vignetteOpacity: p.vignette

    // Иллюстрация стартового экрана нарисована на светлой бумаге: её цифры всегда тёмные.
    readonly property color artInk: "#4A3E33"
    readonly property color artMedalInk: "#EEEDEA"

    // ---------------------------------------------------------------- фон «китайская бумага»
    readonly property url paperTexture: "qrc:/assets/ui/paper_fibers.png"
    readonly property url vignetteTexture: "qrc:/assets/ui/vignette.png"
    readonly property real paperGrain: 1.0     // масштаб волокон: больше — крупнее
    readonly property url illustrationBacking: "qrc:/assets/brand/illustration_backing.png"

    // ---------------------------------------------------------------- шрифты
    // Заголовки — PT Serif (OFL, assets/fonts). Основной текст — системный гротеск (Roboto на Android).
    readonly property FontLoader serifRegular: FontLoader { source: "qrc:/assets/fonts/PTSerif-Regular.ttf" }
    readonly property FontLoader serifBold: FontLoader { source: "qrc:/assets/fonts/PTSerif-Bold.ttf" }
    readonly property string serif: serifRegular.status === FontLoader.Ready ? serifRegular.font.family : "serif"

    readonly property int fontTiny: 11
    readonly property int fontSmall: 13
    readonly property int fontBody: 16
    readonly property int fontTitle: 20
    readonly property int fontHuge: 30
    readonly property int fontHeadline: 44     // «36 стратагем» на стартовом экране
    readonly property real labelSpacing: 1.2   // разрядка подписей разделов и кнопок-капителей

    // ---------------------------------------------------------------- размеры
    readonly property int radius: 12
    readonly property int radiusSmall: 8
    readonly property int gap: 12
    readonly property int pad: 16
    readonly property int touch: 48
    readonly property int headerHeight: 60
    readonly property int buttonHeight: 50
    readonly property int buttonHeightBig: 62
    readonly property int shadowOffset: 2
    readonly property real shadowOpacity: dark ? 0.35 : 0.10
    readonly property int animFast: 140
    readonly property int animNormal: 220
}
