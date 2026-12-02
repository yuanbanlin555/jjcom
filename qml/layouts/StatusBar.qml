import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.core
import jjcom

Rectangle {
    id: statusBar
    color: Theme.bgSurfaceAlt

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.sp3
        anchors.rightMargin: Theme.sp3
        spacing: Theme.sp4

        Text {
            text: "就绪"
            color: Theme.textSecondary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
            Layout.alignment: Qt.AlignVCenter   // 在 RowLayout 里对齐要用 Layout.alignment，不是 anchors
        }

        Text {
            text: "模块: " + AppRouter.currentTitle
            color: Theme.textSecondary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
            Layout.alignment: Qt.AlignVCenter
        }

        Item { Layout.fillWidth: true }         // 弹性占位（"弹簧"）：吃掉剩余宽度，让前面的内容保持靠左
    }
}
