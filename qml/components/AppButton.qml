import QtQuick
import QtQuick.Controls
import jjcom

Button {
    id: ctrl
    property color accentColor: Theme.accent
    property bool accent: false

    background: Rectangle {
        color: ctrl.accent ? ctrl.accentColor
                           : (ctrl.hovered ? Theme.bgSurfaceAlt : Theme.bgSurface)
        border.color: ctrl.accent ? ctrl.accentColor : Theme.borderStrong
        border.width: 1
        radius: Theme.radiusSm
    }

    contentItem: Text {
        text: ctrl.text
        color: ctrl.accent ? Theme.accentText : Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    implicitHeight: Theme.controlHeight
    padding: Theme.sp3
}
