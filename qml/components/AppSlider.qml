import QtQuick
import QtQuick.Controls
import jjcom

// 通用滑块：统一使用主题色，供演示页面与后续参数面板复用
Slider {
    id: control

    implicitHeight: Theme.controlHeight

    background: Rectangle {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: 4
        radius: 2
        color: Theme.border

        Rectangle {
            width: control.visualPosition * parent.width
            height: parent.height
            radius: 2
            color: control.enabled ? Theme.accent : Theme.textMuted
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: 14
        height: 14
        radius: 7
        color: Theme.bgElevated
        border.color: control.enabled ? Theme.accent : Theme.textMuted
        border.width: 1
    }
}
