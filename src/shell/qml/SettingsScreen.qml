// «Настройки»: язык (в альфе только русский) и сброс прогресса.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.start.settings")
    TextBlock { heading: App.t("ui.settings.language"); body: App.t("ui.settings.language_ru") }
    TextBlock { heading: App.t("ui.settings.progress"); body: App.t("ui.settings.progress_local") }
    PaperButton {
        width: parent.width; danger: true
        text: App.t("ui.settings.reset")
        onClicked: ApplicationWindow.window.confirm(App.t("ui.settings.reset_confirm"), function() {
            App.resetProgress()
            ApplicationWindow.window.showToast(App.t("ui.settings.reset_done"))
        })
    }
}
