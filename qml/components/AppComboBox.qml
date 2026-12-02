import QtQuick
import QtQuick.Controls
import jjcom

ComboBox {
    id: ctrl

    background: Rectangle {                      // 插槽：换掉外框
        color: Theme.bgSurface
        border.color: Theme.borderStrong
        border.width: 1
        radius: Theme.radiusSm
    }

    contentItem: Text {                          // 插槽：收起时显示的那一行字。
                                                 // displayText 是"控件认为该显示的文本"（editable 时跟着输入走），
                                                 // 不是 currentText；默认 contentItem 里的这条绑定被换掉后要自己补
        text: ctrl.displayText
        color: Theme.textPrimary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsBody
        verticalAlignment: Text.AlignVCenter
        leftPadding: Theme.sp2                   // 这里改的是"文字在文本区内"的偏移，不是控件 padding
        elide: Text.ElideRight
    }

    indicator: Canvas { visible: false }         // 插槽：把默认下拉箭头藏掉。给空对象而不是 null，
                                                 // 因为 null 在部分版本会退回默认箭头

    popup: Popup {                               // 插槽：重写下拉弹层
        y: ctrl.height - 1                       // 顶边贴住控件底边，-1 让两个边框重叠 1px 避免双线
        width: ctrl.width                        // 与控件同宽
        implicitHeight: contentItem.implicitHeight   // 弹层高度跟着列表内容走
        padding: 1

        contentItem: ListView {                  // 弹层里的内容 = 一列选项
            clip: true                           // 超范围裁剪，滚动时不画出弹层外
            implicitHeight: contentHeight        // 期望高度 = 所有选项总高，有几个选项就多高
            model: ctrl.popup.visible ? ctrl.delegateModel : null
                                                 // 只在展开时才给数据，避免启动阶段就把所有条目实例化。
                                                 // delegateModel 是"model+delegate"的打包体，ListView 直接用就能沿用条目样式
            currentIndex: ctrl.highlightedIndex  // 列表当前项跟随"高亮项"（鼠标划过/键盘移动都会改 highlightedIndex，
                                                 // 而 currentIndex 只在真正选中时才变）
            ScrollIndicator.vertical: ScrollIndicator { }
                                                 // 附加属性写法：给这个 ListView 挂一根竖向滚动条，
                                                 // 不写则默认不显示滚动条
        }
    }

    implicitHeight: Theme.controlHeight
}
