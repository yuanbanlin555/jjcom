pragma Singleton                                // 单例声明：全工程只实例化一份，QML 里直接 Theme.xxx 访问
import QtQuick
import jjcom.core

QtObject {                                      // 不画任何东西的纯数据容器，只放"设计令牌"
    readonly property bool dark: ThemeService.dark   // readonly = 只读绑定：外部不能赋值，
                                                     // 值随 C++ 的 ThemeService.dark 变化自动重算

    // 颜色
    readonly property color bgBase:        dark ? "#111317" : "#F5F6F8"   // 每行格式：深色值 : 浅色值，靠 dark 三元切换
    readonly property color bgSurface:     dark ? "#1A1D23" : "#FFFFFF"
    readonly property color bgSurfaceAlt:  dark ? "#20242B" : "#F0F2F5"
    readonly property color bgElevated:    dark ? "#262A33" : "#FFFFFF"
    readonly property color border:        dark ? "#2B3037" : "#DDE1E6"
    readonly property color borderStrong:  dark ? "#3A414B" : "#C4C9D0"
    readonly property color textPrimary:   dark ? "#E6E9EF" : "#1C1F23"
    readonly property color textSecondary: dark ? "#9AA3AF" : "#5C6672"
    readonly property color textMuted:     dark ? "#6B7280" : "#9AA0A6"
    readonly property color accent:        dark ? "#4C8DFF" : "#2563EB"
    readonly property color accentHover:   dark ? "#6BA2FF" : "#3B82F6"
    readonly property color accentText:    "#FFFFFF"                      // 强调色上的文字，两套主题都用白
    readonly property color success:       dark ? "#3DD68C" : "#12A150"
    readonly property color warning:       dark ? "#F5B94A" : "#B45309"
    readonly property color danger:        dark ? "#F26D6D" : "#C62828"
    readonly property color rxText:        dark ? "#C7D2FE" : "#1E3A8A"   // 接收方向专用色（日志/报文里区分收发）
    readonly property color txText:        dark ? "#A7F3D0" : "#065F46"   // 发送方向专用色
    readonly property color highlight:     dark ? "#7C5A00" : "#FFE9A8"   // 搜索命中高亮底
    readonly property color selection:     dark ? "#1E40AF" : "#BFDBFE"   // 文本选中底色

    // 消息气泡
    readonly property color bubbleRxBg:     dark ? "#16241C" : "#F1FAF4"   // 底色与描边成对定义，保证两套主题都有对比度
    readonly property color bubbleRxBorder: dark ? "#24402F" : "#CFE7DA"
    readonly property color bubbleTxBg:     dark ? "#141E2E" : "#EEF3FC"
    readonly property color bubbleTxBorder: dark ? "#24344D" : "#D2DFF2"

    // 姿态仪表
    readonly property color gaugeSky:     dark ? "#16303D" : "#CFE6F7"    // 人工地平线的上半（天空）
    readonly property color gaugeGround:  dark ? "#3A2A1C" : "#E8DCC8"    // 下半（地面）
    readonly property color gaugeHorizon: dark ? "#E6E9EF" : "#5C6672"    // 地平线
    readonly property color gaugeLadder:  dark ? "#8FA3B5" : "#4A5562"    // 俯仰刻度梯

    // 日志级别徽章：背景与文字成对定义，保证黑白主题下都有足够对比度
    readonly property color logInfoBg:    dark ? "#1F2A1F" : "#E3F4E6"
    readonly property color logInfoText:  dark ? "#B7E4C0" : "#1E6B32"
    readonly property color logWarnBg:    dark ? "#3A2F10" : "#FDF1D6"
    readonly property color logWarnText:  dark ? "#F0D48A" : "#8A6417"
    readonly property color logErrorBg:   dark ? "#3A1F1F" : "#FBE3E3"
    readonly property color logErrorText: dark ? "#F0A8A8" : "#A32B2B"
    readonly property color logDebugBg:   dark ? "#1F2A3A" : "#E4EDF9"
    readonly property color logDebugText: dark ? "#A9C7EA" : "#2B5A96"

    // 排版
    readonly property string fontUi:   "Microsoft YaHei UI"   // 界面字体（Windows 内置中文字体）
    readonly property string fontMono: "Cascadia Mono"        // 等宽字体：日志、十六进制报文对齐用
    readonly property int fsCaption: 12                       // 字号阶梯：从注释到标题逐级放大
    readonly property int fsBody:    13
    readonly property int fsSubtitle: 14
    readonly property int fsTitle:   16
    readonly property int fsHeader:  18
    readonly property int fsDisplay: 20

    // 间距
    readonly property int sp1: 4                              // 4px 网格：所有间距都是 4 的倍数，保证视觉节奏统一
    readonly property int sp2: 8
    readonly property int sp3: 12
    readonly property int sp4: 16
    readonly property int sp5: 24
    readonly property int sp6: 32

    // 圆角
    readonly property int radiusSm: 4                         // 小部件（输入框、按钮）
    readonly property int radiusMd: 6                         // 卡片
    readonly property int radiusLg: 10                        // 大容器

    // 控件尺寸
    readonly property int controlHeight: 30                   // 所有行内控件统一高度，保证同一行能对齐
    readonly property int iconButtonSize: 28
    readonly property int titleBarHeight: 44                  // 自绘标题栏高度
    readonly property int navWidth: 200                        // 左侧导航宽度
    readonly property int statusBarHeight: 26                 // 底部状态栏高度

    // 键值表格的定宽（"标签 + 数值"两列），放在 Theme 里是为了让内联组件也能取到：
    // 内联组件拿外层 id 的常量要开 pragma ComponentBehavior: Bound，而 Bound 又会
    // 让同文件里 ListView/Repeater 的 delegate 读不到 modelData/index，得不偿失。
    readonly property int tableLabelWidth: 60                 // 标签列：最长"四元数 W"实测约 57px
    readonly property int tableValueWidth: 100                // 数值列："−157.00 m/s²"这类最长串约 88px
}
