import QtQuick
import QtQuick.Controls
import jjcom

Dialog {
    id: dlg
    property string messageText: ""
    property int dialogLevel: 0   // 0=Info, 1=Warning, 2=Error

    modal: true
    anchors.centerIn: parent

    background: Rectangle {
        color: Theme.bgSurface
        border.color: Theme.borderStrong
        border.width: 1
        radius: Theme.radiusMd
    }

    contentItem: Column {
        spacing: Theme.sp3
        padding: Theme.sp4

        Text {
            text: dlg.messageText
            color: Theme.textPrimary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsBody
            wrapMode: Text.WordWrap
            maximumLineCount: 10
        }

        AppButton {
            text: "确定"
            accent: true
            onClicked: dlg.accept()
        }
    }
}
