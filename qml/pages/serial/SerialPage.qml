import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.modules.serial
import jjcom

Item {
    id: page

    property var vm: SerialSessions.activeViewModel
    readonly property var ports: vm ? vm.availablePorts : []
    readonly property var portLabels: vm ? vm.availablePortLabels : []
    readonly property bool connected: vm ? vm.connected : false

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

        // ============ 会话标签栏 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.controlHeight + Theme.sp2 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            RowLayout {
                anchors.fill: parent
                anchors.margins: Theme.sp2
                spacing: Theme.sp1

                Repeater {
                    model: SerialSessions.sessions

                    Rectangle {
                        Layout.preferredWidth: tabRow.implicitWidth + Theme.sp4
                        Layout.preferredHeight: Theme.controlHeight - 2
                        radius: Theme.radiusSm
                        color: index === SerialSessions.currentIndex ? Theme.bgSurfaceAlt : "transparent"
                        border.color: index === SerialSessions.currentIndex ? Theme.accent : Theme.border
                        border.width: 1

                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            hoverEnabled: true
                            onClicked: (mouse) => {
                                if (mouse.button === Qt.RightButton)
                                    renameDialog.openFor(index)
                                else
                                    SerialSessions.setCurrentIndex(index)
                            }

                            ToolTip.visible: containsMouse
                            ToolTip.text: "左键切换 · 右键重命名"
                            ToolTip.delay: 600
                        }

                        Row {
                            id: tabRow
                            anchors.centerIn: parent
                            spacing: Theme.sp2

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: modelData.title
                                color: index === SerialSessions.currentIndex ? Theme.textPrimary
                                                                             : Theme.textSecondary
                                font.family: Theme.fontUi
                                font.pixelSize: Theme.fsBody
                                font.bold: index === SerialSessions.currentIndex
                            }

                            Rectangle {
                                width: 16
                                height: 16
                                anchors.verticalCenter: parent.verticalCenter
                                radius: 8
                                color: closeArea.containsMouse ? Theme.danger : "transparent"

                                Text {
                                    anchors.centerIn: parent
                                    text: "×"
                                    color: closeArea.containsMouse ? "#FFFFFF" : Theme.textMuted
                                    font.family: Theme.fontUi
                                    font.pixelSize: 13
                                }

                                MouseArea {
                                    id: closeArea
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: SerialSessions.closeSession(index)
                                }
                            }
                        }
                    }
                }

                AppButton {
                    text: "+ 新建会话"
                    Layout.preferredWidth: 96
                    onClicked: SerialSessions.createSession()
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: SerialSessions.activeKey
                    color: Theme.textMuted
                    font.family: Theme.fontMono
                    font.pixelSize: Theme.fsCaption
                }
            }
        }

        // ============ 参数配置 ============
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

                    LabelText { text: "串口" }

                    AppComboBox {
                        Layout.preferredWidth: 200
                        // 展示系统友好名，取下标仍按真实端口列表换算
                        model: page.portLabels
                        currentIndex: vm ? page.ports.indexOf(vm.portName) : -1
                        enabled: !page.connected && vm
                        onActivated: (index) => {
                            if (vm && index >= 0 && index < page.ports.length)
                                vm.portName = page.ports[index]
                        }
                    }

                    AppButton {
                        text: "刷新"
                        Layout.preferredWidth: 56
                        enabled: !page.connected
                        onClicked: if (vm) vm.refreshPorts()
                    }

                    LabelText {
                        visible: page.ports.length === 0
                        text: "未检测到串口，请连接设备后刷新"
                        color: Theme.warning
                    }

                    Item { Layout.fillWidth: true }

                    ConnectionBadge {
                        connected: page.connected
                        text: vm ? vm.statusText : "未打开"
                    }

                    AppButton {
                        text: page.connected ? "关闭串口" : "打开串口"
                        accent: !page.connected
                        Layout.preferredWidth: 96
                        enabled: vm
                        onClicked: {
                            if (!vm)
                                return
                            if (vm.connected) {
                                vm.closePort()
                            } else if (!vm.openPort()) {
                                errorDialog.open()
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText { text: "波特率" }
                    AppComboBox {
                        Layout.preferredWidth: 104
                        model: ["9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"]
                        currentIndex: vm ? model.indexOf(String(vm.baudRate)) : 4
                        enabled: !page.connected && vm
                        onActivated: (index) => vm.baudRate = parseInt(model[index])
                    }

                    LabelText { text: "数据位" }
                    AppComboBox {
                        Layout.preferredWidth: 64
                        model: ["5", "6", "7", "8"]
                        currentIndex: vm ? model.indexOf(String(vm.dataBits)) : 3
                        enabled: !page.connected && vm
                        onActivated: (index) => vm.dataBits = parseInt(model[index])
                    }

                    LabelText { text: "校验" }
                    AppComboBox {
                        Layout.preferredWidth: 88
                        model: ["None", "Odd", "Even"]
                        currentIndex: vm ? model.indexOf(vm.parity) : 0
                        enabled: !page.connected && vm
                        onActivated: (index) => vm.parity = model[index]
                    }

                    LabelText { text: "停止位" }
                    AppComboBox {
                        Layout.preferredWidth: 72
                        model: ["1", "1.5", "2"]
                        currentIndex: vm ? model.indexOf(vm.stopBits) : 0
                        enabled: !page.connected && vm
                        onActivated: (index) => vm.stopBits = model[index]
                    }

                    LabelText { text: "流控" }
                    AppComboBox {
                        Layout.preferredWidth: 100
                        model: ["None", "Hardware", "Software"]
                        currentIndex: vm ? model.indexOf(vm.flowControl) : 0
                        enabled: !page.connected && vm
                        onActivated: (index) => vm.flowControl = model[index]
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        MessageLogPanel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            messageModel: vm ? vm.messages : null
            rxText: vm ? vm.rxBytes + " B" : "-"
            txText: vm ? vm.txBytes + " B" : "-"
            hexDisplay: vm ? vm.hexDisplay : false
            onHexToggled: (enabled) => { if (vm) vm.hexDisplay = enabled }
            onClearRequested: if (vm) vm.clearMessages()
        }

        SendPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            hexSend: vm ? vm.hexSend : false
            canSend: page.connected
            placeholder: (vm && vm.hexSend) ? "输入 HEX，例如：AA BB 01"
                                           : "输入要发送的文本"
            onHexToggled: (enabled) => { if (vm) vm.hexSend = enabled }
            onSendRequested: (text) => {
                if (vm && !vm.sendText(text))
                    errorDialog.open()
            }
        }
    }

    Popup {
        id: renameDialog
        property int sessionIndex: -1
        modal: true
        focus: true
        anchors.centerIn: Overlay.overlay
        width: 320
        padding: Theme.sp4

        background: Rectangle {
            color: Theme.bgSurface
            border.color: Theme.borderStrong
            border.width: 1
            radius: Theme.radiusMd
        }

        function openFor(index) {
            if (index < 0 || index >= SerialSessions.sessions.length)
                return
            sessionIndex = index
            renameField.text = SerialSessions.sessions[index].title
            open()
            renameField.forceActiveFocus()
            renameField.selectAll()
        }

        contentItem: ColumnLayout {
            spacing: Theme.sp2

            Text {
                text: "重命名会话"
                color: Theme.textPrimary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsBody
                font.bold: true
            }

            AppTextField {
                id: renameField
                Layout.fillWidth: true
                placeholderText: "输入会话名称"
                Keys.onReturnPressed: renameDialog.commit()
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp2

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "取消"
                    Layout.preferredWidth: 72
                    onClicked: renameDialog.close()
                }
                AppButton {
                    text: "确定"
                    accent: true
                    Layout.preferredWidth: 72
                    onClicked: renameDialog.commit()
                }
            }
        }

        function commit() {
            SerialSessions.renameSession(sessionIndex, renameField.text)
            close()
        }
    }

    InformationDialog {
        id: errorDialog
        dialogLevel: 2
        messageText: vm ? vm.lastError : ""
    }
}
