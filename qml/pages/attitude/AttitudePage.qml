import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom
import jjcom.modules.attitude

// 姿态仪表：绑定 N200Pro 惯导（HI13 模组）实时数据
// 数据链路：串口 -> N200DeviceWorker（HI91 解析 + RFU/ENU -> FRD/NED）-> AttitudeViewModel
// 页面可纵向滚动：窗口高度不足时出现滚动条，也能用滚轮/拖动查看下半部分
Item {
    id: page

    readonly property var vm: AttitudeViewModel

    component LabelText: Text {
        property bool bold: false
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        font.bold: bold
        verticalAlignment: Text.AlignVCenter
    }

    // 单个传感器读数：标签在左、数值在右，横向排布比"上下两行"更省高度
    component MetricRow: RowLayout {
        property string label: ""
        property string valueText: "—"
        Layout.fillWidth: true
        spacing: Theme.sp2

        Text {
            Layout.preferredWidth: 56
            text: parent.label
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
            elide: Text.ElideRight
        }

        Text {
            text: parent.valueText
            color: Theme.textPrimary
            font.family: Theme.fontMono
            font.pixelSize: Theme.fsBody
            font.bold: true
        }

        Item { Layout.fillWidth: true }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick
        contentWidth: width
        contentHeight: contentColumn.height + Theme.sp4 * 2

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: contentColumn
            x: Theme.sp4
            y: Theme.sp4
            width: flick.width - Theme.sp4 * 2
            // 窗口够高时撑满并让仪表区吃掉多余高度；窗口不够高时退回内容高度，由 Flickable 滚动
            height: Math.max(implicitHeight, flick.height - Theme.sp4 * 2)
            spacing: Theme.sp3

            // ============ 设备连接 ============
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: connectColumn.implicitHeight + Theme.sp4 * 2
                color: Theme.bgSurface
                border.color: Theme.border
                border.width: 1
                radius: Theme.radiusMd

                ColumnLayout {
                    id: connectColumn
                    anchors.fill: parent
                    anchors.margins: Theme.sp4
                    spacing: Theme.sp2

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.sp2

                        LabelText { text: "串口" }

                        AppComboBox {
                            Layout.preferredWidth: 260
                            model: page.vm.availablePortLabels
                            currentIndex: page.vm.availablePorts.indexOf(page.vm.portName)
                            enabled: !page.vm.connected
                            onActivated: (index) => {
                                if (index >= 0 && index < page.vm.availablePorts.length)
                                    page.vm.portName = page.vm.availablePorts[index]
                            }
                        }

                        AppButton {
                            text: "刷新"
                            Layout.preferredWidth: 56
                            enabled: !page.vm.connected
                            onClicked: page.vm.refreshPorts()
                        }

                        LabelText {
                            visible: page.vm.availablePorts.length === 0
                            text: "未检测到串口，请连接设备后刷新"
                            color: Theme.warning
                        }

                        Item { Layout.fillWidth: true }

                        ConnectionBadge {
                            connected: page.vm.connected
                            text: page.vm.statusText
                        }

                        AppButton {
                            text: "校平"
                            Layout.preferredWidth: 56
                            enabled: page.vm.connected
                            onClicked: page.vm.levelAttitude()
                        }

                        AppButton {
                            text: page.vm.connected ? "关闭串口" : "打开串口"
                            accent: !page.vm.connected
                            Layout.preferredWidth: 96
                            onClicked: {
                                if (page.vm.connected)
                                    page.vm.closePort()
                                else
                                    page.vm.openPort()
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.sp3

                        LabelText { text: "波特率" }

                        AppComboBox {
                            Layout.preferredWidth: 104
                            model: ["115200", "230400", "460800", "921600"]
                            currentIndex: Math.max(0, model.indexOf(String(page.vm.baudRate)))
                            enabled: !page.vm.connected
                            onActivated: (index) => page.vm.baudRate = parseInt(model[index])
                        }

                        LabelText {
                            Layout.fillWidth: true
                            text: "8N1 无流控 · 打开后自动下发 UNLOGALL / LOG HI91 ONTIME 0.01（100Hz）"
                            color: Theme.textMuted
                            elide: Text.ElideRight
                        }

                        Text {
                            text: "帧率 " + (page.vm.dataValid ? Math.round(page.vm.frameRate) + " Hz" : "—")
                            color: Theme.textSecondary
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                        }

                        Text {
                            text: "帧数 " + page.vm.frameCount
                            color: Theme.textSecondary
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                        }
                    }

                    // 打开失败 / 模块 ERR / 拔线等异常统一显示在这一行
                    LabelText {
                        Layout.fillWidth: true
                        visible: page.vm.lastError.length > 0
                        text: page.vm.lastError
                        color: Theme.danger
                        elide: Text.ElideRight
                    }
                }
            }

            // ============ 仪表区 ============
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 260
                Layout.preferredHeight: 320
                spacing: Theme.sp3

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bgSurface
                    border.color: Theme.border
                    border.width: 1
                    radius: Theme.radiusMd
                    opacity: page.vm.dataValid ? 1.0 : 0.6

                    HeadingGauge {
                        anchors.centerIn: parent
                        heading: page.vm.heading
                        caption: page.vm.dataValid ? "航向（0° 为正北）" : "航向 · 等待数据"
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bgSurface
                    border.color: Theme.border
                    border.width: 1
                    radius: Theme.radiusMd
                    opacity: page.vm.dataValid ? 1.0 : 0.6

                    AttitudeGauge {
                        anchors.centerIn: parent
                        pitch: page.vm.pitch
                        roll: page.vm.roll
                        caption: page.vm.dataValid ? "俯仰 / 翻滚" : "俯仰 / 翻滚 · 等待数据"
                    }
                }
            }

            // ============ 原始数据 + 模块消息（横向并排） ============
            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(metricsCard.implicitHeight, 176)
                spacing: Theme.sp3

                Rectangle {
                    id: metricsCard
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    implicitHeight: metricsColumn.implicitHeight + Theme.sp4 * 2
                    color: Theme.bgSurface
                    border.color: Theme.border
                    border.width: 1
                    radius: Theme.radiusMd

                    // 列数跟着卡片宽度走：宽屏 5 列，窄窗自动降到 2~3 列，避免挤成一条
                    readonly property int metricColumns:
                        Math.max(2, Math.min(5, Math.floor((width - Theme.sp4 * 2) / 170)))

                    ColumnLayout {
                        id: metricsColumn
                        anchors.fill: parent
                        anchors.margins: Theme.sp4
                        spacing: Theme.sp3

                        RowLayout {
                            Layout.fillWidth: true

                            LabelText { text: "传感器原始数据"; bold: true }

                            Item { Layout.fillWidth: true }

                            LabelText {
                                text: "RFU/ENU 已换算为 FRD/NED · 无 GPS"
                                color: Theme.textMuted
                                elide: Text.ElideRight
                            }
                        }

                        GridLayout {
                            id: metricsGrid
                            Layout.fillWidth: true
                            columnSpacing: Theme.sp4
                            rowSpacing: Theme.sp2
                            columns: metricsCard.metricColumns

                            MetricRow { label: "陀螺 X"; valueText: page.fmt(page.vm.gyroX, 2) + " °/s" }
                            MetricRow { label: "陀螺 Y"; valueText: page.fmt(page.vm.gyroY, 2) + " °/s" }
                            MetricRow { label: "陀螺 Z"; valueText: page.fmt(page.vm.gyroZ, 2) + " °/s" }
                            MetricRow { label: "加速度 X"; valueText: page.fmt(page.vm.accelX, 2) + " m/s²" }
                            MetricRow { label: "加速度 Y"; valueText: page.fmt(page.vm.accelY, 2) + " m/s²" }

                            MetricRow { label: "加速度 Z"; valueText: page.fmt(page.vm.accelZ, 2) + " m/s²" }
                            MetricRow { label: "磁场 X"; valueText: page.fmt(page.vm.magX, 1) + " µT" }
                            MetricRow { label: "磁场 Y"; valueText: page.fmt(page.vm.magY, 1) + " µT" }
                            MetricRow { label: "磁场 Z"; valueText: page.fmt(page.vm.magZ, 1) + " µT" }
                            MetricRow { label: "温度"; valueText: page.fmt(page.vm.temperature, 1) + " ℃" }

                            MetricRow { label: "气压"; valueText: page.fmt(page.vm.pressure, 1) + " hPa" }
                            MetricRow { label: "四元数 W"; valueText: page.fmt(page.vm.quatW, 3) }
                            MetricRow { label: "四元数 X"; valueText: page.fmt(page.vm.quatX, 3) }
                            MetricRow { label: "四元数 Y"; valueText: page.fmt(page.vm.quatY, 3) }
                            MetricRow { label: "四元数 Z"; valueText: page.fmt(page.vm.quatZ, 3) }
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 340
                    Layout.minimumWidth: 260
                    Layout.fillHeight: true
                    color: Theme.bgSurface
                    border.color: Theme.border
                    border.width: 1
                    radius: Theme.radiusMd

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.sp3
                        spacing: Theme.sp1

                        RowLayout {
                            Layout.fillWidth: true

                            LabelText { text: "模块消息"; bold: true }

                            Item { Layout.fillWidth: true }

                            AppButton {
                                text: "清空"
                                Layout.preferredWidth: 56
                                onClicked: page.vm.clearLog()
                            }
                        }

                        ListView {
                            id: logView
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: page.vm.logLines
                            spacing: 2

                            delegate: Text {
                                width: logView.width
                                text: modelData
                                color: Theme.textMuted
                                font.family: Theme.fontMono
                                font.pixelSize: Theme.fsCaption
                                elide: Text.ElideRight
                            }

                            Text {
                                anchors.centerIn: parent
                                visible: page.vm.logLines.length === 0
                                text: "暂无消息"
                                color: Theme.textMuted
                                font.family: Theme.fontUi
                                font.pixelSize: Theme.fsCaption
                            }
                        }
                    }
                }
            }
        }
    }

    // 未收到有效帧时统一显示占位符，避免"0 看似是真实读数"
    function fmt(value, digits) {
        if (!page.vm.dataValid)
            return "—"
        return Number(value).toFixed(digits)
    }
}
