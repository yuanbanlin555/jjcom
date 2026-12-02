import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom

Rectangle {
    id: badge
    property bool connected: false               // 对外唯一的输入：连没连上
    property string text: connected ? "已连接" : "未连接"   // 属性默认值是绑定：connected 一变文字自动跟着变

    implicitWidth: contentRow.implicitWidth + Theme.sp3 * 2
    implicitHeight: Theme.controlHeight

    color: badge.connected ? (Theme.dark ? "#1F3A2A" : "#E7F6EE") : Theme.bgSurfaceAlt   // 外层三元选"连接/未连接"，内层再按深浅主题选底色
    border.color: badge.connected ? Theme.success : Theme.borderStrong
    border.width: 1
    radius: Theme.radiusSm

    RowLayout {
        id: contentRow
        anchors.centerIn: parent
        spacing: Theme.sp2

        Rectangle {                              // 状态圆点
            Layout.alignment: Qt.AlignVCenter    // 在 RowLayout 里对齐必须用 Layout.alignment
            width: 8
            height: 8
            radius: 4                            // 宽度一半 = 正圆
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
