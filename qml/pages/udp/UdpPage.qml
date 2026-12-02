import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.modules.udp
import jjcom

Item {
    id: page

    component LabelText: Text {
        property bool bold: false
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        font.bold: bold
        verticalAlignment: Text.AlignVCenter
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: configColumn.implicitHeight + Theme.sp4 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                id: configColumn
                anchors.fill: parent
                anchors.margins: Theme.sp4
                spacing: Theme.sp2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText { text: "本地端口" }

                    AppTextField {
                        Layout.preferredWidth: 100
                        text: UdpViewModel.localPort
                        enabled: !UdpViewModel.bound
                        inputMethodHints: Qt.ImhDigitsOnly
                        onTextChanged: {
                            const value = parseInt(text)   // UDP 只有绑定状态，端口得是整数
                            if (!isNaN(value))
                                UdpViewModel.localPort = value
                        }
                    }

                    Item { Layout.fillWidth: true }

                    ConnectionBadge {
                        connected: UdpViewModel.bound   // 无连接概念，用"端口已绑定"代替"已连接"
                        text: UdpViewModel.statusText
                    }

                    AppButton {
                        text: UdpViewModel.bound ? "解绑" : "绑定端口"
                        accent: !UdpViewModel.bound
                        Layout.preferredWidth: 96
                        onClicked: {
                            if (UdpViewModel.bound) {
                                UdpViewModel.unbindPort()
                            } else if (!UdpViewModel.bindPort()) {
                                errorDialog.open()
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText { text: "目标地址" }

                    AppTextField {
                        Layout.preferredWidth: 180
                        text: UdpViewModel.targetHost
                        enabled: !UdpViewModel.bound
                        onTextChanged: UdpViewModel.targetHost = text
                    }

                    LabelText { text: "目标端口" }

                    AppTextField {
                        Layout.preferredWidth: 100
                        text: UdpViewModel.targetPort
                        enabled: !UdpViewModel.bound
                        inputMethodHints: Qt.ImhDigitsOnly
                        onTextChanged: {
                            const value = parseInt(text)
                            if (!isNaN(value))
                                UdpViewModel.targetPort = value
                        }
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        MessageLogPanel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            messageModel: UdpViewModel.messages
            rxText: UdpViewModel.rxBytes + " B"
            txText: UdpViewModel.txBytes + " B"
            hexDisplay: UdpViewModel.hexDisplay
            onHexToggled: (enabled) => UdpViewModel.hexDisplay = enabled
            onClearRequested: UdpViewModel.clearMessages()
        }

        SendPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            hexSend: UdpViewModel.hexSend
            canSend: UdpViewModel.bound
            placeholder: UdpViewModel.hexSend ? "输入 HEX，例如：AA BB 01"
                                             : "输入要发送的文本"
            onHexToggled: (enabled) => UdpViewModel.hexSend = enabled
            onSendRequested: (text) => {
                if (!UdpViewModel.sendText(text))
                    errorDialog.open()
            }
        }
    }

    InformationDialog {
        id: errorDialog
        dialogLevel: 2
        messageText: UdpViewModel.lastError
    }
}
