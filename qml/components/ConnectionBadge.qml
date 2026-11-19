import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom

Rectangle {
    id: badge
    property bool connected: false
    property string text: connected ? "已连接" : "未连接"

    implicitWidth: contentRow.implicitWidth + Theme.sp3 * 2
    implicitHeight: Theme.controlHeight

    color: badge.connected ? (Theme.dark ? "#1F3A2A" : "#E7F6EE") : Theme.bgSurfaceAlt
    border.color: badge.connected ? Theme.success : Theme.borderStrong
    border.width: 1
    radius: Theme.radiusSm

    RowLayout {
        id: contentRow
        anchors.centerIn: parent
        spacing: Theme.sp2

        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            width: 8
            height: 8
            radius: 4
            color: badge.connected ? Theme.success : Theme.textMuted
        }

        Text {
            Layout.alignment: Qt.AlignVCenter
            text: badge.text
            color: badge.connected ? Theme.success : Theme.textSecondary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
        }
    }
}
