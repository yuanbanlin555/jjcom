import QtQuick
import jjcom

// 航向罗盘：固定刻度盘 + 随航向旋转的指针，中心下方显示数字读数
Item {
    id: gauge

    property real   heading: 0          // 航向角，0~360，0 为正北
    property string caption: "航向"

    readonly property real normalized: ((heading % 360) + 360) % 360   // 取模归一化：负数也能落回 0~360
    // 外层 % 处理超过 360 的值，加 360 再取模处理负角度

    implicitWidth: 220
    implicitHeight: 250

    onHeadingChanged: canvas.requestPaint()        // Canvas 不会因为属性变化自动重绘，必须手动请求

    Canvas {
        id: canvas
        width: parent.width
        height: parent.width                   // 表盘是正方形：高度跟着宽度走
        antialiasing: true                     // 圆形和斜线需要抗锯齿，否则边缘有锯齿感

        onWidthChanged: requestPaint()          // 尺寸变化也要重绘（画布缓冲区会变）
        onHeightChanged: requestPaint()
        Component.onCompleted: requestPaint()   // 首次显示时画一遍

        Connections {                           // 连到别的对象的信号；这里监听主题切换
            target: Theme
            function onDarkChanged() { canvas.requestPaint() }
            // 关键：Canvas 里的颜色不是 QML 绑定，主题变了它不会自己重画，必须显式请求
        }

        onPaint: {                              // 绘制回调：由 requestPaint() 触发，下一帧执行
            var ctx = getContext("2d")          // 拿 2D 绘图上下文，后面全是 Canvas 2D API
            var w = width
            var h = height
            ctx.clearRect(0, 0, w, h)           // 先清空，否则会叠在上一帧上
            if (w <= 0 || h <= 0)
                return

            var cx = w / 2
            var cy = h / 2
            var r = Math.min(w, h) / 2 - 8      // 半径：取短边一半再留 8px 边距

            // 底盘
            ctx.beginPath()                     // 开始一条新路径（之前的路径会被丢弃）
            ctx.arc(cx, cy, r, 0, Math.PI * 2)  // 圆心、半径、起始角、结束角（弧度）
            ctx.fillStyle = Theme.bgSurfaceAlt
            ctx.fill()
            ctx.strokeStyle = Theme.borderStrong
            ctx.lineWidth = 1
            ctx.stroke()

            // 刻度：每 10° 一格，每 30° 加长
            for (var deg = 0; deg < 360; deg += 10) {
                var a = deg * Math.PI / 180     // 角度转弧度
                var major = deg % 30 === 0
                var len = major ? 11 : 5
                ctx.beginPath()
                ctx.moveTo(cx + (r - 4) * Math.sin(a), cy - (r - 4) * Math.cos(a))
                // 屏幕 y 轴向下，所以"向上"要用 -cos；sin 决定左右
                ctx.lineTo(cx + (r - 4 - len) * Math.sin(a), cy - (r - 4 - len) * Math.cos(a))
                ctx.strokeStyle = major ? Theme.borderStrong : Theme.textMuted
                ctx.lineWidth = major ? 1.5 : 1
                ctx.stroke()
            }

            // 四个方位字母（固定在表盘上，不随指针转）
            var font = "bold " + Math.round(r / 9) + "px \"" + Theme.fontUi + "\""   // 字号按半径缩放，换尺寸不用改
            ctx.font = font
            ctx.textAlign = "center"            // 以绘制点为文字中心，方便按角度摆位
            ctx.textBaseline = "middle"
            ctx.fillStyle = Theme.textSecondary
            var cardinal = [{ t: "N", d: 0 }, { t: "E", d: 90 }, { t: "S", d: 180 }, { t: "W", d: 270 }]
            for (var i = 0; i < cardinal.length; ++i) {
                var ang = cardinal[i].d * Math.PI / 180
                ctx.fillStyle = cardinal[i].t === "N" ? Theme.accent : Theme.textSecondary
                ctx.fillText(cardinal[i].t,
                             cx + (r - 24) * Math.sin(ang),
                             cy - (r - 24) * Math.cos(ang))
            }

            // 指针：北向一端用主题色，尾部用弱色
            ctx.save()                          // 保存当前坐标系，画完再 restore，避免影响后面
            ctx.translate(cx, cy)               // 把原点搬到圆心
            ctx.rotate(normalized * Math.PI / 180)   // 整个坐标系旋转，后面直接按"朝上"画就行

            ctx.beginPath()
            ctx.moveTo(0, -r * 0.62)            // 针尖：向上（负 y）伸出
            ctx.lineTo(6, 0)
            ctx.lineTo(0, 10)
            ctx.lineTo(-6, 0)
            ctx.closePath()                     // 首尾连起来，形成闭合菱形
            ctx.fillStyle = Theme.accent
            ctx.fill()

            ctx.beginPath()
            ctx.moveTo(0, 10)                   // 尾部：向下伸一小段
            ctx.lineTo(4, r * 0.32)
            ctx.lineTo(0, r * 0.38)
            ctx.lineTo(-4, r * 0.32)
            ctx.closePath()
            ctx.fillStyle = Theme.textMuted
            ctx.fill()
            ctx.restore()                       // 恢复坐标系

            // 中心轴
            ctx.beginPath()
            ctx.arc(cx, cy, 4, 0, Math.PI * 2)
            ctx.fillStyle = Theme.bgSurface
            ctx.fill()
            ctx.strokeStyle = Theme.borderStrong
            ctx.lineWidth = 1
            ctx.stroke()
        }
    }

    // 数字读数，压在表盘下沿，避免与指针重叠
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: canvas.height - 54              // 硬编码偏移：表盘底部往上 54px
        width: readout.implicitWidth + Theme.sp4   // 宽度跟着文字长度走（不写死，避免 3 位数被截）
        height: 24
        radius: 12
        color: Theme.bgSurface
        border.color: Theme.border
        border.width: 1

        Text {
            id: readout
            anchors.centerIn: parent
            text: Math.round(gauge.normalized) + "°"   // Math.round 取整，避免小数让文字宽度抖动
            color: Theme.textPrimary
            font.family: Theme.fontMono
            font.pixelSize: Theme.fsSubtitle
            font.bold: true
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: canvas.height + Theme.sp1
        text: gauge.caption
        color: Theme.textSecondary
        font.family: Theme.fontUi
        font.pixelSize: Theme.fsCaption
    }
}
