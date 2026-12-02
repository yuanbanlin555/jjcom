import QtQuick
import QtQuick.Controls
import jjcom

Rectangle {
    id: chip
    property string label: ""                    // 左侧说明文字
    property string value: ""                    // 右侧数值（等宽字体，跳数字时宽度稳定不抖）

    implicitWidth: contentRow.implicitWidth + Theme.sp3 * 2   // 宽度 = 内容宽 + 左右内边距，
                                                              // implicitWidth 是"我希望多宽"，外层布局会读它
    implicitHeight: Theme.controlHeight

    color: Theme.bgSurfaceAlt
    border.color: Theme.border
    border.width: 1
    radius: Theme.radiusSm

    Row {
        id: contentRow
        anchors.centerIn: parent                 // 内容整体居中（不是靠左 padding，因为宽度是自适应的）
        spacing: Theme.sp2

        Text {
            text: chip.label
            color: Theme.textSecondary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
        }
        Text {
            text: chip.value
            color: Theme.textPrimary
            font.family: Theme.fontMono          // 数值用等宽字体，数字变化时整体宽度稳定
            font.pixelSize: Theme.fsCaption
            font.bold: true
        }
    }
}
