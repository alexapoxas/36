// Режим 3 — сверху две вкладки: 3.1 (исследование) и 3.2 (задачи).
import QtQuick
import P36

Item {
    TabStrip {
        id: tabs
        objectName: "mode3Tabs"
        width: parent.width
        tabs: [ { title: App.t("ui.mode3.tab_explore"), enabled: true },
                { title: App.t("ui.mode3.tab_tasks"), enabled: true } ]
    }
    Loader {
        anchors.top: tabs.bottom; anchors.bottom: parent.bottom; width: parent.width
        sourceComponent: tabs.currentIndex === 0 ? cExplore : cTasks
    }
    Component { id: cExplore; ExploreView {} }
    Component { id: cTasks; TasksView {} }
}
