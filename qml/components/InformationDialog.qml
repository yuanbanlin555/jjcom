import QtQuick
import QtQuick.Controls
import jjcom

Dialog {
    id: dlg
    property string messageText: ""
    property int dialogLevel: 0   // 0=Info, 1=Warning, 2=Error（当前只用于外部区分，未参与配色）

    modal: true                                  // 模态：弹出时挡住背后的交互
    anchors.centerIn: parent                     // Dialog 是 Popup 派生，能用 anchors 定位到父项中央

    background: Rectangle {                      // 插槽：换掉弹窗外框
        color: Theme.bgSurface
        border.color: Theme.borderStrong
        border.width: 1
        radius: Theme.radiusMd
    }

    contentItem: Column {                        // 插槽：内容区改成"文字 + 确定按钮"的竖排
        spacing: Theme.sp3
        padding: Theme.sp4                       // Column 在 Control 里时，padding 会作为内边距生效

        Text {
            text: dlg.messageText
            color: Theme.textPrimary
            font.family: Theme.fontUi
            font.pixelSize: Theme.fsBody
            wrapMode: Text.WordWrap              // 自动折行
            maximumLineCount: 10                 // 最多显示 10 行，超出部分被裁掉（防止长文本撑爆对话框）
        }

        AppButton {
            text: "确定"
            accent: true                         // 用主按钮样式
            onClicked: dlg.accept()              // accept() 关闭弹窗并发出 accepted 信号（区别于 reject）
        }
    }
}
