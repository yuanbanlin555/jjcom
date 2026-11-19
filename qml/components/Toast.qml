import QtQuick
import QtQuick.Controls
import jjcom

Rectangle {
    id: toast
    property string message: ""
    property int level: 1   // 0=Info, 1=Warn, 2=Error

    color: level === 2 ? "#3A1F1F" : (level === 1 ? "#3A2F10" : Theme.bgElevated)
    border.color: level === 2 ? Theme.danger : (level === 1 ? Theme.warning : Theme.borderStrong)
    border.width: 1
    radius: Theme.radiusMd

    visible: message.length > 0

    Text {
        anchors.fill: parent
        anchors.margins: Theme.sp3
        text: toast.message
        color: Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        wrapMode: Text.WordWrap
    }
}
