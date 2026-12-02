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
    // 给单例起个短别名，下面几百处引用写 page.vm.xxx 就行（var 类型无所谓，就是个对象引用）

    component LabelText: Text {
        property bool bold: false
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        font.bold: bold
        verticalAlignment: Text.AlignVCenter
    }

    // 单个传感器读数：标签在左、数值在右，横向排布比"上下两行"更省高度
    // 不抖的关键：标签宽 / 数值宽全部是常量（取 Theme.tableLabelWidth / tableValueWidth）。
    // 之前只写了 Layout.preferredWidth（数值那个 Text 干脆没写），Layout 的最小宽默认取 implicitWidth，
    // 也就是被文本内容顶回来 —— "0.08" 变成 "-0.08"、多一位小数，implicitWidth 就变，
    // GridLayout 于是按内容重新分配列宽，整张表就左右抖。现在 min/max/preferred 三件套一起锁死。
    component MetricRow: RowLayout {      // 内联组件 = 给 RowLayout 加了两个自定义属性，用法像自造控件
        property string label: ""
        property string valueText: "—"
        Layout.fillWidth: true
        spacing: Theme.sp2

        Text {
            Layout.preferredWidth: Theme.tableLabelWidth
            Layout.minimumWidth: Theme.tableLabelWidth   // 关键：不给 minimum 的话，内容隐式宽会把 preferred 顶回去
            Layout.maximumWidth: Theme.tableLabelWidth
            text: parent.label               // parent 就是这个 MetricRow，所以能拿到它的自定义属性
            color: Theme.textMuted
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsCaption
            elide: Text.ElideRight
        }

        Text {
            Layout.preferredWidth: Theme.tableValueWidth
            Layout.minimumWidth: Theme.tableValueWidth
            Layout.maximumWidth: Theme.tableValueWidth
            // 数值区定宽后必须自己标注对齐方式：默认左对齐，数字永远从同一个 x 起跑；
            // 等宽字体保证每一位数字占同样宽度，小数点和单位列也能对齐成一条竖线
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight           // 真的超宽（异常大数）时省略，而不是挤到隔壁格
            text: parent.valueText
            color: Theme.textPrimary
            font.family: Theme.fontMono
            font.pixelSize: Theme.fsBody
            font.bold: true
        }

        Item { Layout.fillWidth: true }      // 吃掉单元格多出来的宽度：宽度只涨在这一格内，不影响其它列
    }

    Flickable {
        id: flick
        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick
        contentWidth: width                                    // 可滚动的内容区尺寸，Flickable 不会自动测量子项
        contentHeight: contentColumn.height + Theme.sp4 * 2     // 内层 ColumnLayout 自然高度 + 上下留白

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: contentColumn
            x: Theme.sp4
            y: Theme.sp4                                // Flickable 的子项不会自动居中/排布，上下左右得手工给
            width: flick.width - Theme.sp4 * 2
            // 窗口够高时撑满并让仪表区吃掉多余高度；窗口不够高时退回内容高度，由 Flickable 滚动
            height: Math.max(implicitHeight, flick.height - Theme.sp4 * 2)
            // implicitHeight 是 ColumnLayout 按内容算出的最小高度：取二者较大值，矮窗口时内容仍完整、靠滚动看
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
                            // indexOf 找不到返回 -1，-1 赋给 currentIndex 会显示空白，所以兜底到第 0 项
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
                    // 单格最小宽度 = 标签 + 间距 + 数值 + 间距（行尾那个 fillWidth 占位 Item 也算一个间距）
                    readonly property int metricCellWidth:
                        Theme.tableLabelWidth + Theme.tableValueWidth + Theme.sp2 * 2

                    // 列数只由"卡片宽度 / 定宽单元格"算出来，跟格子里放了什么数字完全无关，
                    // 所以数值跳动不会引起列数变化（旧写法用固定的 170 阈值，数值变宽时会溢出挤掉一列）
                    readonly property int metricColumns:
                        Math.max(2, Math.min(5,
                            Math.floor((width - Theme.sp4) / (metricCellWidth + Theme.sp4))))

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
                            columns: metricsCard.metricColumns   // GridLayout 每行放几格，改这个值自动重排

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
        return Number(value).toFixed(digits)   // toFixed 定小数位，返回的是字符串，正好给 Text 用
    }
}
