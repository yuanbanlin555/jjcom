import QtQuick
import QtQuick.Controls
import jjcom

// 通用滑块：统一使用主题色，供演示页面与后续参数面板复用
Slider {
    id: control

    implicitHeight: Theme.controlHeight

    background: Rectangle {                      // 插槽：换掉默认轨道。Rect 的几何要自己按 availableWidth/Height 算
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2   // 垂直居中于可用区域
        width: control.availableWidth            // 可用宽度 = 控件宽度减去左右 padding
        height: 4
        radius: 2
        color: Theme.border

        Rectangle {                              // 已滑过的一段（进度填充）
            width: control.visualPosition * parent.width   // visualPosition: 0~1 的位置（已按从右到左的布局方向校正过）
            height: parent.height
            radius: 2
            color: control.enabled ? Theme.accent : Theme.textMuted
        }
    }

    handle: Rectangle {                          // 插槽：滑块手柄（注意 Slider 用的是 handle 属性，不是 contentItem）
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)  // 减去手柄宽度，避免到端点时溢出
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: 14
        height: 14
        radius: 7
        color: Theme.bgElevated
        border.color: control.enabled ? Theme.accent : Theme.textMuted
        border.width: 1
    }
}
