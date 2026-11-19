import QtQuick
import QtQuick.Controls
import jjcom

Button {
    id: ctrl
    property string glyph: ""

    background: Rectangle {
        color: ctrl.hovered ? Theme.bgSurfaceAlt : "transparent"
        radius: Theme.radiusSm
    }

    contentItem: Text {
        text: ctrl.glyph
        color: Theme.textPrimary
        font.pixelSize: Theme.fsTitle
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    implicitWidth: Theme.iconButtonSize
    implicitHeight: Theme.iconButtonSize
    padding: 0
}
