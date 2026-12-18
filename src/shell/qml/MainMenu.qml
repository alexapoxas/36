// Главное меню: Обучение, Практика, Игра. Закрытые разделы приглушены и показывают подсказку.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    objectName: "menu"
    title: App.t("ui.menu.title")
    PaperButton {
        width: parent.width; big: true; primary: true
        text: App.t("ui.menu.learning")
        onClicked: ApplicationWindow.window.open("Learning")
    }
    PaperButton {
        width: parent.width; big: true
        text: App.t("ui.menu.practice"); muted: !App.canPractice
        onClicked: App.canPractice ? ApplicationWindow.window.open("Practice")
                                   : ApplicationWindow.window.showToast(App.t("ui.menu.practice_hint"))
    }
    PaperButton {
        width: parent.width; big: true
        text: App.t("ui.menu.game"); muted: !App.canGame
        onClicked: App.canGame ? ApplicationWindow.window.open("Game")
                               : ApplicationWindow.window.showToast(App.t("ui.menu.game_hint"))
    }
    Text {
        width: parent.width; wrapMode: Text.Wrap
        text: App.tn("ui.menu.studied_count", App.studiedCount)
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft
        horizontalAlignment: Text.AlignHCenter
    }
}
