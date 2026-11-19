import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom

Rectangle {
    id: panel

    property bool   hexSend: false
    property bool   canSend: false
    property string placeholder: "输入要发送的文本"

    signal hexToggled(bool enabled)
    signal sendRequested(string text)

    color: Theme.bgSurface
    border.color: Theme.border
    border.width: 1
    radius: Theme.radiusMd

    function clear() { txArea.text = "" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp2
        spacing: Theme.sp2

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2

            Text {
                text: "发送数据"
                color: Theme.textPrimary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsBody
                font.bold: true
            }

            Item { Layout.fillWidth: true }

            AppCheckBox {
                id: timedCheck
                text: "定时发送"
                enabled: panel.canSend
            }

            AppTextField {
                id: intervalField
                Layout.preferredWidth: 64
                text: "1000"
                horizontalAlignment: Text.AlignHCenter
                inputMethodHints: Qt.ImhDigitsOnly
                validator: IntValidator { bottom: 1; top: 600000 }
            }

            Text {
                text: "ms"
                color: Theme.textSecondary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
                verticalAlignment: Text.AlignVCenter
            }

            AppButton {
                text: "多字符发送"
                Layout.preferredWidth: 96
                onClicked: multiSendDialog.open()
            }

            AppCheckBox {
                text: "HEX 发送"
                checked: panel.hexSend
                onToggled: panel.hexToggled(checked)
            }

            AppButton {
                text: "清空"
                Layout.preferredWidth: 56
                onClicked: txArea.text = ""
            }

            AppButton {
                text: "发送"
                accent: true
                Layout.preferredWidth: 72
                enabled: panel.canSend
                onClicked: panel.sendRequested(txArea.text)
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            TextArea {
                id: txArea
                placeholderText: panel.placeholder
                wrapMode: Text.WrapAnywhere
                color: Theme.txText
                font.family: Theme.fontMono
                font.pixelSize: Theme.fsCaption
                background: Rectangle {
                    color: Theme.bgBase
                    radius: Theme.radiusSm
                }
            }
        }
    }

    // 定时发送：按设置间隔重复发送输入框内容，断开连接或输入为空时自动暂停
    Timer {
        id: timedTimer
        interval: Math.max(1, parseInt(intervalField.text) || 1000)
        repeat: true
        running: timedCheck.checked && panel.canSend && txArea.text.length > 0
        onTriggered: panel.sendRequested(txArea.text)
    }

    MultiSendDialog {
        id: multiSendDialog
        canSend: panel.canSend
        onSendRequested: (text) => panel.sendRequested(text)
    }

    onCanSendChanged: {
        if (!canSend) {
            timedCheck.checked = false
            if (multiSendDialog.running)
                multiSendDialog.stopSend()
        }
    }
}
