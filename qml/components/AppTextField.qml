import QtQuick
import QtQuick.Controls
import jjcom

TextField {
    id: ctrl

    background: Rectangle {
        color: Theme.bgSurface
        border.color: ctrl.activeFocus ? Theme.accent : Theme.borderStrong
        border.width: 1
        radius: Theme.radiusSm
    }

    color: Theme.textPrimary
    selectionColor: Theme.selection
    selectedTextColor: Theme.textPrimary
    font.family: Theme.fontMono
    font.pixelSize: Theme.fsBody

    placeholderTextColor: Theme.textMuted

    implicitHeight: Theme.controlHeight
    leftPadding: Theme.sp2
    rightPadding: Theme.sp2
}
