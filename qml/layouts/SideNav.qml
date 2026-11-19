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

        Repeater {
            model: AppRouter.navigation

            Rectangle {
                width: parent ? parent.width : 0
                height: Theme.controlHeight
                radius: Theme.radiusSm
                color: (AppRouter.currentModuleId === model.moduleId)
                       ? Theme.accent : (mouseArea.containsMouse ? Theme.bgSurfaceAlt : "transparent")

                Row {
                    anchors.fill: parent
                    anchors.margins: Theme.sp2
                    spacing: Theme.sp2

                    Text {
                        text: model.iconText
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

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: AppRouter.openModule(model.moduleId)
                }
            }
        }
    }
}
