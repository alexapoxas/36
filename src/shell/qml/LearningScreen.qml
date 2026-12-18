// Раздел «Обучение»: вкладки режимов 1–3.
import QtQuick
import QtQuick.Controls.Basic
import P36

Page {
    id: page
    background: Rectangle { color: Theme.paper }
    header: Column {
        width: page.width
        Rectangle {
            width: parent.width; height: Theme.touch + 8; color: Theme.paperDeep
            ToolButton {
                id: backBtn
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.touch; height: Theme.touch
                contentItem: Text { text: "‹"; font.pixelSize: 32; color: Theme.ink
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Item {}
                onClicked: ApplicationWindow.window.back()
            }
            Text { anchors.left: backBtn.right; anchors.verticalCenter: parent.verticalCenter
                text: App.t("ui.menu.learning"); font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.ink }
        }
        TabStrip {
            id: tabs
            objectName: "learningTabs"
            width: page.width
            tabs: [
                { title: App.t("ui.learning.tab.study"), enabled: true },
                { title: App.t("ui.learning.tab.recognition"), enabled: App.canRecognition,
                  hint: App.t("ui.learning.recognition_hint") },
                { title: App.t("ui.learning.tab.strategies"), enabled: App.canStrategies,
                  hint: App.t("ui.learning.strategies_hint") }
            ]
        }
    }
    // Вкладка создаётся заново при выборе, чтобы показать свежий прогресс.
    Loader {
        anchors.fill: parent
        sourceComponent: [cStudy, cRecognition, cStrategies][tabs.currentIndex]
    }
    Component { id: cStudy; StudyView {} }
    Component { id: cRecognition; RecognitionView {} }
    Component { id: cStrategies; StrategiesView {} }
}
