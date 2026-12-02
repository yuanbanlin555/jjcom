import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.modules.tcp_client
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
            Layout.preferredHeight: configLayout.implicitHeight + Theme.sp4 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            RowLayout {
                id: configLayout
                anchors.fill: parent
                anchors.margins: Theme.sp4
                spacing: Theme.sp2

                LabelText { text: "服务器地址" }

                AppTextField {
                    Layout.preferredWidth: 200
                    text: TcpClientViewModel.host        // 单向：C++ 值 → 输入框
                    enabled: !TcpClientViewModel.connected
                    onTextChanged: TcpClientViewModel.host = text   // 反向回写；值相同时不会再触发，所以不会死循环
                }

                LabelText { text: "端口" }

                AppTextField {
                    Layout.preferredWidth: 100
                    text: TcpClientViewModel.port
                    enabled: !TcpClientViewModel.connected
                    inputMethodHints: Qt.ImhDigitsOnly
                    onTextChanged: {
                        const value = parseInt(text)   // 输入框里是字符串，端口要的是整型
                        if (!isNaN(value))             // 空串或半截输入会得到 NaN，必须挡掉，否则 C++ 侧收到非法值
                            TcpClientViewModel.port = value
                    }
                }

                Item { Layout.fillWidth: true }

                ConnectionBadge {
                    connected: TcpClientViewModel.connected
                    text: TcpClientViewModel.statusText
                }

                AppButton {
                    text: TcpClientViewModel.connected ? "断开" : "连接"
                    accent: !TcpClientViewModel.connected
                    Layout.preferredWidth: 90
                    onClicked: {
                        if (TcpClientViewModel.connected) {
                            TcpClientViewModel.disconnectFromServer()
                        } else if (!TcpClientViewModel.connectToServer()) {
                            errorDialog.open()
                        }
                    }
                }
            }
        }

        MessageLogPanel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            messageModel: TcpClientViewModel.messages
            rxText: TcpClientViewModel.rxBytes + " B"
            txText: TcpClientViewModel.txBytes + " B"
            hexDisplay: TcpClientViewModel.hexDisplay
            onHexToggled: (enabled) => TcpClientViewModel.hexDisplay = enabled
            onClearRequested: TcpClientViewModel.clearMessages()
        }

        SendPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            hexSend: TcpClientViewModel.hexSend
            canSend: TcpClientViewModel.connected
            placeholder: TcpClientViewModel.hexSend ? "输入 HEX，例如：AA BB 01"
                                                  : "输入要发送的文本"
            onHexToggled: (enabled) => TcpClientViewModel.hexSend = enabled
            onSendRequested: (text) => {
                if (!TcpClientViewModel.sendText(text))
                    errorDialog.open()
            }
        }
    }

    InformationDialog {
        id: errorDialog
        dialogLevel: 2
        messageText: TcpClientViewModel.lastError
    }
}
