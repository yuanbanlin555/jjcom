import QtQuick
import jjcom

// 航向罗盘：固定刻度盘 + 随航向旋转的指针，中心下方显示数字读数
Item {
    id: gauge

    property real   heading: 0          // 航向角，0~360，0 为正北
    property string caption: "航向"

    readonly property real normalized: ((heading % 360) + 360) % 360

    implicitWidth: 220
    implicitHeight: 250

    onHeadingChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        width: parent.width
        height: parent.width
        antialiasing: true

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        Component.onCompleted: requestPaint()

        Connections {
            target: Theme
            function onDarkChanged() { canvas.requestPaint() }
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

            // 底盘
            ctx.beginPath()
            ctx.arc(cx, cy, r, 0, Math.PI * 2)
            ctx.fillStyle = Theme.bgSurfaceAlt
            ctx.fill()
            ctx.strokeStyle = Theme.borderStrong
            ctx.lineWidth = 1
            ctx.stroke()

            // 刻度：每 10° 一格，每 30° 加长
            for (var deg = 0; deg < 360; deg += 10) {
                var a = deg * Math.PI / 180
                var major = deg % 30 === 0
                var len = major ? 11 : 5
                ctx.beginPath()
                ctx.moveTo(cx + (r - 4) * Math.sin(a), cy - (r - 4) * Math.cos(a))
                ctx.lineTo(cx + (r - 4 - len) * Math.sin(a), cy - (r - 4 - len) * Math.cos(a))
                ctx.strokeStyle = major ? Theme.borderStrong : Theme.textMuted
                ctx.lineWidth = major ? 1.5 : 1
                ctx.stroke()
            }

            // 四个方位字母（固定在表盘上，不随指针转）
            var font = "bold " + Math.round(r / 9) + "px \"" + Theme.fontUi + "\""
            ctx.font = font
            ctx.textAlign = "center"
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
            ctx.save()
            ctx.translate(cx, cy)
            ctx.rotate(normalized * Math.PI / 180)

            ctx.beginPath()
            ctx.moveTo(0, -r * 0.62)
            ctx.lineTo(6, 0)
            ctx.lineTo(0, 10)
            ctx.lineTo(-6, 0)
            ctx.closePath()
            ctx.fillStyle = Theme.accent
            ctx.fill()

            ctx.beginPath()
            ctx.moveTo(0, 10)
            ctx.lineTo(4, r * 0.32)
            ctx.lineTo(0, r * 0.38)
            ctx.lineTo(-4, r * 0.32)
            ctx.closePath()
            ctx.fillStyle = Theme.textMuted
            ctx.fill()
            ctx.restore()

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
        y: canvas.height - 54
        width: readout.implicitWidth + Theme.sp4
        height: 24
        radius: 12
        color: Theme.bgSurface
        border.color: Theme.border
        border.width: 1

        Text {
            id: readout
            anchors.centerIn: parent
            text: Math.round(gauge.normalized) + "°"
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
