import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom

Rectangle {
    id: panel

    property bool   hexSend: false               // 当前是否 HEX 模式（由外部/内部同步）
    property bool   canSend: false               // 是否允许发送（例如串口没打开时为 false）
    property string placeholder: "输入要发送的文本"

    signal hexToggled(bool enabled)              // 自定义信号：QML 里 signal 名(参数类型 参数名) 即可声明
    signal sendRequested(string text)             // 声明后会自动生成 onSendRequested 处理器

    color: Theme.bgSurface
    border.color: Theme.border
    border.width: 1
    radius: Theme.radiusMd

    function clear() { txArea.text = "" }        // JS 函数：给外部调用的命令式接口

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp2
        spacing: Theme.sp2

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2

            Text {
                text: "发送数据"
                color: Theme.textPrimary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsBody
                font.bold: true
            }

            Item { Layout.fillWidth: true }      // 弹簧：把后面的控件全推到右边

            AppCheckBox {
                id: timedCheck
                text: "定时发送"
                enabled: panel.canSend          // 未连接时整个开关灰掉
            }

            AppTextField {
                id: intervalField
                Layout.preferredWidth: 64
                text: "1000"
                horizontalAlignment: Text.AlignHCenter
                inputMethodHints: Qt.ImhDigitsOnly      // 提示输入法只弹数字键盘（移动端有效，桌面端影响有限）
                validator: IntValidator { bottom: 1; top: 600000 }   // 校验器：非法输入时 TextField 会标红且不改 accept
            }

            Text {
                text: "ms"
                color: Theme.textSecondary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsCaption
                verticalAlignment: Text.AlignVCenter
            }

            AppButton {
                text: "多字符发送"
                Layout.preferredWidth: 96
                onClicked: multiSendDialog.open()
            }

            AppCheckBox {
                text: "HEX 发送"
                checked: panel.hexSend
                onToggled: panel.hexToggled(checked)     // 把勾选状态通过自定义信号往上传
            }

            AppButton {
                text: "清空"
                Layout.preferredWidth: 56
                onClicked: txArea.text = ""
            }

            AppButton {
                text: "发送"
                accent: true
                Layout.preferredWidth: 72
                enabled: panel.canSend
                onClicked: panel.sendRequested(txArea.text)   // 交给外部处理，本组件不碰通信
            }
        }

        ScrollView {                             // 给多行输入框套滚动容器：内容超出时出现滚动条
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true                           // 裁剪：否则文本会画出容器边界

            TextArea {
                id: txArea
                placeholderText: panel.placeholder
                wrapMode: Text.WrapAnywhere      // 任意位置折行（HEX 长串没有空格，不能用 WordWrap）
                color: Theme.txText
                font.family: Theme.fontMono
                font.pixelSize: Theme.fsCaption
                background: Rectangle {          // 插槽：换掉默认白底
                    color: Theme.bgBase
                    radius: Theme.radiusSm
                }
            }
        }
    }

    // 定时发送：按设置间隔重复发送输入框内容，断开连接或输入为空时自动暂停
    Timer {
        id: timedTimer
        interval: Math.max(1, parseInt(intervalField.text) || 1000)   // parseInt 失败(NaN)时退回 1000
        repeat: true
        running: timedCheck.checked && panel.canSend && txArea.text.length > 0
                                                 // running 是绑定：三个条件任一不满足就自动停，不需要手动 stop
        onTriggered: panel.sendRequested(txArea.text)
    }

    MultiSendDialog {
        id: multiSendDialog
        canSend: panel.canSend
        onSendRequested: (text) => panel.sendRequested(text)   // 转发子组件的信号，注意参数类型写作 (text) => 
    }

    onCanSendChanged: {                          // 属性变化处理器：canSend 变化时自动执行
        if (!canSend) {
            timedCheck.checked = false
            if (multiSendDialog.running)
                multiSendDialog.stopSend()
        }
    }
}
