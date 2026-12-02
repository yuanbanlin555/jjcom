import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import jjcom.core
import jjcom

Rectangle {
    id: titleBar
    color: Theme.bgSurface
    z: 10                                        // 叠放层级：保证压在相邻兄弟项之上

    // 由 AppShell 注入的 ApplicationWindow 引用
    property var windowRoot: null                // 外部赋值进来的，本文件内不创建，所以搜不到来源
    // 优先使用注入的窗口，未注入时回退到所属窗口
    property var windowObj: windowRoot ? windowRoot : Window.window   // Window.window = "我所在的那个窗口"（附加属性）

    MouseArea {
        anchors.fill: parent
        anchors.rightMargin: 140                 // 右侧让出按钮区，避免拖动区盖住最小化/关闭
        onPressed: (mouse) => {                  // 箭头函数写法：信号带参数时用 (参数) => { }，mouse 是 MouseEvent
            if (mouse.button === Qt.LeftButton) {
                var win = titleBar.windowObj
                if (win && win.startSystemMove)
                    win.startSystemMove()        // 把拖动交给系统：跨屏、Aero Snap 都正确；必须在"按下"瞬间调用
            }
        }
        onDoubleClicked: {                       // 双击标题栏：最大化 / 还原
            var win = titleBar.windowObj
            if (win) win.visibility = (win.visibility === Window.Maximized)
                                       ? Window.Windowed : Window.Maximized
                                                 // Window.Windowed = "普通状态"（退出最大化），尺寸回到最大化前，不是初始 1200×780
        }
    }

    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: Theme.sp4
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.sp3

        Image {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: Theme.fsSubtitle
            Layout.preferredHeight: Theme.fsSubtitle
            source: "qrc:/qt/qml/jjcom/assets/1.png"
            sourceSize.width: Theme.fsSubtitle   // 解码尺寸上限：按 14px 解码，比原图小可省显存
            sourceSize.height: Theme.fsSubtitle
            fillMode: Image.PreserveAspectFit    // 等比缩放到框内，不拉伸变形
            smooth: true                         // 缩放时平滑插值（缩小图片时建议开）
        }

        Text {
            Layout.alignment: Qt.AlignVCenter
            text: "JJCOM"
            color: Theme.textPrimary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsSubtitle
            font.bold: true
        }

        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 1
            Layout.preferredHeight: Theme.fsSubtitle
            color: Theme.border
        }

        Text {
            Layout.alignment: Qt.AlignVCenter
            text: AppRouter.currentTitle
            color: Theme.textSecondary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsBody
        }
    }

    RowLayout {
        anchors.right: parent.right             // 这个 RowLayout 不在其他布局里，所以用 anchors 而不是 Layout.*
        anchors.rightMargin: Theme.sp2
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.sp1

        // 主题切换
        Rectangle {
            Layout.preferredWidth: Theme.iconButtonSize
            Layout.preferredHeight: Theme.iconButtonSize
            radius: Theme.radiusSm
            color: mouseArea1.containsMouse ? Theme.bgSurfaceAlt : "transparent"

            Text {
                anchors.centerIn: parent
                text: ThemeService.dark ? "☀" : "☾"    // 深色主题显示太阳（点了会变亮），浅色显示月亮
                color: Theme.textSecondary
                font.pixelSize: Theme.fsBody
            }
            MouseArea {
                id: mouseArea1
                anchors.fill: parent
                hoverEnabled: true                   // 必须开，否则 containsMouse 恒为 false，悬停变色不会生效
                onClicked: ThemeService.dark = !ThemeService.dark   // 写属性 → 调 C++ setDark → 发信号 → 全界面重算
            }
        }

        // 最小化
        Rectangle {
            Layout.preferredWidth: Theme.iconButtonSize
            Layout.preferredHeight: Theme.iconButtonSize
            radius: Theme.radiusSm
            color: mouseArea2.containsMouse ? Theme.bgSurfaceAlt : "transparent"
            Text {
                anchors.centerIn: parent
                text: "─"
                color: Theme.textSecondary
                font.pixelSize: Theme.fsBody
            }
            MouseArea {
                id: mouseArea2
                anchors.fill: parent
                hoverEnabled: true
                onClicked: { var w = titleBar.windowObj; if (w) w.showMinimized() }
            }
        }

        // 最大化
        Rectangle {
            Layout.preferredWidth: Theme.iconButtonSize
            Layout.preferredHeight: Theme.iconButtonSize
            radius: Theme.radiusSm
            color: mouseArea3.containsMouse ? Theme.bgSurfaceAlt : "transparent"
            Text {
                anchors.centerIn: parent
                text: "▢"
                color: Theme.textSecondary
                font.pixelSize: Theme.fsBody
            }
            MouseArea {
                id: mouseArea3
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    var w = titleBar.windowObj
                    if (w) w.visibility = (w.visibility === Window.Maximized)
                                            ? Window.Windowed : Window.Maximized
                                                 // visibility 是"实际可见状态"，和累积式的 windowState 不是一回事
                }
            }
        }

        // 关闭
        Rectangle {
            Layout.preferredWidth: Theme.iconButtonSize
            Layout.preferredHeight: Theme.iconButtonSize
            radius: Theme.radiusSm
            color: mouseArea4.containsMouse ? Theme.danger : "transparent"   // 悬停变红，提示"这是关闭"
            Text {
                anchors.centerIn: parent
                text: "✕"
                color: mouseArea4.containsMouse ? "white" : Theme.textSecondary
                font.pixelSize: Theme.fsBody
            }
            MouseArea {
                id: mouseArea4
                anchors.fill: parent
                hoverEnabled: true
                onClicked: { var w = titleBar.windowObj; if (w) w.close() }
            }
        }
    }
}
