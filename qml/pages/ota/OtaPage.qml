import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import jjcom.modules.ota
import jjcom

Item {
    id: page

    readonly property bool serialMode: OtaView.mode === "serial"
    // 派生属性：C++ 里 mode 是字符串，QML 侧统一用这个布尔做显示/互斥判断
    readonly property var baudRates: [9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600]
    // 数字数组：与端口名那种字符串数组不同，这里不做 String() 转换就能直接 indexOf

    component LabelText: Text {
        property bool bold: false
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        font.bold: bold
        verticalAlignment: Text.AlignVCenter
    }

    function logColor(line) {
        // 按日志行前缀上色：indexOf(...) === 0 就是"以该标记开头"
        if (line.indexOf("[ERR]") === 0) return Theme.danger
        if (line.indexOf("[OK]") === 0) return Theme.success
        if (line.indexOf("[SEC]") === 0) return Theme.accentHover
        if (line.indexOf("[TX]") === 0) return Theme.accent
        if (line.indexOf("[RX]") === 0) return Theme.warning
        return Theme.textSecondary
    }

    FileDialog {
        id: fileDialog
        title: "选择固件文件"
        nameFilters: ["签名固件 (*.ota)", "裸固件 (*.bin)", "所有文件 (*)"]
        onAccepted: OtaView.selectFile(selectedFile)
    }

    ColumnLayout {
        id: rootLayout
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        // ============ 升级通道与连接参数 ============
        Rectangle {
            id: channelCard
            Layout.fillWidth: true
            Layout.preferredHeight: channelColumn.implicitHeight + Theme.sp4 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                id: channelColumn
                anchors.fill: parent
                anchors.margins: Theme.sp4
                spacing: Theme.sp2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText { text: "升级通道" }

                    AppComboBox {
                        Layout.preferredWidth: 180
                        model: ["串口直连 (STM32 Bootloader)", "WiFi TCP (ESP32 透传)"]
                        currentIndex: page.serialMode ? 0 : 1
                        enabled: !OtaView.running
                        onActivated: (index) => OtaView.mode = (index === 0 ? "serial" : "tcp")
                    }

                    Item { Layout.fillWidth: true }

                    LabelText {
                        text: page.serialMode ? "ASCII 命令 'u'/'H'/'B'/'D'/'E'/'R'"
                                              : "ESP32 TCP 透传，底层仍为 ASCII 协议"
                        color: Theme.textMuted
                    }
                }

                // ---- 串口参数 ----
                RowLayout {
                    id: serialRow
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    visible: page.serialMode

                    LabelText { text: "串口" }

                    AppComboBox {
                        Layout.preferredWidth: 110
                        model: OtaView.availablePorts
                        currentIndex: model ? model.indexOf(OtaView.portName) : -1
                        // 先判空：端口列表还没加载时 model 可能是 null，直接 indexOf 会报 TypeError
                        enabled: !OtaView.running
                        onActivated: (index) => OtaView.portName = model[index]
                    }

                    AppButton {
                        text: "刷新"
                        Layout.preferredWidth: 56
                        enabled: !OtaView.running
                        onClicked: OtaView.refreshPorts()
                    }

                    LabelText {
                        visible: OtaView.availablePorts.length === 0
                        text: "未检测到串口"
                        color: Theme.warning
                    }

                    LabelText { text: "波特率" }

                    AppComboBox {
                        Layout.preferredWidth: 110
                        model: page.baudRates
                        currentIndex: page.baudRates.indexOf(OtaView.baudRate)
                        enabled: !OtaView.running
                        onActivated: (index) => OtaView.baudRate = page.baudRates[index]
                    }

                    Item { Layout.fillWidth: true }

                    LabelText {
                        text: "OTA 使用独立连接，请先关闭串口页对同一端口的占用"
                        color: Theme.textMuted
                    }
                }

                // ---- WiFi TCP 参数 ----
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    visible: !page.serialMode

                    LabelText { text: "ESP32 地址" }

                    AppTextField {
                        Layout.preferredWidth: 220
                        text: OtaView.esp32Address
                        enabled: !OtaView.running
                        placeholderText: "如 192.168.4.1:8080"
                        onTextEdited: OtaView.esp32Address = text
                    }

                    LabelText {
                        text: "IP:端口，默认 8080"
                        color: Theme.textMuted
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        // ============ 固件文件 ============
        Rectangle {
            id: fileCard
            Layout.fillWidth: true
            Layout.preferredHeight: fileColumn.implicitHeight + Theme.sp4 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                id: fileColumn
                anchors.fill: parent
                anchors.margins: Theme.sp4
                spacing: Theme.sp2

                RowLayout {
                    id: fileRow
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText { text: "固件文件" }

                    AppTextField {
                        Layout.fillWidth: true
                        readOnly: true
                        text: OtaView.filePath
                        placeholderText: "选择 .ota 签名包 或 .bin 裸固件"
                    }

                    AppButton {
                        text: "选择文件..."
                        Layout.preferredWidth: 96
                        enabled: !OtaView.running
                        onClicked: fileDialog.open()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    Text {
                        text: OtaView.hasFile
                              ? OtaView.fileName + "  |  " + OtaView.fileSize + " bytes  |  CRC32 " + OtaView.crcText
                              : "尚未选择固件文件"
                        color: OtaView.hasFile ? Theme.textPrimary : Theme.textMuted
                        font.family: Theme.fontMono
                        font.pixelSize: Theme.fsCaption
                        elide: Text.ElideMiddle   // 中间省略：路径太长时保留开头目录和结尾文件名
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        visible: OtaView.hasFile
                        width: signedText.implicitWidth + Theme.sp3 * 2
                        height: signedText.implicitHeight + Theme.sp1 * 2
                        radius: Theme.radiusSm
                        color: OtaView.signedPackage ? Theme.bubbleRxBg : Theme.bgSurfaceAlt
                        border.color: OtaView.signedPackage ? Theme.success : Theme.border
                        border.width: 1

                        Text {
                            id: signedText
                            anchors.centerIn: parent
                            text: OtaView.signedPackage ? "已签名 (.ota)" : "裸件 (.bin)"
                            color: OtaView.signedPackage ? Theme.success : Theme.textSecondary
                            font.family: Theme.fontUi
                            font.pixelSize: Theme.fsCaption
                        }
                    }
                }
            }
        }

        // ============ 烧录进度 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: progressColumn.implicitHeight + Theme.sp4 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                id: progressColumn
                anchors.fill: parent
                anchors.margins: Theme.sp4
                spacing: Theme.sp2

                ProgressBar {
                    id: bar
                    Layout.fillWidth: true
                    implicitHeight: 18
                    from: 0
                    to: 100
                    value: OtaView.progress
                    indeterminate: false

                    background: Rectangle {
                        implicitHeight: 18
                        color: Theme.bgSurfaceAlt
                        border.color: Theme.border
                        border.width: 1
                        radius: 9
                    }

                    contentItem: Item {
                        // contentItem 是进度条"已填充段"的插槽；visualPosition 是 0~1 的归一化进度，
                        // 比 value/to 更稳（考虑从右往左布局等情况）
                        Rectangle {
                            width: bar.visualPosition * parent.width
                            height: parent.height
                            radius: 9
                            color: OtaView.statusText.indexOf("失败") === 0 ? Theme.danger : Theme.accent
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    LabelText {
                        text: "状态: " + OtaView.statusText
                        bold: true
                        color: OtaView.statusText.indexOf("失败") === 0 ? Theme.danger
                             : (OtaView.statusText === "升级完成" ? Theme.success : Theme.textPrimary)
                    }

                    Item { Layout.fillWidth: true }

                    LabelText {
                        text: OtaView.progressDetail
                        color: Theme.textMuted
                    }
                }
            }
        }

        // ============ 操作按钮 ============
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2

            AppButton {
                text: "开始烧录"
                accent: true
                Layout.preferredWidth: 110
                enabled: OtaView.hasFile && !OtaView.running
                onClicked: OtaView.start()
            }

            AppButton {
                text: "取消"
                Layout.preferredWidth: 90
                enabled: OtaView.running
                onClicked: OtaView.cancel()
            }

            Item { Layout.fillWidth: true }
        }

        // ============ 升级日志 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.sp3
                spacing: Theme.sp2

                RowLayout {
                    Layout.fillWidth: true

                    LabelText {
                        text: "升级日志"
                        bold: true
                    }

                    Item { Layout.fillWidth: true }

                    LabelText {
                        text: OtaView.logs.length + " 行"
                        color: Theme.textMuted
                    }

                    AppButton {
                        text: "清空"
                        Layout.preferredWidth: 64
                        onClicked: OtaView.clearLogs()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bgBase
                    border.color: Theme.border
                    border.width: 1
                    radius: Theme.radiusSm

                    ListView {
                        id: logList
                        anchors.fill: parent
                        anchors.margins: Theme.sp2
                        clip: true
                        spacing: 2
                        model: OtaView.logs

                        delegate: Text {
                            width: logList.width
                            text: modelData
                            color: page.logColor(modelData)
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                            wrapMode: Text.WrapAnywhere
                        }
                    }

                    Connections {
                        target: OtaView
                        function onLogsChanged() {
                            logList.positionViewAtEnd()   // 每来一条日志就贴到底，相当于终端行为
                        }
                    }
                }
            }
        }
    }
}
