// Раздел «Обучение»: вкладки режимов 1–3.
import QtQuick
import QtQuick.Controls.Basic
import P36

Page {
    id: page
    background: PaperBackground {}
    header: Column {
        width: page.width
        PageHeader { width: page.width; title: App.t("ui.menu.learning") }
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
