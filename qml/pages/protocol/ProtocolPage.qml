import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.modules.protocol
import jjcom

Item {
    id: page

    function hintText() {
        switch (ProtocolViewModel.protocolIndex) {     // 按当前协议类型返回对应说明，属"计算型绑定"
        case 0:
            return "每行以 \\n 或 \\r\\n 结束。取消勾选“HEX 输入”后直接多行输入，每行一条报文。"
            // 这里的 \\n 是"反斜杠 + n"两个字面字符，给用户看的转义写法，不是真换行
        case 1:
            return "帧结构：魔数 + 长度字段 + 数据区。长度字段默认表示数据区字节数；若设备把帧头也算进长度，请勾选“长度含帧头”。"
        case 2:
            return "每 N 字节切一帧；尾部不足 N 字节会保留在缓冲中，并显示剩余字节数。"
        default:
            return ""
        }
    }

    function exampleFor(index) {
        switch (index) {
        case 0:
            return "hello\nworld\n收到 123\n"
        case 1:
            return "AA 55 02 00 41 42"
        case 2:
            return "01 02 03 04 05 06 07 08"
        default:
            return ""
        }
    }

    function doParse(showError) {
        if (page.inputIsEmpty()) {
            ProtocolViewModel.clearFrames()
            return
        }
        ProtocolViewModel.parseInput(inputArea.text, hexToggle.checked)
        resultList.positionViewAtBeginning()   // 重新解析后滚回第一条，否则还停在旧位置看着像没刷新
        if (showError && ProtocolViewModel.lastError.length > 0)
            errorDialog.open()
    }

    function inputIsEmpty() {
        return inputArea.text.length === 0
    }

    function scheduleParse() {
        if (autoParseToggle.checked)
            autoTimer.restart()
        // 用 restart 不用 start：连续打字时不断重置计时，只在停手 400ms 后解析一次（防抖）
    }

    component LabelText: Text {
        property bool bold: false
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        font.bold: bold
        verticalAlignment: Text.AlignVCenter
    }

    Timer {
        id: autoTimer
        interval: 400
        onTriggered: page.doParse(false)
    }

    Connections {
        target: ProtocolViewModel

        // 函数名必须是 on + 信号名（首字母大写）；这里每个配置项变化都重新排一次解析
        function onProtocolIndexChanged() {
            hexToggle.checked = ProtocolViewModel.protocolIndex !== 0   // 程序改值：只改属性，不触发 onToggled
            page.scheduleParse()
        }
        function onMagicChanged() { page.scheduleParse() }
        function onLengthBytesChanged() { page.scheduleParse() }
        function onLittleEndianChanged() { page.scheduleParse() }
        function onLengthIncludesHeaderChanged() { page.scheduleParse() }
        function onFrameLengthChanged() { page.scheduleParse() }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        // ============ 解析器配置 ============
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

                    LabelText { text: "协议" }
                    AppComboBox {
                        Layout.preferredWidth: 200
                        model: ProtocolViewModel.protocols
                        currentIndex: ProtocolViewModel.protocolIndex
                        onActivated: (index) => ProtocolViewModel.protocolIndex = index
                    }

                    // 魔数 + 长度
                    LabelText {
                        visible: ProtocolViewModel.protocolIndex === 1
                        text: "魔数"
                    }
                    AppTextField {
                        visible: ProtocolViewModel.protocolIndex === 1
                        Layout.preferredWidth: 120
                        text: ProtocolViewModel.magic
                        placeholderText: "AA 55"
                        onTextEdited: ProtocolViewModel.magic = text
                    }
                    LabelText {
                        visible: ProtocolViewModel.protocolIndex === 1
                        text: "长度字节"
                    }
                    AppComboBox {
                        visible: ProtocolViewModel.protocolIndex === 1
                        Layout.preferredWidth: 70
                        model: ["1", "2", "4"]
                        currentIndex: model.indexOf(String(ProtocolViewModel.lengthBytes))
                        onActivated: (index) => ProtocolViewModel.lengthBytes = parseInt(model[index])
                    }
                    AppCheckBox {
                        visible: ProtocolViewModel.protocolIndex === 1
                        text: "小端"
                        checked: ProtocolViewModel.littleEndian
                        onToggled: ProtocolViewModel.littleEndian = checked
                    }
                    AppCheckBox {
                        visible: ProtocolViewModel.protocolIndex === 1
                        text: "长度含帧头"
                        checked: ProtocolViewModel.lengthIncludesHeader
                        onToggled: ProtocolViewModel.lengthIncludesHeader = checked
                    }

                    // 定长
                    LabelText {
                        visible: ProtocolViewModel.protocolIndex === 2
                        text: "帧长度"
                    }
                    AppTextField {
                        visible: ProtocolViewModel.protocolIndex === 2
                        Layout.preferredWidth: 90
                        text: String(ProtocolViewModel.frameLength)
                        validator: IntValidator { bottom: 1; top: 65536 }
                        onTextEdited: ProtocolViewModel.frameLength = parseInt(text)
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: ProtocolViewModel.summary
                        color: Theme.textMuted
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsCaption
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: page.hintText()
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pixelSize: Theme.fsCaption
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ============ 输入区 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 160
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
                    spacing: Theme.sp2

                    LabelText { text: "原始数据" }
                    AppCheckBox {
                        id: hexToggle
                        text: "HEX 输入"
                        checked: ProtocolViewModel.protocolIndex !== 0   // 绑定：切到"定长/魔数"类协议自动变 HEX 模式
                    }
                    AppCheckBox {
                        id: autoParseToggle
                        text: "实时解析"
                        checked: true
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        text: "示例"
                        Layout.preferredWidth: 56
                        onClicked: {
                            inputArea.text = page.exampleFor(ProtocolViewModel.protocolIndex)
                            page.doParse(false)
                            inputArea.forceActiveFocus()
                        }
                    }
                    AppButton {
                        text: "解析"
                        accent: true
                        Layout.preferredWidth: 80
                        onClicked: page.doParse(true)
                    }
                    AppButton {
                        text: "清空"
                        Layout.preferredWidth: 56
                        onClicked: {
                            inputArea.text = ""
                            ProtocolViewModel.clearFrames()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bgBase
                    radius: Theme.radiusSm
                    border.color: Theme.border

                    ScrollView {
                        anchors.fill: parent
                        anchors.margins: Theme.sp1
                        clip: true

                        TextArea {
                            id: inputArea
                            placeholderText: hexToggle.checked
                                             ? "HEX，例如：AA 55 02 00 41 42"
                                             : "文本，可输入多行（每行一条报文）"
                            placeholderTextColor: Theme.textMuted
                            color: Theme.textPrimary
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                            wrapMode: TextArea.WrapAnywhere
                            selectByMouse: true
                            background: null        // 置空：去掉 TextArea 自带的底色/边框，改由外面那层 Rectangle 画

                            onTextChanged: page.scheduleParse()   // 每次内容变化都排一次防抖解析

                            Keys.onPressed: (event) => {         // 附加属性：按键先于 TextArea 默认处理到达
                                if (event.key === Qt.Key_Return
                                        && (event.modifiers & Qt.ControlModifier)) {   // 修饰键是位掩码，按位与判断
                                    page.doParse(true)
                                    event.accepted = true        // 吃掉事件，否则回车还会在输入框里换行
                                }
                            }
                        }
                    }
                }
            }
        }

        // ============ 解析结果 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 160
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
                        text: "解析结果"
                        color: Theme.textPrimary
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsBody
                        font.bold: true
                    }
                    Text {
                        text: ProtocolViewModel.frames.length + " 帧"
                              + (ProtocolViewModel.pendingBytes > 0
                                 ? " · 剩余 " + ProtocolViewModel.pendingBytes + " B 待成帧" : "")
                        color: ProtocolViewModel.pendingBytes > 0 ? Theme.warning : Theme.textMuted
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsCaption
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: "Ctrl+Enter 立即解析"
                        color: Theme.textMuted
                        font.family: Theme.fontUi
                        font.pixelSize: Theme.fsCaption
                    }
                }

                // 表头
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.sp2
                    Layout.rightMargin: Theme.sp2
                    spacing: Theme.sp2

                    LabelText { text: "偏移"; Layout.preferredWidth: 64; bold: true }
                    LabelText { text: "长度"; Layout.preferredWidth: 52; bold: true }
                    LabelText { text: "数据 (HEX)"; Layout.preferredWidth: 220; bold: true }
                    LabelText { text: "解析字段"; Layout.fillWidth: true; bold: true }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.bgBase
                    radius: Theme.radiusSm
                    clip: true

                    ListView {
                        id: resultList
                        anchors.fill: parent
                        anchors.margins: Theme.sp1
                        clip: true
                        model: ProtocolViewModel.frames
                        spacing: 2
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        delegate: Rectangle {
                            width: resultList.width
                            height: rowLayout.implicitHeight + Theme.sp1 * 2
                            radius: Theme.radiusSm
                            color: index % 2 === 0 ? Theme.bgSurfaceAlt : "transparent"

                            RowLayout {
                                id: rowLayout
                                anchors.fill: parent
                                anchors.leftMargin: Theme.sp2
                                anchors.rightMargin: Theme.sp2
                                spacing: Theme.sp2

                                Text {
                                    Layout.preferredWidth: 64
                                    text: modelData.offset
                                    color: Theme.textMuted
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                }
                                Text {
                                    Layout.preferredWidth: 52
                                    text: modelData.length + " B"
                                    color: Theme.textSecondary
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                }
                                Text {
                                    Layout.preferredWidth: 220
                                    text: modelData.hex
                                    color: Theme.rxText
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.fields
                                    color: Theme.textSecondary
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    InformationDialog {
        id: errorDialog
        dialogLevel: 2
        messageText: ProtocolViewModel.lastError
    }
}
