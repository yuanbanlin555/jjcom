import QtQuick
import QtQuick.Window
import QtQuick.Controls
import jjcom.core
import jjcom

ApplicationWindow {
    id: root
    visible: true
    width: 1200
    height: 780
    minimumWidth: 800
    minimumHeight: 560
    title: "JJCOM"
    color: Theme.bgBase

    // 无边框自绘标题栏（D1 决策）
    flags: Qt.Window | Qt.FramelessWindowHint    // 去掉系统标题栏，标题栏和边缘缩放都由 QML 自绘
                                                 // 代价：移动/缩放/最大化都要自己实现

    // 首次启动时居中显示，避免总停在屏幕左上角
    Component.onCompleted: {                     // 组件创建完成后的生命周期钩子，相当于构造函数的收尾
        x = Math.round((Screen.width - width) / 2)   // Screen 是附加属性，指当前窗口所在的那块屏幕
        y = Math.round((Screen.height - height) / 2)
    }

    AppShell {
        anchors.fill: parent
        windowRoot: root
    }

    // 无边框窗口的边缘/角落缩放热区
    Item {
        id: resizeLayer
        anchors.fill: parent
        z: 1000                                  // 压在最上层，否则边缘的鼠标事件会被下面的页面吃掉

        component ResizeHandle: MouseArea {      // 内联组件：在文件内定义一个小型可复用类型，不用单独建 .qml 文件
            property int edges: 0                // 位掩码：用 Qt.LeftEdge | Qt.TopEdge 这类按位或组合出"哪条边/哪个角"
            property int thickness: 6
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton        // 只接收左键，否则右键也会触发拖动

            cursorShape: {                       // 按位判断该显示哪种缩放光标
                if (edges === (Qt.LeftEdge | Qt.TopEdge) || edges === (Qt.RightEdge | Qt.BottomEdge))
                    return Qt.SizeFDiagCursor
                if (edges === (Qt.RightEdge | Qt.TopEdge) || edges === (Qt.LeftEdge | Qt.BottomEdge))
                    return Qt.SizeBDiagCursor
                if (edges === Qt.TopEdge || edges === Qt.BottomEdge)
                    return Qt.SizeVerCursor
                return Qt.SizeHorCursor
            }

            onPressed: (mouse) => {
                if (mouse.button === Qt.LeftButton)
                    root.startSystemResize(edges)   // 交给系统缩放：和 startSystemMove 同一套机制，
                                                    // edges 告诉系统拖的是哪条边/哪个角
            }
        }

        // 四条边（两端留出 10px 给角落）
        ResizeHandle {
            edges: Qt.LeftEdge
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.topMargin: 10
            anchors.bottomMargin: 10
            width: 6
        }

        ResizeHandle {
            edges: Qt.RightEdge
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.topMargin: 10
            anchors.bottomMargin: 10
            width: 6
        }

        ResizeHandle {
            edges: Qt.TopEdge
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            height: 6
        }

        ResizeHandle {
            edges: Qt.BottomEdge
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            height: 6
        }

        // 四个角落
        ResizeHandle {
            edges: Qt.LeftEdge | Qt.TopEdge
            anchors.left: parent.left
            anchors.top: parent.top
            width: 10
            height: 10
        }

        ResizeHandle {
            edges: Qt.RightEdge | Qt.TopEdge
            anchors.right: parent.right
            anchors.top: parent.top
            width: 10
            height: 10
        }

        ResizeHandle {
            edges: Qt.LeftEdge | Qt.BottomEdge
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            width: 10
            height: 10
        }

        ResizeHandle {
            edges: Qt.RightEdge | Qt.BottomEdge
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            width: 10
            height: 10
        }
    }
}
