import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import jjcom.core
import jjcom

Rectangle {
    id: titleBar
    color: Theme.bgSurface
    z: 10

    // 由 AppShell 注入的 ApplicationWindow 引用
    property var windowRoot: null
    // 优先使用注入的窗口，未注入时回退到所属窗口
    property var windowObj: windowRoot ? windowRoot : Window.window

    MouseArea {
        anchors.fill: parent
        anchors.rightMargin: 140
        onPressed: (mouse) => {
            if (mouse.button === Qt.LeftButton) {
                var win = titleBar.windowObj
                if (win && win.startSystemMove)
                    win.startSystemMove()
            }
        }
        onDoubleClicked: {
            var win = titleBar.windowObj
            if (win) win.visibility = (win.visibility === Window.Maximized)
                                       ? Window.Windowed : Window.Maximized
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
            sourceSize.width: Theme.fsSubtitle
            sourceSize.height: Theme.fsSubtitle
            fillMode: Image.PreserveAspectFit
            smooth: true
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
        anchors.right: parent.right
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
                text: ThemeService.dark ? "☀" : "☾"
                color: Theme.textSecondary
                font.pixelSize: Theme.fsBody
            }
            MouseArea {
                id: mouseArea1
                anchors.fill: parent
                hoverEnabled: true
                onClicked: ThemeService.dark = !ThemeService.dark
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
                }
            }
        }

        // 关闭
        Rectangle {
            Layout.preferredWidth: Theme.iconButtonSize
            Layout.preferredHeight: Theme.iconButtonSize
            radius: Theme.radiusSm
            color: mouseArea4.containsMouse ? Theme.danger : "transparent"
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
