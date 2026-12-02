import QtQuick
import QtQuick.Controls
import jjcom

Rectangle {
    id: toast
    property string message: ""
    property int level: 1   // 0=Info, 1=Warn, 2=Error（用整数当枚举，避免在 QML 里建 enum 的麻烦）

    color: level === 2 ? "#3A1F1F" : (level === 1 ? "#3A2F10" : Theme.bgElevated)   // 嵌套三元：错误 > 警告 > 普通
    border.color: level === 2 ? Theme.danger : (level === 1 ? Theme.warning : Theme.borderStrong)
    border.width: 1
    radius: Theme.radiusMd

    visible: message.length > 0                 // 绑定：没有消息时隐藏。注意在 Layout 里 false 仍占位，
                                                // 想连空间一起收掉得再绑 height/implicitHeight

    Text {
        anchors.fill: parent                   // 文字铺满整块，靠 margins 留出内边距
        anchors.margins: Theme.sp3
        text: toast.message
        color: Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        wrapMode: Text.WordWrap                 // 自动折行，长消息不会撑出框外
    }
}
