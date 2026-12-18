// Главное меню: Обучение, Практика, Игра — крупные карточки. Закрытые разделы приглушены,
// с замком; нажатие показывает подсказку. Внизу — прогресс изучения.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    id: page
    objectName: "menu"
    title: App.t("ui.menu.title")
    readonly property int total: App.stratagemList().length

    Item { width: 1; height: Theme.gap / 2 }
    MenuCard {
        primary: true; iconName: "book"
        title: App.t("ui.menu.learning")
        subtitle: [App.t("ui.learning.tab.study"), App.t("ui.learning.tab.recognition"),
                   App.t("ui.learning.tab.strategies")].join(" · ")
        onClicked: ApplicationWindow.window.open("Learning")
    }
    MenuCard {
        iconName: "compass"; muted: !App.canPractice
        title: App.t("ui.menu.practice")
        subtitle: App.canPractice ? App.t("ui.practice.solve_tasks") : App.t("ui.menu.practice_hint")
        onClicked: App.canPractice ? ApplicationWindow.window.open("Practice")
                                   : ApplicationWindow.window.showToast(App.t("ui.menu.practice_hint"))
    }
    MenuCard {
        iconName: "summit"; muted: !App.canGame
        title: App.t("ui.menu.game")
        subtitle: App.canGame ? [App.t("ui.game.analyst"), App.t("ui.game.free_play")].join(" · ")
                              : App.t("ui.menu.game_hint")
        onClicked: App.canGame ? ApplicationWindow.window.open("Game")
                               : ApplicationWindow.window.showToast(App.t("ui.menu.game_hint"))
    }
    Item { width: 1; height: Theme.gap }
    // Прогресс изучения: подпись и тонкая шкала.
    Column {
        width: parent.width; spacing: 8
        Text {
            width: parent.width; wrapMode: Text.Wrap
            text: App.tn("ui.menu.studied_count", App.studiedCount)
            font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
            horizontalAlignment: Text.AlignHCenter
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width * 0.6; height: 4; radius: 2; color: Theme.paperDeep
            border.color: Theme.line; border.width: 0
            Rectangle { width: page.total > 0 ? parent.width * Math.min(1, App.studiedCount / page.total) : 0
                height: parent.height; radius: 2; color: Theme.accent
                Behavior on width { NumberAnimation { duration: Theme.animNormal } } }
        }
    }
}
