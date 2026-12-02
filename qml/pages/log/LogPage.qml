import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import jjcom.core
import jjcom.modules.log
import jjcom

Item {
    id: page
    anchors.fill: parent

    // 级别过滤：下拉展示文案与传给 ViewModel 的级别值一一对应
    readonly property var levelLabels: ["全部级别", "DEBUG", "INFO", "WARN", "ERROR"]
    readonly property var levelValues: [-1, 0, 1, 2, 3]   // 两个数组靠下标对齐，改一个必须同步改另一个

    component LabelText: Text {      // 内联组件：本文件内可反复当标签用，避免每处重复写字体颜色
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        verticalAlignment: Text.AlignVCenter
    }

    FileDialog {                     // QtQuick.Dialogs 的系统原生文件对话框
        id: saveDialog
        title: "导出日志"
        fileMode: FileDialog.SaveFile // 保存模式：会弹覆盖确认
        defaultSuffix: "csv"          // 用户没写扩展名时自动补
        nameFilters: ["CSV 文件 (*.csv)", "文本文件 (*.txt)"]   // 下拉类型过滤
        onAccepted: LogViewModel.exportToFile(selectedFile)     // selectedFile 是选好的完整路径（file:// 形式）
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp4
        spacing: Theme.sp3

        // ============ 标题 ============
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2

            Text {
                text: "日志中心"
                color: Theme.textPrimary
                font.family: Theme.fontUi
                font.pixelSize: Theme.fsHeader
                font.bold: true
            }

            Item { Layout.fillWidth: true }
        }

        // ============ 过滤工具栏 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: toolbar.implicitHeight + Theme.sp3 * 2
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd

            RowLayout {
                id: toolbar
                anchors.fill: parent
                anchors.margins: Theme.sp3
                spacing: Theme.sp2

                LabelText { text: "级别" }

                AppComboBox {
                    Layout.preferredWidth: 120
                    model: page.levelLabels
                    currentIndex: 0
                    onActivated: (index) => LogViewModel.minLevel = page.levelValues[index]
                    // onActivated 只在"用户主动选了一项"时触发；挂 currentIndex 的变化钩子会在程序改值时也触发
                }

                LabelText { text: "搜索" }

                AppTextField {
                    id: searchField
                    Layout.preferredWidth: 260
                    placeholderText: "类别 / 级别 / 内容关键字"
                    onTextChanged: LogViewModel.keyword = text
                    // 搜索框用 onTextChanged 没问题：keyword 是指向 C++ 的单向赋值，不会回写 text
                }

                Text {
                    text: "共 " + LogViewModel.visibleCount + " 条"
                    color: Theme.textMuted
                    font.family: Theme.fontMono
                    font.pixelSize: Theme.fsCaption
                    verticalAlignment: Text.AlignVCenter
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    text: "导出日志"
                    Layout.preferredWidth: 96
                    enabled: LogViewModel.visibleCount > 0
                    onClicked: saveDialog.open()
                }

                AppButton {
                    text: "清空日志"
                    Layout.preferredWidth: 96
                    onClicked: LogViewModel.clear()
                }
            }
        }

        // ============ 日志列表 ============
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.bgSurface
            border.color: Theme.border
            border.width: 1
            radius: Theme.radiusMd
            clip: true

            ListView {
                id: logList
                anchors.fill: parent
                anchors.margins: Theme.sp2
                model: LogViewModel.model     // C++ 侧 Q_PROPERTY 暴露的 QAbstractItemModel；
                                              // 过滤 ProxyModel 换模型时会发 modelChanged，ListView 自动重挂
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                cacheBuffer: 400

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {              // 委托里 model.xxx 就是 C++ 模型的 role name
                    width: logList.width
                    height: logRow.implicitHeight + Theme.sp2

                    Row {
                        id: logRow
                        spacing: Theme.sp3
                        width: parent.width

                        Text {
                            text: model.timestamp
                            color: Theme.textMuted
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                            width: 80
                        }
                        Rectangle {
                            width: 44
                            height: 16
                            radius: 3
                            color: model.level === 3 ? Theme.logErrorBg
                                  : (model.level === 2 ? Theme.logWarnBg
                                  : (model.level === 0 ? Theme.logDebugBg : Theme.logInfoBg))
                            // 嵌套三元：QML 没有 switch 表达式，多级取色只能这样一层层套
                            Text {
                                anchors.centerIn: parent
                                text: model.levelStr
                                color: model.level === 3 ? Theme.logErrorText
                                      : (model.level === 2 ? Theme.logWarnText
                                      : (model.level === 0 ? Theme.logDebugText : Theme.logInfoText))
                                font.family: Theme.fontUi
                                font.pixelSize: 10
                            }
                        }
                        Text {
                            text: "[" + model.category + "]"
                            color: Theme.rxText
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                            width: 60
                        }
                        Text {
                            text: model.message
                            color: Theme.textPrimary
                            font.family: Theme.fontMono
                            font.pixelSize: Theme.fsCaption
                            wrapMode: Text.Wrap
                            width: logList.width - 80 - 44 - 60 - Theme.sp3 * 4
                            // Row 不参与布局，宽度得手算：总宽减去前面几个定宽列和间距
                        }
                    }
                }

                // 过滤后没有任何内容时给出提示
                Text {
                    anchors.centerIn: parent
                    visible: logList.count === 0
                    text: "没有符合当前过滤条件的日志"
                    color: Theme.textMuted
                    font.family: Theme.fontUi
                    font.pixelSize: Theme.fsBody
                }
            }
        }
    }

    // ============ 导出结果提示 ============
    Rectangle {
        id: exportToast
        visible: LogViewModel.exportMessage.length > 0
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.sp4
        width: toastText.implicitWidth + Theme.sp4 * 2
        height: toastText.implicitHeight + Theme.sp3 * 2
        radius: Theme.radiusMd
        color: Theme.bgElevated
        border.color: LogViewModel.exportMessage.indexOf("失败") >= 0 ? Theme.danger : Theme.borderStrong
        border.width: 1
        z: 10                        // 同级里后画的在上面，但想压在列表面之上还是靠 z 更稳

        Text {
            id: toastText
            anchors.centerIn: parent
            text: LogViewModel.exportMessage
            color: Theme.textPrimary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsBody
        }
    }

    Timer {
        id: toastTimer
        interval: 3500
        onTriggered: LogViewModel.clearExportMessage()   // 到时清空 → visible 变 false，提示自动消失
    }

    Connections {
        target: LogViewModel                              // 监听 C++ 信号/属性，不必写 C++ 侧回调
        function onExportMessageChanged() {               // QML 里"on+信号名首字母大写"就是信号处理器
            if (LogViewModel.exportMessage.length > 0)
                toastTimer.restart()                      // restart 相当于立刻重新计时，连续导出不会被旧计时截断
        }
    }
}
