// Заглушка «Находится в разработке» (режим 6 и другие будущие функции).
import QtQuick
import P36

ScreenPage {
    PictureBox { width: parent.width; height: width * 0.6; label: "…" }
    Text {
        width: parent.width; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter
        text: App.t("ui.common.in_development")
        font.pixelSize: Theme.fontTitle; font.family: Theme.serif; color: Theme.inkSoft
    }
}
