import QtQuick
import QtQuick.Controls
import jjcom

Button {
    id: ctrl
    property string glyph: ""                    // 自定义属性：用字符当图标（如 "☀" "☾"），省去图片资源

    background: Rectangle {                      // 插槽：默认 Button 有底框，这里改成"只在悬停时显底色"
        color: ctrl.hovered ? Theme.bgSurfaceAlt : "transparent"
        radius: Theme.radiusSm
    }

    contentItem: Text {                          // 插槽：显示那个字符
        text: ctrl.glyph
        color: Theme.textPrimary
        font.pixelSize: Theme.fsTitle
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    implicitWidth: Theme.iconButtonSize          // 期望尺寸 28×28，方形图标按钮
    implicitHeight: Theme.iconButtonSize
    padding: 0                                   // 去掉内边距，让字符正好居中
}
