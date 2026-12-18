// «Настройки»: тема оформления, язык (в альфе только русский) и сброс прогресса.
import QtQuick
import QtQuick.Controls.Basic
import P36

ScreenPage {
    title: App.t("ui.start.settings")
    SectionLabel { text: App.t("ui.settings.theme") }
    ThemeSwitch {}
    Text { width: parent.width; wrapMode: Text.Wrap; text: App.t("ui.settings.theme_note")
        font.pixelSize: Theme.fontSmall; color: Theme.inkSoft }
    Item { width: 1; height: Theme.gap / 2 }
    TextBlock { heading: App.t("ui.settings.language"); body: App.t("ui.settings.language_ru"); tint: Theme.card }
    Item { width: 1; height: Theme.gap / 2 }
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
