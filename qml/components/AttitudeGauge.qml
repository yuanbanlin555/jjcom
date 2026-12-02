import QtQuick
import jjcom

// 姿态仪：天空/地面分界随俯仰平移、随翻滚旋转，叠加固定的飞机符号与刻度
Item {
    id: gauge

    property real   pitch: 0            // 俯仰角，正值为抬头
    property real   roll: 0             // 翻滚角，正值为右滚
    property string caption: "俯仰 / 翻滚"

    implicitWidth: 220
    implicitHeight: 250

    onPitchChanged: canvas.requestPaint()      // 属性变化 → 手动请求重绘（Canvas 不会自动跟）
    onRollChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        width: parent.width
        height: parent.width            // 正方形表盘
        antialiasing: true

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        Component.onCompleted: requestPaint()

        Connections {
            target: Theme
            function onDarkChanged() { canvas.requestPaint() }   // 主题切换必须手动重画，颜色不是绑定
        }

        onPaint: {
            var ctx = getContext("2d")
            var w = width
            var h = height
            ctx.clearRect(0, 0, w, h)
            if (w <= 0 || h <= 0)
                return

            var cx = w / 2
            var cy = h / 2
            var r = Math.min(w, h) / 2 - 8
            var rollRad = gauge.roll * Math.PI / 180
            var pxPerDeg = r / 45          // 45° 俯仰正好铺满半径（比例尺）
            var horizon = gauge.pitch * pxPerDeg   // 地平线相对圆心的竖直偏移

            // 圆内绘制天空、地面与俯仰刻度
            ctx.save()
            ctx.beginPath()
            ctx.arc(cx, cy, r, 0, Math.PI * 2)
            ctx.clip()                     // 裁剪成圆：后续所有绘制都被限制在圆内，
                                           // 这样天空/地面铺满整张画布也不会画出圆外

            ctx.translate(cx, cy)          // 原点搬到圆心
            ctx.rotate(-rollRad)           // 反向旋转：飞机固定、世界转（右滚时地平线向左倾斜）

            ctx.fillStyle = Theme.gaugeSky
            ctx.fillRect(-2 * r, -2 * r, 4 * r, 2 * r + horizon)    // 天空：从很上方铺到地平线
                                                                   // 画得比圆大是有意的，靠 clip 兜住
            ctx.fillStyle = Theme.gaugeGround
            ctx.fillRect(-2 * r, horizon, 4 * r, 2 * r)            // 地面：从地平线往下铺

            ctx.strokeStyle = Theme.gaugeHorizon
            ctx.lineWidth = 1.5
            ctx.beginPath()
            ctx.moveTo(-2 * r, horizon)
            ctx.lineTo(2 * r, horizon)
            ctx.stroke()

            // 俯仰刻度：每 10° 一条，整 20° 加长并标数字
            ctx.font = "10px \"" + Theme.fontMono + "\""
            ctx.textAlign = "left"
            ctx.textBaseline = "middle"
            for (var d = -40; d <= 40; d += 10) {
                if (d === 0)
                    continue                // 0° 就是地平线本身，不用再画一条
                var y = horizon - d * pxPerDeg   // 抬头（正 d）时刻度在地平线上方 → 减去
                var half = (d % 20 === 0) ? r * 0.44 : r * 0.24   // 整 20° 的线更长
                ctx.strokeStyle = Theme.gaugeLadder
                ctx.lineWidth = 1
                ctx.beginPath()
                ctx.moveTo(-half, y)
                ctx.lineTo(half, y)
                ctx.stroke()
                if (d % 20 === 0) {
                    ctx.fillStyle = Theme.gaugeLadder
                    ctx.fillText(Math.abs(d), half + 6, y)     // 标绝对值，正负由位置体现
                }
            }

            ctx.restore()                  // 撤销 clip 和旋转，回到屏幕坐标

            // 固定的飞机符号：无论姿态如何变化都保持在屏幕中心
            ctx.save()
            ctx.translate(cx, cy)
            ctx.strokeStyle = Theme.accent
            ctx.lineWidth = 2.5
            ctx.beginPath()
            ctx.moveTo(-r * 0.52, 0)       // 左翼
            ctx.lineTo(-r * 0.18, 0)
            ctx.moveTo(r * 0.18, 0)        // moveTo 断开路径，画两段不相连的线（中间留空给机身）
            ctx.lineTo(r * 0.52, 0)
            ctx.stroke()

            ctx.beginPath()
            ctx.arc(0, 0, 3.5, 0, Math.PI * 2)   // 中心圆点
            ctx.fillStyle = Theme.accent
            ctx.fill()
            ctx.restore()

            // 表圈
            ctx.beginPath()
            ctx.arc(cx, cy, r, 0, Math.PI * 2)
            ctx.strokeStyle = Theme.borderStrong
            ctx.lineWidth = 1
            ctx.stroke()

            // 顶部滚转指示三角，随翻滚角绕表盘转动
            ctx.save()
            ctx.translate(cx, cy)
            ctx.rotate(-rollRad)           // 和地平线同向转，指示当前滚转位置
            ctx.beginPath()
            ctx.moveTo(0, -(r - 2))
            ctx.lineTo(-5, -(r - 13))
            ctx.lineTo(5, -(r - 13))
            ctx.closePath()
            ctx.fillStyle = Theme.accent
            ctx.fill()
            ctx.restore()
        }
    }

    // 数字读数
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: canvas.height - 46          // 压在表盘下沿
        width: readout.implicitWidth + Theme.sp4
        height: 24
        radius: 12
        color: Theme.bgSurface
        border.color: Theme.border
        border.width: 1

        Text {
            id: readout
            anchors.centerIn: parent
            text: "P " + gauge.signed(gauge.pitch) + "°  R " + gauge.signed(gauge.roll) + "°"
            color: Theme.textPrimary
            font.family: Theme.fontMono
            font.pixelSize: Theme.fsCaption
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

    // 带符号的整数显示，例如 +12 / -8
    function signed(value) {           // 本文件内定义的 JS 方法，可直接被绑定表达式调用
        var v = Math.round(value)
        return (v >= 0 ? "+" : "") + v
    }
}
