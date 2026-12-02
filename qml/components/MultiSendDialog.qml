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
    property var queue: []              // 发送计划快照：[{text, count, delayMs}, ...]，启动时固定下来
    property int qIndex: 0              // 当前发到第几行
    property int qRemaining: 0          // 当前行还剩几次（这个三件套就是一个手写状态机）
    property string statusText: ""

    signal sendRequested(string text)

    readonly property int colCheck: 28
    readonly property int colCount: 64
    readonly property int colDelay: 76
    readonly property int colOp: 28

    width: 660
    height: 480
    modal: true                       // 模态：挡住背后窗口的输入
    focus: true
    padding: Theme.sp4
    anchors.centerIn: Overlay.overlay // Overlay.overlay 是附加属性，代表整个窗口的覆盖层；
                                      // Popup 没有布局父项时靠它居中，否则会贴在左上角
    closePolicy: Popup.CloseOnEscape   // 只有按 Esc 才自动关，点外面不关（避免误关正在发送的表格）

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
            var r = rowsModel.get(i)      // get(i) 取出第 i 行的角色值（JS 对象）
            if (!r.enabled || r.text.trim().length === 0 || r.count <= 0)
                continue                  // 没勾选、内容全空、次数为 0 的行跳过
            out.push({ "text": r.text, "count": Math.max(1, r.count), "delayMs": Math.max(0, r.delayMs) })
                                          // 新建对象而非引用：发送期间用户改表格不会影响已启动的队列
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
        repeat: false                    // 单次定时器 + restart() 组成链式节拍：
        onTriggered: dlg.step()          // 每发一条就重设 interval 再 restart，等效于"按行延时串行发送"
    }

    onVisibleChanged: {
        if (!visible && running) {       // 弹窗被关掉时强制停发，防止后台继续发
            running = false
            seqTimer.stop()
            statusText = "已停止，共发送 " + sentCount + " 条"
        }
    }

    onCanSendChanged: if (!canSend && running) stopSend()   // 端口断了就立刻停（属性变化钩子，不是事件）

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
                    model: ListModel { id: rowsModel }   // ListModel 是 QML 自带的可增删改模型：
                                                          // append({...}) 加行、setProperty(index,"字段",v) 改值、remove(index) 删行
                    spacing: 1
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Rectangle {
                        width: listView.width
                        height: Theme.controlHeight + Theme.sp1
                        color: index % 2 === 0 ? Theme.bgSurface : Theme.bgSurfaceAlt   // 隔行底色（index 由 ListView 注入）

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.sp2
                            anchors.rightMargin: Theme.sp1
                            spacing: Theme.sp1

                            AppCheckBox {
                                Layout.preferredWidth: dlg.colCheck
                                Layout.alignment: Qt.AlignVCenter
                                text: ""
                                checked: model.enabled                                        // 读模型显示
                                onCheckedChanged: rowsModel.setProperty(index, "enabled", checked)
                                // QML 不支持双向绑定，只能"读出来 + 变化时手动写回模型"，否则下次刷新会被旧值覆盖
                            }

                            AppTextField {
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignVCenter
                                text: model.text
                                placeholderText: "发送内容"
                                onTextEdited: rowsModel.setProperty(index, "text", text)
                                // 注意是 onTextEdited（只由用户输入触发）而不是 onTextChanged（程序赋值也触发），
                                // 用后者会和 text: model.text 互相触发，形成死循环
                            }

                            AppTextField {
                                Layout.preferredWidth: dlg.colCount
                                Layout.alignment: Qt.AlignVCenter
                                horizontalAlignment: Text.AlignHCenter
                                text: String(model.count)        // String() 显式转字符串：Text 只吃 string，数字直接绑会告警
                                validator: IntValidator { bottom: 0; top: 1000000 }   // 只允许输入范围内的整数
                                inputMethodHints: Qt.ImhDigitsOnly                    // 移动端/虚拟键盘弹数字键盘
                                onTextEdited: rowsModel.setProperty(index, "count", parseInt(text) || 0)
                                // parseInt 失败得到 NaN，`|| 0` 兜底成 0，避免把 NaN 写进模型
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
                                enabled: !dlg.running            // 发送中禁止删行，避免索引错位
                                ToolTip.visible: hovered         // 附加属性：用 hovered 联动悬停提示
                                ToolTip.text: "删除该行"
                                onClicked: rowsModel.remove(index)   // 模型删行，视图自动少一行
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
