import QtQuick
import QtQuick.Controls
import jjcom

Column {
    id: panel
    property string title: ""
    spacing: Theme.sp2

    Text {
        text: panel.title
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsSubtitle
        font.bold: true
        visible: panel.title.length > 0
    }
}
