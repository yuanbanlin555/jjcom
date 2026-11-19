import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.core
import jjcom

Item {
    id: shell

    // 由 Main.qml 注入 ApplicationWindow 引用，供标题栏拖动与窗口按钮使用
    property var windowRoot: null

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.titleBarHeight
            windowRoot: shell.windowRoot
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            SideNav {
                Layout.preferredWidth: Theme.navWidth
                Layout.fillHeight: true
            }

            Loader {
                Layout.fillWidth: true
                Layout.fillHeight: true
                active: AppRouter.pageSource !== ""
                source: AppRouter.pageSource
                asynchronous: false
            }
        }

        StatusBar {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.statusBarHeight
        }
    }
}
