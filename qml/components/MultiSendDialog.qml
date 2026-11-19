import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom

/// 多字符串发送表格：按行顺序发送，每行可设置发送次数与间隔，支持循环。
Popup {
    id: dlg

    property bool canSend: false
    property bool running: false
    property bool loopEnabled: false
    property int sentCount: 0
    property var queue: []
    property int qIndex: 0
    property int qRemaining: 0
    property string statusText: ""

    signal sendRequested(string text)

    readonly property int colCheck: 28
    readonly property int colCount: 64
    readonly property int colDelay: 76
    readonly property int colOp: 28

    width: 660
    height: 480
    modal: true
    focus: true
    padding: Theme.sp4
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape

    background: Rectangle {
        color: Theme.bgSurface
        border.color: Theme.borderStrong
        border.width: 1
        radius: Theme.radiusMd
    }

    /// 打开弹窗时补齐默认空行
    function resetRows() {
        rowsModel.clear()
        for (var i = 0; i < 3; ++i)
            appendRow()
        sentCount = 0
        statusText = ""
    }

    function appendRow() {
        rowsModel.append({ "enabled": true, "text": "", "count": 1, "delayMs": 1000 })
    }

    /// 收集可发送行快照，运行期间不受编辑影响
    function collectQueue() {
        var out = []
        for (var i = 0; i < rowsModel.count; ++i) {
            var r = rowsModel.get(i)
            if (!r.enabled || r.text.trim().length === 0 || r.count <= 0)
                continue
            out.push({ "text": r.text, "count": Math.max(1, r.count), "delayMs": Math.max(0, r.delayMs) })
        }
        return out
    }

    function startSend() {
        if (running || !canSend)
            return
        queue = collectQueue()
        if (queue.length === 0) {
            statusText = "没有可发送的行"
            return
        }
        sentCount = 0
        qIndex = 0
        qRemaining = queue[0].count
        running = true
        statusText = "发送中..."
        sendCurrent()
    }

    /// 发送队列中当前行的一条数据，并按该行延时安排下一次
    function sendCurrent() {
        if (!running)
            return
        if (!canSend) {
            stopSend()
            return
        }
        var row = queue[qIndex]
        if (!row) {
            finishSend()
            return
        }
        dlg.sendRequested(row.text)
        sentCount += 1
        qRemaining -= 1
        seqTimer.interval = Math.max(1, row.delayMs)
        seqTimer.restart()
    }

    /// 定时器回调：当前行未发完则继续，否则切换到下一行或循环
    function step() {
        if (!running)
            return
        if (!canSend) {
            stopSend()
            return
        }
        if (qRemaining <= 0) {
            qIndex += 1
            if (qIndex >= queue.length) {
                if (loopEnabled)
                    qIndex = 0
                else {
                    finishSend()
                    return
                }
            }
            qRemaining = queue[qIndex].count
        }
        sendCurrent()
    }

    function stopSend() {
        running = false
        seqTimer.stop()
        queue = []
        statusText = "已停止，共发送 " + sentCount + " 条"
    }

    function finishSend() {
        running = false
        seqTimer.stop()
        queue = []
        statusText = "发送完成，共 " + sentCount + " 条"
    }

    Timer {
        id: seqTimer
        repeat: false
        onTriggered: dlg.step()
    }

    onVisibleChanged: {
        if (!visible && running) {
            running = false
            seqTimer.stop()
            statusText = "已停止，共发送 " + sentCount + " 条"
        }
    }

    onCanSendChanged: if (!canSend && running) stopSend()

    contentItem: ColumnLayout {
        spacing: Theme.sp3

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp3

            Text {
                text: "多字符串发送"
                color: Theme.textPrimary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsSubtitle
                font.bold: true
            }

            AppCheckBox {
                text: "循环发送"
                checked: dlg.loopEnabled
                onCheckedChanged: dlg.loopEnabled = checked
            }

            Text {
                text: dlg.statusText
                color: Theme.textMuted
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
            }

            Item { Layout.fillWidth: true }

            AppButton {
                text: "添加行"
                Layout.preferredWidth: 72
                onClicked: dlg.appendRow()
            }

            AppButton {
                text: "清空"
                Layout.preferredWidth: 56
                enabled: !dlg.running
                onClicked: dlg.resetRows()
            }

            AppButton {
                text: dlg.running ? "停止" : "发送"
                accent: !dlg.running
                Layout.preferredWidth: 72
                enabled: dlg.canSend
                onClicked: dlg.running ? dlg.stopSend() : dlg.startSend()
            }

            AppButton {
                text: "关闭"
                Layout.preferredWidth: 56
                onClicked: dlg.close()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp1

            Text {
                Layout.preferredWidth: dlg.colCheck
                text: "勾选"
                color: Theme.textSecondary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
                horizontalAlignment: Text.AlignHCenter
            }
            Text {
                Layout.fillWidth: true
                leftPadding: Theme.sp2
                text: "发送内容"
                color: Theme.textSecondary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
            }
            Text {
                Layout.preferredWidth: dlg.colCount
                text: "次数"
                color: Theme.textSecondary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
                horizontalAlignment: Text.AlignHCenter
            }
            Text {
                Layout.preferredWidth: dlg.colDelay
                text: "延时(ms)"
                color: Theme.textSecondary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
                horizontalAlignment: Text.AlignHCenter
            }
            Item { Layout.preferredWidth: dlg.colOp }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.bgBase
            radius: Theme.radiusSm
            border.color: Theme.border
            border.width: 1

            ScrollView {
                anchors.fill: parent
                anchors.margins: 1
                clip: true

                ListView {
                    id: listView
                    model: ListModel { id: rowsModel }
                    spacing: 1
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Rectangle {
                        width: listView.width
                        height: Theme.controlHeight + Theme.sp1
                        color: index % 2 === 0 ? Theme.bgSurface : Theme.bgSurfaceAlt

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.sp2
                            anchors.rightMargin: Theme.sp1
                            spacing: Theme.sp1

                            AppCheckBox {
                                Layout.preferredWidth: dlg.colCheck
                                Layout.alignment: Qt.AlignVCenter
                                text: ""
                                checked: model.enabled
                                onCheckedChanged: rowsModel.setProperty(index, "enabled", checked)
                            }

                            AppTextField {
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignVCenter
                                text: model.text
                                placeholderText: "发送内容"
                                onTextEdited: rowsModel.setProperty(index, "text", text)
                            }

                            AppTextField {
                                Layout.preferredWidth: dlg.colCount
                                Layout.alignment: Qt.AlignVCenter
                                horizontalAlignment: Text.AlignHCenter
                                text: String(model.count)
                                validator: IntValidator { bottom: 0; top: 1000000 }
                                inputMethodHints: Qt.ImhDigitsOnly
                                onTextEdited: rowsModel.setProperty(index, "count", parseInt(text) || 0)
                            }

                            AppTextField {
                                Layout.preferredWidth: dlg.colDelay
                                Layout.alignment: Qt.AlignVCenter
                                horizontalAlignment: Text.AlignHCenter
                                text: String(model.delayMs)
                                validator: IntValidator { bottom: 0; top: 1000000 }
                                inputMethodHints: Qt.ImhDigitsOnly
                                onTextEdited: rowsModel.setProperty(index, "delayMs", parseInt(text) || 0)
                            }

                            AppButton {
                                Layout.preferredWidth: dlg.colOp
                                Layout.alignment: Qt.AlignVCenter
                                text: "✕"
                                leftPadding: 0
                                rightPadding: 0
                                enabled: !dlg.running
                                ToolTip.visible: hovered
                                ToolTip.text: "删除该行"
                                onClicked: rowsModel.remove(index)
                            }
                        }
                    }
                }
            }
        }
    }

    // 首次打开时初始化默认行，之后再打开保留上次内容
    onOpened: {
        if (rowsModel.count === 0)
            resetRows()
    }
}
