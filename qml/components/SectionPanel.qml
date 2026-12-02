import QtQuick
import QtQuick.Controls
import jjcom

Column {                                        // 极简"分组容器"：一个标题 + 调用方往里塞的子项
    id: panel
    property string title: ""                    // 标题为空时不占位（见下面 visible）
    spacing: Theme.sp2

    Text {
        text: panel.title
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsSubtitle
        font.bold: true
        visible: panel.title.length > 0           // 绑定：标题为空字符串时自动隐藏，不占高度
    }
}
