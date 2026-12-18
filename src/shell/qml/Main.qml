// Окно приложения: стек экранов, всплывающие подсказки, общий диалог подтверждения.
import QtQuick
import QtQuick.Controls.Basic
import P36

ApplicationWindow {
    id: root
    width: 400
    height: 820
    visible: true
    title: App.t("ui.start.title")
    color: Theme.paper

    // Тема: светлая или тёмная (настройка хранится в App.darkTheme).
    Binding { target: Theme; property: "dark"; value: App.darkTheme }

    // Цвета стандартных элементов (поля ввода, индикаторы, диалоги) — из темы.
    palette.window: Theme.paper
    palette.windowText: Theme.ink
    palette.base: Theme.card
    palette.alternateBase: Theme.paperDeep
    palette.text: Theme.ink
    palette.button: Theme.card
    palette.buttonText: Theme.ink
    palette.brightText: Theme.card
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentInk
    palette.placeholderText: Theme.muted
    palette.light: Theme.card
    palette.midlight: Theme.paperDeep
    palette.mid: Theme.line
    palette.dark: Theme.inkSoft
    palette.shadow: Theme.shadow
    palette.toolTipBase: Theme.ink
    palette.toolTipText: Theme.paper

    // Экраны, которые открываются из разных режимов.
    readonly property var pages: ({
        "Menu": cMenu, "Info": cInfo, "Settings": cSettings,
        "Learning": cLearning, "Practice": cPractice, "Game": cGame, "InDevelopment": cInDev,
        "StratagemCard": cStratagemCard, "StrategyCard": cStrategyCard, "Guess": cGuess,
        "Constructor": cConstructor, "PracticeTask": cPracticeTask, "Analyst": cAnalyst
    })

    function open(name, props) { stack.push(pages[name], props || {}) }
    function replaceTop(name, props) { stack.replace(stack.currentItem, pages[name], props || {}) }
    function back() { if (stack.depth > 1) stack.pop() }
    function toMenu() {
        let menu = stack.find(function(item) { return item.objectName === "menu" })
        if (menu) stack.pop(menu); else open("Menu")
    }
    function showToast(text) { toast.show(text) }
    function confirm(text, callback) { confirmDialog.ask(text, callback) }

    // Открыть найденную стратегию: впервые — сначала догадка игрока, потом карточка.
    function openFoundStrategy(found) {
        if (!found || !found.found) return
        if (found.isNew) open("Guess", { strategyId: found.strategyId })
        else open("StrategyCard", { strategyId: found.strategyId })
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: StartScreen {}
        // Переходы: лёгкий сдвиг и проявление, без «пролистывания» всего экрана.
        pushEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animNormal }
            NumberAnimation { property: "x"; from: 24; to: 0; duration: Theme.animNormal; easing.type: Easing.OutCubic }
        }
        pushExit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.animNormal } }
        popEnter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animNormal } }
        popExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.animNormal }
            NumberAnimation { property: "x"; from: 0; to: 24; duration: Theme.animNormal; easing.type: Easing.OutCubic }
        }
        replaceEnter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.animNormal } }
        replaceExit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.animNormal } }
    }

    Toast { id: toast }
    ConfirmDialog { id: confirmDialog }

    onClosing: function(close) {
        // Кнопка «Назад» на Android: сначала по стеку экранов.
        if (stack.depth > 1) { close.accepted = false; stack.pop() }
    }

    Component { id: cMenu; MainMenu {} }
    Component { id: cInfo; InfoScreen {} }
    Component { id: cSettings; SettingsScreen {} }
    Component { id: cLearning; LearningScreen {} }
    Component { id: cPractice; PracticeScreen {} }
    Component { id: cGame; GameScreen {} }
    Component { id: cInDev; InDevelopmentScreen {} }
    Component { id: cStratagemCard; StratagemCardPage {} }
    Component { id: cStrategyCard; StrategyCardPage {} }
    Component { id: cGuess; GuessPage {} }
    Component { id: cConstructor; ConstructorPage {} }
    Component { id: cPracticeTask; PracticeTaskPage {} }
    Component { id: cAnalyst; AnalystPage {} }

    Rectangle { // ошибка конфигурации — понятное сообщение вместо падения
        anchors.fill: parent
        visible: App.startupError.length > 0
        color: Theme.paper
        PaperBackground { anchors.fill: parent }
        Text {
            anchors.fill: parent; anchors.margins: Theme.pad
            text: App.startupError; wrapMode: Text.Wrap; color: Theme.seal
            verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
        }
    }
}
