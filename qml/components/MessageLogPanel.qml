import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom

Rectangle {
    id: panel

    property var    messageModel: null
    property string title: "收发记录"
    property string rxText: ""
    property string txText: ""
    property bool   hexDisplay: false
    property bool   dualView: false       // 同时显示 HEX 与 ASCII 两行

    signal hexToggled(bool enabled)
    signal clearRequested()

    // 只读可选中文本：支持鼠标拖选 + Ctrl+C 复制
    component SelectableText: TextEdit {     // 内联组件：普通 Text 不能选中，只能改用只读 TextEdit
        readOnly: true                       // 只读，但仍可选中
        selectByMouse: true                  // 允许鼠标拖选（默认只有键盘选择）
        persistentSelection: true            // 失焦后保留选中高亮，复制时不会因为点到别处就没了
        activeFocusOnPress: true             // 点一下就拿焦点，Ctrl+C 才能作用到它
        cursorVisible: false                 // 只读时不显示闪烁光标
        textFormat: TextEdit.PlainText       // 按纯文本渲染：否则报文里的 <b> 之类会被当成富文本标记
        wrapMode: TextEdit.WrapAnywhere      // 任意位置折行，长 HEX 串没有空格可断
        font.family: Theme.fontMono
        font.pixelSize: Theme.fsCaption
    }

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
                text: panel.title
                color: Theme.textPrimary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsBody
                font.bold: true
            }

            StatsChip { label: "RX"; value: panel.rxText }
            StatsChip { label: "TX"; value: panel.txText }

            Item { Layout.fillWidth: true }

            AppCheckBox {
                text: "双视图"
                checked: panel.dualView
                onToggled: panel.dualView = checked
            }

            AppCheckBox {
                text: "HEX 显示"
                enabled: !panel.dualView
                checked: panel.hexDisplay
                onToggled: panel.hexToggled(checked)
            }

            AppButton {
                text: "清空"
                Layout.preferredWidth: 56
                onClicked: panel.clearRequested()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.bgBase
            radius: Theme.radiusSm
            clip: true

            ListView {
                id: messageList
                anchors.fill: parent
                anchors.margins: Theme.sp1
                clip: true
                model: panel.messageModel
                spacing: Theme.sp2
                boundsBehavior: Flickable.StopAtBounds   // 拖到两端就硬停住，不做 iOS 式的橡皮筋回弹
                cacheBuffer: 400                        // 视口外多缓存 400px，滚动时不至于每条都现建
                reuseItems: true                        // 回收滚出视口的委托对象复用，长列表防内存暴涨

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                                                        // 附加属性：内容超出时才出现滚动条

                // 停在底部时自动跟随新消息；向上滚动则暂停，回到底部自动恢复
                property bool followTail: true      // ListView 本身没有这个属性，是在实例上现加的
                property real lastContentY: 0       // 记住上一帧的滚动位置，用来判断方向

                onContentYChanged: {                // contentY 是"内容当前滚到哪"，变化时自动触发
                    if (contentY < lastContentY - 1)
                        followTail = false      // contentY 变小 = 内容往上走 = 用户在看历史，暂停跟随
                    else if (atYEnd)
                        followTail = true       // atYEnd 是只读属性：已经贴到底部
                    lastContentY = contentY
                }

                onMovementEnded: followTail = atYEnd   // 惯性滚动结束后再校正一次

                delegate: Item {                // 委托：每条消息怎么画。这里的 model 是 ListView 自动注入的角色集合，
                                                 // 能直接写 model.isRx / model.time / model.text，不用指定 modelData
                    width: messageList.width
                    height: bubble.height

                    // 单条消息气泡
                    Rectangle {
                        id: bubble
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: Theme.sp2
                        anchors.rightMargin: Theme.sp2
                        height: contentLayout.implicitHeight + Theme.sp2 * 2
                        radius: Theme.radiusMd
                        color: model.isRx ? Theme.bubbleRxBg : Theme.bubbleTxBg
                        border.color: model.isRx ? Theme.bubbleRxBorder : Theme.bubbleTxBorder
                        border.width: 1

                        Rectangle {
                            width: 3
                            height: parent.height - Theme.sp2 * 2
                            anchors.left: parent.left
                            anchors.leftMargin: Theme.sp1
                            anchors.verticalCenter: parent.verticalCenter
                            radius: 1.5
                            color: model.isRx ? Theme.success : Theme.accent
                        }

                        ColumnLayout {
                            id: contentLayout
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.leftMargin: Theme.sp2 + 6
                            anchors.rightMargin: Theme.sp2
                            anchors.topMargin: Theme.sp2
                            height: implicitHeight
                            spacing: Theme.sp1

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Theme.sp2

                                Rectangle {
                                    Layout.preferredWidth: 30
                                    Layout.preferredHeight: 18
                                    radius: Theme.radiusSm
                                    color: model.isRx ? Theme.success : Theme.accent

                                    Text {
                                        anchors.centerIn: parent
                                        text: model.isRx ? "RX" : "TX"
                                        color: "#FFFFFF"
                                        font.family: Theme.fontUi
                                        font.pixelSize: 10
                                        font.bold: true
                                    }
                                }

                                Text {
                                    text: model.time
                                    color: Theme.textMuted
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                }

                                // 多客户端场景（如 TCP 服务端）标记数据来源
                                Text {
                                    visible: model.isRx && (model.source !== undefined) && model.source !== ""
                                    // 先判断 source 是否存在：某些模型没有这个角色，直接比较会得到 undefined
                                    text: "来自 " + model.source
                                    color: Theme.textSecondary
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                    elide: Text.ElideRight
                                    Layout.maximumWidth: 220   // 布局属性：最大宽度，超出部分配合 elide 省略
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: model.size + " B"
                                    color: Theme.textMuted
                                    font.family: Theme.fontMono
                                    font.pixelSize: Theme.fsCaption
                                }
                            }

                            // 单视图：按当前 HEX 开关显示一种格式
                            SelectableText {
                                Layout.fillWidth: true
                                visible: !panel.dualView
                                text: model.text
                                color: model.isRx ? Theme.rxText : Theme.txText
                            }

                            // 双视图：同一份数据同时给出 HEX 与 ASCII
                            RowLayout {
                                Layout.fillWidth: true
                                visible: panel.dualView
                                spacing: Theme.sp2

                                Text {
                                    Layout.preferredWidth: 30
                                    text: "HEX"
                                    color: Theme.textMuted
                                    font.family: Theme.fontUi
                                    font.pixelSize: Theme.fsCaption
                                }

                                SelectableText {
                                    Layout.fillWidth: true
                                    text: model.hexText
                                    color: model.isRx ? Theme.rxText : Theme.txText
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                visible: panel.dualView
                                spacing: Theme.sp2

                                Text {
                                    Layout.preferredWidth: 30
                                    text: "ASC"
                                    color: Theme.textMuted
                                    font.family: Theme.fontUi
                                    font.pixelSize: Theme.fsCaption
                                }

                                SelectableText {
                                    Layout.fillWidth: true
                                    text: model.asciiText
                                    color: model.isRx ? Theme.rxText : Theme.txText
                                }
                            }
                        }
                    }
                }

                // 周期校正：delegate 高度是异步算出来的，单次滚动会停在旧底部
                Timer {
                    id: followTimer
                    interval: 50
                    repeat: true
                    running: messageList.followTail && messageList.count > 0   // 绑定：不跟随或没数据时自动停
                    onTriggered: {
                        if (!messageList.atYEnd)
                            messageList.positionViewAtEnd()   // 每 50ms 追一次底部：新消息撑高后布局还没算完，追两次才到位
                    }
                }
            }
        }
    }
}
