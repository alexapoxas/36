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
        Text {
            anchors.fill: parent; anchors.margins: Theme.pad
            text: App.startupError; wrapMode: Text.Wrap; color: Theme.seal
            verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
        }
    }
}
