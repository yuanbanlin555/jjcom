import QtQuick
import QtQuick.Controls
import jjcom

TextField {
    id: ctrl

    background: Rectangle {                     // 插槽：只换背景，输入逻辑(光标/输入法/选中)仍用 TextField 自带
        color: Theme.bgSurface
        border.color: ctrl.activeFocus ? Theme.accent : Theme.borderStrong   // activeFocus：是否有键盘焦点
        border.width: 1
        radius: Theme.radiusSm
    }

    color: Theme.textPrimary
    selectionColor: Theme.selection             // 选中文字时的底色
    selectedTextColor: Theme.textPrimary        // 选中文字时的字色
    font.family: Theme.fontMono
    font.pixelSize: Theme.fsBody

    placeholderTextColor: Theme.textMuted       // 空内容时占位提示文字的颜色

    implicitHeight: Theme.controlHeight
    leftPadding: Theme.sp2                      // 控件级 padding：文字距边框的距离（不同于 contentItem 内部的 padding）
    rightPadding: Theme.sp2
}
