import QtQuick
import QtQuick.Controls
import jjcom

Button {
    id: ctrl
    property color accentColor: Theme.accent     // 自定义属性：主色调，默认取主题的 accent
    property bool accent: false                  // 开关：true 时画成"主按钮"（实心强调色）

    background: Rectangle {                      // 插槽：换掉 Button 默认背景
        color: ctrl.accent ? ctrl.accentColor
                           : (ctrl.hovered ? Theme.bgSurfaceAlt : Theme.bgSurface)
        border.color: ctrl.accent ? ctrl.accentColor : Theme.borderStrong
        border.width: 1
        radius: Theme.radiusSm
    }

    contentItem: Text {                          // 插槽：换掉默认文字部件，
                                                 // 换掉后 Button.text 不会自动显示，必须自己写 text: ctrl.text
        text: ctrl.text
        color: ctrl.accent ? Theme.accentText : Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight                   // 文字过长时右侧省略
    }

    implicitHeight: Theme.controlHeight          // 期望高度：控件统一 30px
    padding: Theme.sp3                           // 内边距，contentItem 的可摆放区域由它决定
}
