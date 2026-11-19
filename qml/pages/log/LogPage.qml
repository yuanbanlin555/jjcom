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
    readonly property var levelValues: [-1, 0, 1, 2, 3]

    component LabelText: Text {
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        verticalAlignment: Text.AlignVCenter
    }

    FileDialog {
        id: saveDialog
        title: "导出日志"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        nameFilters: ["CSV 文件 (*.csv)", "文本文件 (*.txt)"]
        onAccepted: LogViewModel.exportToFile(selectedFile)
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
                }

                LabelText { text: "搜索" }

                AppTextField {
                    id: searchField
                    Layout.preferredWidth: 260
                    placeholderText: "类别 / 级别 / 内容关键字"
                    onTextChanged: LogViewModel.keyword = text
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
                model: LogViewModel.model
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                cacheBuffer: 400

                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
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
        z: 10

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
        onTriggered: LogViewModel.clearExportMessage()
    }

    Connections {
        target: LogViewModel
        function onExportMessageChanged() {
            if (LogViewModel.exportMessage.length > 0)
                toastTimer.restart()
        }
    }
}
