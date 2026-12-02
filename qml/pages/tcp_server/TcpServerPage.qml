import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.modules.tcp_server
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

                    LabelText { text: "监听地址" }

                    AppTextField {
                        Layout.preferredWidth: 160
                        text: TcpServerViewModel.listenAddress
                        enabled: !TcpServerViewModel.listening
                        onTextChanged: TcpServerViewModel.listenAddress = text
                    }

                    LabelText { text: "端口" }

                    AppTextField {
                        Layout.preferredWidth: 100
                        text: TcpServerViewModel.port
                        enabled: !TcpServerViewModel.listening
                        inputMethodHints: Qt.ImhDigitsOnly
                        onTextChanged: {
                            const value = parseInt(text)   // 字符串转整型
                            if (!isNaN(value))             // NaN（空串/输入中途）时保持原端口不动
                                TcpServerViewModel.port = value
                        }
                    }

                    Item { Layout.fillWidth: true }

                    ConnectionBadge {
                        connected: TcpServerViewModel.listening
                        text: TcpServerViewModel.statusText
                    }

                    AppButton {
                        text: TcpServerViewModel.listening ? "停止" : "启动监听"
                        accent: !TcpServerViewModel.listening
                        Layout.preferredWidth: 96
                        onClicked: {
                            if (TcpServerViewModel.listening) {
                                TcpServerViewModel.stopServer()
                            } else if (!TcpServerViewModel.startServer()) {
                                errorDialog.open()
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText { text: "在线客户端：" + TcpServerViewModel.clientCount }

                    LabelText { text: "发送目标" }

                    AppComboBox {
                        Layout.preferredWidth: 200
                        model: ["全部客户端"].concat(TcpServerViewModel.clients)
                        // concat 把字符串数组和 C++ 给的客户端名数组拼成一份新数组；
                        // 每次 clients 变化都会重算，等于整份模型重建
                        currentIndex: TcpServerViewModel.targetIndex   // 下标由 C++ 保存，QML 只做展示
                        enabled: TcpServerViewModel.listening
                        onActivated: (index) => TcpServerViewModel.targetIndex = index
                        // 选完回写 C++，C++ 再发 targetIndexChanged 校正 currentIndex（同值不会二次触发）
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        MessageLogPanel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            messageModel: TcpServerViewModel.messages
            rxText: TcpServerViewModel.rxBytes + " B"
            txText: TcpServerViewModel.txBytes + " B"
            hexDisplay: TcpServerViewModel.hexDisplay
            onHexToggled: (enabled) => TcpServerViewModel.hexDisplay = enabled
            onClearRequested: TcpServerViewModel.clearMessages()
        }

        SendPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            hexSend: TcpServerViewModel.hexSend
            canSend: TcpServerViewModel.listening
            placeholder: TcpServerViewModel.hexSend ? "输入 HEX，例如：AA BB 01"
                                                  : "输入要发送的文本"
            onHexToggled: (enabled) => TcpServerViewModel.hexSend = enabled
            onSendRequested: (text) => {
                if (!TcpServerViewModel.sendText(text))
                    errorDialog.open()
            }
        }
    }

    InformationDialog {
        id: errorDialog
        dialogLevel: 2
        messageText: TcpServerViewModel.lastError
    }
}
