import QtQuick
import QtQuick.Controls
import jjcom.core
import jjcom

Rectangle {
    id: sideNav
    color: Theme.bgSurface
    border.color: Theme.border
    border.width: 0

    Column {
        anchors.fill: parent
        anchors.margins: Theme.sp2
        spacing: Theme.sp1

        Repeater {                              // 按模型批量生成子项：模型里有几项就造几个 Rectangle，
                                                 // 每个委托里可以用 index / modelData，模型是对象列表时可写 model.字段名
            model: AppRouter.navigation

            Rectangle {
                width: parent ? parent.width : 0 // 委托在 Column 里，取容器宽度；parent 可能为空，加保护
                height: Theme.controlHeight
                radius: Theme.radiusSm
                color: (AppRouter.currentModuleId === model.moduleId)
                       ? Theme.accent : (mouseArea.containsMouse ? Theme.bgSurfaceAlt : "transparent")
                                                 // 三态：当前选中 / 悬停 / 普通

                Row {
                    anchors.fill: parent
                    anchors.margins: Theme.sp2
                    spacing: Theme.sp2

                    Text {
                        text: model.iconText    // 直接读模型的字段，角色名由模型提供
                        color: (AppRouter.currentModuleId === model.moduleId)
                               ? Theme.accentText : Theme.textSecondary
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsCaption
                        font.bold: true
                        verticalAlignment: Text.AlignVCenter
                    }
                    Text {
                        text: model.displayName
                        color: (AppRouter.currentModuleId === model.moduleId)
                               ? Theme.accentText : Theme.textPrimary
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsBody
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                MouseArea {                     // 交互层叠在视觉层上；id 只在当前委托作用域内可见
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true          // 打开"鼠标划过"事件，否则 containsMouse 恒为 false
                    onClicked: AppRouter.openModule(model.moduleId)
                }
            }
        }
    }
}
