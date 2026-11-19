import QtQuick
import QtQuick.Controls
import jjcom

ComboBox {
    id: ctrl

    background: Rectangle {
        color: Theme.bgSurface
        border.color: Theme.borderStrong
        border.width: 1
        radius: Theme.radiusSm
    }

    contentItem: Text {
        text: ctrl.displayText
        color: Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        verticalAlignment: Text.AlignVCenter
        leftPadding: Theme.sp2
        elide: Text.ElideRight
    }

    indicator: Canvas { visible: false }

    popup: Popup {
        y: ctrl.height - 1
        width: ctrl.width
        implicitHeight: contentItem.implicitHeight
        padding: 1

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: ctrl.popup.visible ? ctrl.delegateModel : null
            currentIndex: ctrl.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator { }
        }
    }

    implicitHeight: Theme.controlHeight
}
