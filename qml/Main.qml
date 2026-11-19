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
    flags: Qt.Window | Qt.FramelessWindowHint

    // 首次启动时居中显示，避免总停在屏幕左上角
    Component.onCompleted: {
        x = Math.round((Screen.width - width) / 2)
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
        z: 1000

        component ResizeHandle: MouseArea {
            property int edges: 0
            property int thickness: 6
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton

            cursorShape: {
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
                    root.startSystemResize(edges)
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
