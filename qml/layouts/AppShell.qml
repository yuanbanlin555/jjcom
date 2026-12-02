import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import jjcom.core
import jjcom

Item {
    id: shell

    // 由 Main.qml 注入 ApplicationWindow 引用，供标题栏拖动与窗口按钮使用
    property var windowRoot: null               // 外部赋值进来的属性，本文件内没有"创建"它，所以搜不到来源

    ColumnLayout {                              // 三行结构：标题栏 / 主体 / 状态栏
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.titleBarHeight
            windowRoot: shell.windowRoot          // 把窗口引用往下传，避免子组件自己去猜所属窗口
        }

        RowLayout {                             // 主体：左导航 + 右页面
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            SideNav {
                Layout.preferredWidth: Theme.navWidth
                Layout.fillHeight: true
            }

            Loader {                             // 动态加载器：按 URL 在运行时实例化页面组件，
                                                 // 换页 = 改 source，旧页面由 Loader 负责销毁
                Layout.fillWidth: true
                Layout.fillHeight: true
                active: AppRouter.pageSource !== ""      // active=false 时不加载（起始为空页的情况）
                source: AppRouter.pageSource             // 页面地址由路由单例提供
                asynchronous: false               // false=同步加载，切页时会有一次阻塞但不会闪空白
            }
        }

        StatusBar {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.statusBarHeight
        }
    }
}
