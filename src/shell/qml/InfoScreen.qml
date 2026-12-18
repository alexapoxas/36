// «Информация»: о приложении и авторстве. Тексты — в lang (ui.info.*).
import QtQuick
import P36

ScreenPage {
    title: App.t("ui.start.info")
    PictureBox { anchors.horizontalCenter: parent.horizontalCenter; width: 96; height: 96; radius: 48
        source: App.brandSource("emblem") }
    TextBlock { heading: App.t("ui.info.about_heading"); body: App.t("ui.info.about") }
    TextBlock { heading: App.t("ui.info.author_heading"); body: App.t("ui.info.author") }
    TextBlock { heading: App.t("ui.info.version_heading"); body: App.tf("ui.start.version", { "v": App.version }) }
    TextBlock { heading: App.t("ui.info.disclaimer_heading"); body: App.t("ui.info.disclaimer") }
}
