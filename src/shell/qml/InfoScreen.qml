// «Информация»: эмблема с лентой, о приложении и авторстве. Тексты — в lang (ui.info.*).
import QtQuick
import P36

ScreenPage {
    title: App.t("ui.start.info")
    Item {
        width: parent.width; height: emblem.height + Theme.gap
        visible: emblem.status === Image.Ready
        Rectangle { // эмблема нарисована на светлой бумаге — в тёмной теме кладём её на светлый лист
            anchors.fill: emblem; anchors.margins: -Theme.gap
            visible: Theme.dark; radius: Theme.radius + 4; color: Theme.pictureMat
        }
        Image {
            id: emblem
            anchors.horizontalCenter: parent.horizontalCenter; y: Theme.gap / 2
            width: Math.min(parent.width, 360); height: width * implicitHeight / Math.max(1, implicitWidth)
            source: App.brandSource("emblem"); fillMode: Image.PreserveAspectFit; smooth: true; mipmap: true
        }
    }
    TextBlock { heading: App.t("ui.info.about_heading"); body: App.t("ui.info.about") }
    TextBlock { heading: App.t("ui.info.author_heading"); body: App.t("ui.info.author") }
    TextBlock { heading: App.t("ui.info.version_heading"); body: App.tf("ui.start.version", { "v": App.version }) }
    TextBlock { heading: App.t("ui.info.disclaimer_heading"); body: App.t("ui.info.disclaimer"); tint: Theme.card }
}
