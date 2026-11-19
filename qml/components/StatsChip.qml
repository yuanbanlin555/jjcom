import QtQuick
import QtQuick.Controls
import jjcom

Rectangle {
    id: chip
    property string label: ""
    property string value: ""

    implicitWidth: contentRow.implicitWidth + Theme.sp3 * 2
    implicitHeight: Theme.controlHeight

    color: Theme.bgSurfaceAlt
    border.color: Theme.border
    border.width: 1
    radius: Theme.radiusSm

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: Theme.sp2

        Text {
            text: chip.label
            color: Theme.textSecondary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
        }
        Text {
            text: chip.value
            color: Theme.textPrimary
            font.family: Theme.fontMono
            font.pixelSize: Theme.fsCaption
            font.bold: true
        }
    }
}
