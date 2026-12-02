import QtQuick
import QtQuick.Controls
import jjcom

CheckBox {
    id: ctrl

    indicator: Rectangle {                       // 插槽：换掉方框（勾选标记），注意 indicator 是"附加在外"的层，
                                                 // 它的 x/y 要自己按左内距和居中算，控件不会帮你摆
        implicitWidth: 16
        implicitHeight: 16
        x: ctrl.leftPadding                      // 左对齐到控件内边距
        y: parent.height / 2 - height / 2        // 垂直居中
        radius: Theme.radiusSm
        border.color: ctrl.checked ? Theme.accent : Theme.borderStrong
        color: ctrl.checked ? Theme.accent : Theme.bgSurface

        Rectangle {                              // 勾选后在里面画个小方块当"勾"
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 2
            color: "white"
            visible: ctrl.checked               // 绑定：checked 一变，方块自动显隐
        }
    }

    contentItem: Text {                          // 插槽：换掉文字部件
        text: ctrl.text
        color: Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        verticalAlignment: Text.AlignVCenter
        leftPadding: ctrl.indicator.width + ctrl.spacing   // 文字让出方框宽度+间距，避免和方框重叠
    }

    implicitHeight: Theme.controlHeight
}
