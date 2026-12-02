import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.modules.monitor
import jjcom

Item {
    id: page

    function fmtBytes(n) {
        if (n < 1024)
            return n + " B"
        if (n < 1024 * 1024)
            return (n / 1024).toFixed(1) + " KB"
        return (n / 1024 / 1024).toFixed(2) + " MB"
    }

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

        // ============ 监控对象选择 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: sourceRow.implicitHeight + Theme.sp3 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            RowLayout {
                id: sourceRow
                anchors.fill: parent
                anchors.margins: Theme.sp3
                spacing: Theme.sp3

                LabelText { text: "监控对象"; bold: true }

                Repeater {
                    model: MonitorViewModel.sources          // 已注册的通信会话 key 列表

                    AppCheckBox {
                        text: modelData
                        checked: MonitorViewModel.selectedKeys.indexOf(modelData) >= 0
                        // 勾选状态不存委托内部，而是从 ViewModel 的已选集合反查：
                        // 集合变化 → 所有委托重新求值，保证新增会话/外部改动时界面一致
                        onToggled: MonitorViewModel.setKeySelected(modelData, checked)
                    }
                }

                Text {
                    visible: MonitorViewModel.sources.length === 0
                    text: "暂无已注册的通信会话，请先在串口 / TCP / UDP 页面连接"
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pixelSize: Theme.fsCaption
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "清空统计"
                    Layout.preferredWidth: 84
                    onClicked: MonitorViewModel.clearStats()
                }
            }
        }

        // ============ 汇总指标 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: summaryColumn.implicitHeight + Theme.sp3 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                id: summaryColumn
                anchors.fill: parent
                anchors.margins: Theme.sp3
                spacing: Theme.sp2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp2

                    StatsChip { label: "总接收"; value: page.fmtBytes(MonitorViewModel.totalRxBytes) }
                    StatsChip { label: "总发送"; value: page.fmtBytes(MonitorViewModel.totalTxBytes) }
                    StatsChip { label: "接收包"; value: String(MonitorViewModel.totalRxPackets) }
                    StatsChip { label: "发送包"; value: String(MonitorViewModel.totalTxPackets) }
                    StatsChip {
                        label: "当前速率"
                        value: page.fmtBytes(MonitorViewModel.currentRxRate) + "/s ↓  "
                               + page.fmtBytes(MonitorViewModel.currentTxRate) + "/s ↑"
                    }
                    Item { Layout.fillWidth: true }
                }
            }
        }

        // ============ 60 秒速率折线 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.sp2
                spacing: Theme.sp2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.sp3

                    Text {
                        text: "最近 " + MonitorViewModel.windowSeconds + " 秒速率"
                        color: Theme.textPrimary
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsBody
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: Theme.success
                    }
                    Text { text: "RX"; color: Theme.textSecondary; font.family: Theme.fontUi; font.pixelSize: Theme.fsCaption }
                    // QML 的属性之间可以用分号隔开写在一行，等价于分行；这里密集的图例用它省版面
                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: Theme.accent
                    }
                    Text { text: "TX"; color: Theme.textSecondary; font.family: Theme.fontUi; font.pixelSize: Theme.fsCaption }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bgBase
                    radius: Theme.radiusSm
                    clip: true

                    Canvas {
                        id: chart
                        anchors.fill: parent
                        anchors.margins: Theme.sp2

                        Connections {
                            target: MonitorViewModel
                            function onHistoryChanged() { chart.requestPaint() }
                            // Canvas 不参与属性绑定，数据变了必须显式重绘，否则曲线停住不动
                        }
                        onWidthChanged: requestPaint()
                        onHeightChanged: requestPaint()   // 尺寸变化也得重画，否则缩放后是空白/错位

                        onPaint: {
                            var ctx = getContext("2d")
                            var w = width
                            var h = height
                            ctx.clearRect(0, 0, w, h)
                            if (w <= 0 || h <= 0)
                                return

                            var rx = MonitorViewModel.rxRateHistory
                            var tx = MonitorViewModel.txRateHistory
                            var pad = 8

                            var maxVal = 1
                            for (var i = 0; i < rx.length; ++i) {
                                var rv = Number(rx[i])   // QVariantList 取出来是 QVariant，先转 JS 数字
                                var tv = Number(tx[i])
                                if (isFinite(rv))        // 挡住 NaN/Infinity，否则 maxVal 变 NaN，整张图全废
                                    maxVal = Math.max(maxVal, rv)
                                if (isFinite(tv))
                                    maxVal = Math.max(maxVal, tv)
                            }

                            // 网格
                            ctx.strokeStyle = Theme.border
                            ctx.lineWidth = 1
                            for (var g = 0; g <= 4; ++g) {
                                var gy = pad + (h - pad * 2) * g / 4
                                ctx.beginPath()
                                ctx.moveTo(pad, gy)
                                ctx.lineTo(w - pad, gy)
                                ctx.stroke()
                            }

                            var stepX = (w - pad * 2) / Math.max(1, rx.length - 1)

                            function drawLine(values, color) {   // onPaint 内部定义的闭包，能直接用外层算好的
                                                                 // ctx / maxVal / stepX / pad / h，不用一路传参
                                if (values.length === 0)
                                    return
                                ctx.strokeStyle = color
                                ctx.lineWidth = 2
                                ctx.beginPath()
                                for (var k = 0; k < values.length; ++k) {
                                    var v = Number(values[k])
                                    if (!isFinite(v) || v < 0)
                                        v = 0
                                    var x = pad + stepX * k
                                    var y = h - pad - (h - pad * 2) * (v / maxVal)
                                    // 钳在绘图区内：0 值只落在底部基线上，绝不越过基线往下画
                                    y = Math.max(pad, Math.min(h - pad, y))
                                    if (k === 0)
                                        ctx.moveTo(x, y)
                                    else
                                        ctx.lineTo(x, y)
                                }
                                ctx.stroke()
                            }

                            drawLine(tx, Theme.accent)
                            drawLine(rx, Theme.success)

                            // 峰值标注
                            ctx.fillStyle = Theme.textMuted
                            ctx.font = "10px " + Theme.fontMono
                            ctx.fillText(page.fmtBytes(maxVal) + "/s", pad + 2, pad + 11)
                        }
                    }
                }
            }
        }

        // ============ 各会话明细 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: detailColumn.implicitHeight + Theme.sp2 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            ColumnLayout {
                id: detailColumn
                anchors.fill: parent
                anchors.margins: Theme.sp2
                spacing: Theme.sp2

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.sp2
                    Layout.rightMargin: Theme.sp2
                    spacing: Theme.sp3

                    LabelText { text: "会话"; Layout.preferredWidth: 140; bold: true }
                    LabelText { text: "状态"; Layout.preferredWidth: 70; bold: true }
                    LabelText { text: "接收"; Layout.preferredWidth: 150; bold: true }
                    LabelText { text: "发送"; Layout.preferredWidth: 150; bold: true }
                    Item { Layout.fillWidth: true }
                }

                Repeater {
                    model: MonitorViewModel.rows

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.controlHeight
                        color: index % 2 === 0 ? Theme.bgSurfaceAlt : "transparent"
                        radius: Theme.radiusSm

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.sp2
                            anchors.rightMargin: Theme.sp2
                            spacing: Theme.sp3

                            Text {
                                Layout.preferredWidth: 140
                                text: modelData.key
                                color: Theme.textPrimary
                                font.family: Theme.fontMono
                                font.pixelSize: Theme.fsCaption
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.preferredWidth: 70
                                text: modelData.stateText
                                color: modelData.state === 2 ? Theme.success : Theme.textMuted
                                // state 是 C++ 枚举转过来的整数：2 = 已连接。QML 拿不到枚举名，只能比较数字
                                font.family: Theme.fontUi
                                font.pixelSize: Theme.fsCaption
                            }
                            Text {
                                Layout.preferredWidth: 150
                                text: page.fmtBytes(modelData.rxBytes) + " / " + modelData.rxPackets + " 包"
                                color: Theme.textSecondary
                                font.family: Theme.fontMono
                                font.pixelSize: Theme.fsCaption
                            }
                            Text {
                                Layout.preferredWidth: 150
                                text: page.fmtBytes(modelData.txBytes) + " / " + modelData.txPackets + " 包"
                                color: Theme.textSecondary
                                font.family: Theme.fontMono
                                font.pixelSize: Theme.fsCaption
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }
                }

                Text {
                    visible: MonitorViewModel.rows.length === 0
                    text: "请选择上方监控对象"
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pixelSize: Theme.fsCaption
                }
            }
        }
    }
}
