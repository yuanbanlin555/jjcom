import QtQuick
import QtQuick.Controls
import jjcom

CheckBox {
    id: ctrl

    indicator: Rectangle {
        implicitWidth: 16
        implicitHeight: 16
        x: ctrl.leftPadding
        y: parent.height / 2 - height / 2
        radius: Theme.radiusSm
        border.color: ctrl.checked ? Theme.accent : Theme.borderStrong
        color: ctrl.checked ? Theme.accent : Theme.bgSurface

        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 2
            color: "white"
            visible: ctrl.checked
        }
    }

    contentItem: Text {
        text: ctrl.text
        color: Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        verticalAlignment: Text.AlignVCenter
        leftPadding: ctrl.indicator.width + ctrl.spacing
    }

    implicitHeight: Theme.controlHeight
}
