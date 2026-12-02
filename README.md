# jjcom

基于 Qt 6 + QML 的**模块化多协议通信调试工具**：串口、TCP 客户端、TCP 服务端、UDP 四类通道统一抽象，配套数据监控、协议解析、惯导姿态仪表、固件升级与日志系统。

界面全部由 QML 编写，C++ 只负责驱动、协议、统计与业务逻辑；每个功能是一个独立模块，新增一种通信方式只需要新增驱动 + 模块 + 页面，不改动已有代码。

---

## 功能

| 模块 | 功能 |
|---|---|
| **串口** | 多会话标签（每个标签独立端口/波特率/日志）、SetupAPI 枚举端口友好名、HEX/文本收发、定时与批量发送、左键切换 / 右键重命名标签 |
| **TCP 客户端** | 单连接，地址端口配置、自动重连状态提示、HEX/文本收发 |
| **TCP 服务端** | 监听 0.0.0.0，多客户端接入列表，"全部客户端"广播或指定单个客户端发送 |
| **UDP** | 本地端口绑定（`bound` 而非 `connected`）、目标地址独立可配、收发统计 |
| **数据监控** | 各会话实时流量曲线（30 Hz 采样 / 30 s 窗口）、包数与字节数统计、会话勾选与自动发现 |
| **姿态仪表** | 接入 N200Pro（HiPNUC HI13）惯导：航向/俯仰/横滚仪表、九轴 IMU、帧率诊断、模块消息 |
| **协议解析** | 内置 HEX / 定长 / 分隔符等解析器，可切换参数；自定义解析器注册到 `ProtocolRegistry` |
| **固件升级** | STM32 Bootloader（串口）与 ESP32 透传（TCP）两条通道，支持 `.ota` 签名包与 `.bin`，CRC32 校验、分块发送、ACK 超时与取消 |
| **日志** | 级别过滤、关键字搜索、CSV / TXT 导出 |

---

## 技术栈

- **C++17** + **Qt 6.8**（Quick、QuickControls2、QuickDialogs2、Network、Concurrent）
- **QML**（Qt Quick Controls 2 Basic 风格 + 自绘组件，无第三方 UI 框架）
- **CMake** 构建，MinGW 64-bit 工具链
- 串口为 **Win32 原生实现**（`CreateFile` + `DCB` + 读线程），不依赖 Qt SerialPort 模块；端口友好名通过 SetupAPI 获取

---

## 目录结构

```
jjcom/
├── main.cpp                 # 入口：初始化 → 建引擎 → 加载 Main.qml
├── CMakeLists.txt
├── app/                     # 应用装配层
│   ├── AppInitializer       # 创建全部服务（唯一所有权持有者）
│   ├── AppContext           # 把服务打包成裸指针，供各模块借用
│   ├── AppRouter            # 当前模块 / 页面 URL / 会话 key
│   └── QmlTypeRegistration  # 核心单例注册（AppRouter、ThemeService）
├── core/                    # 与业务无关的基础设施
│   ├── interfaces/          # ICommunicationDriver 统一驱动接口
│   ├── communication/       # 驱动基类、驱动工厂
│   ├── module/              # IModule、ModuleRegistry、导航模型
│   ├── protocol/            # IProtocolParser、内置解析器、注册表
│   ├── platform/            # 串口枚举（SetupAPI）
│   ├── codec/               # HEX 编解码
│   ├── event/ logger/ config/ # 事件总线、日志、配置
├── services/                # 跨模块全局服务
│   ├── GlobalTrafficService # 各 driverKey 的收发统计与最新状态
│   ├── SessionRegistry      # 会话登记
│   ├── RingBuffer           # 多消费者环形字节缓存
│   └── ThemeService         # 主题（浅色/深色）持久化
├── models/                  # 通用模型（日志模型、过滤代理）
├── modules/                 # 业务模块，每个自带 ViewModel 并注册 QML 单例
│   ├── serial/              # SerialModule / SerialSessionManager / SerialDriver / SerialViewModel
│   ├── tcp_client/ tcp_server/ udp/
│   ├── monitor/ attitude/ protocol/ ota/ log/
│   └── attitude/n200/       # N200Pro 驱动：链路解析、单位/坐标系换算、纯惯导速度估计
├── qml/
│   ├── Main.qml             # ApplicationWindow
│   ├── layouts/             # AppShell、TitleBar、SideNav、StatusBar
│   ├── components/          # AppButton、AppComboBox、仪表、Toast、日志面板等
│   ├── pages/               # 每个模块一页
│   └── themes/              # Theme.qml：设计令牌（颜色/间距/字号）
├── assets/                  # 图标资源
└── docs/
    ├── ARCHITECTURE.md      # 架构设计（分层、驱动抽象、模块生命周期、阶段规划）
    └── PHASE6_PLUGIN_EVALUATION.md
```

---

## 架构要点

1. **驱动只搬运字节。** `ICommunicationDriver` 定义 `open/close/write` 与 `dataReceived/stateChanged/errorOccurred` 等信号；不做协议、不做统计。四种通道实现同一个接口，上层不认具体类型。
2. **驱动工厂按字符串创建。** `CommunicationDriverFactory::registerDriver("serial", ...)`，模块初始化时注册自己的驱动，其他模块（如姿态页复用串口）通过 `ctx.drivers->create("serial")` 获取，避免跨模块 include 驱动类。
3. **模块化。** `IModule` 提供 `moduleId / displayName / iconText / order / pageSource / initialize / shutdown`；`ModuleRegistry` 统一初始化并生成侧边导航模型。任一模块初始化失败则整体启动失败，避免留下死链接。
4. **QML 只认 ViewModel。** 各模块在 `initialize()` 里 `qmlRegisterSingletonInstance("jjcom.modules.xxx", 1, 0, "XxxView", ptr)`，QML 用 `import jjcom.modules.xxx` 后绑定 `Q_PROPERTY`、调用 `Q_INVOKABLE`。
5. **页面切换即销毁重建。** `AppShell` 用一个 `Loader` 绑定 `AppRouter.pageSource`，换页时旧页面销毁、新页面实例化；因此所有需要保留的状态都放在 C++ ViewModel 里，而不是 QML 页面对象上。
6. **主题集中管理。** `Theme.qml` 是所有颜色/间距/字号的唯一来源，`ThemeService` 负责切换与持久化；C++ 侧发 `darkChanged`，QML 里所有 `Theme.xxx` 绑定自动重算。
7. **跨模块零直接引用。** 需要共享数据走具体 Service（`GlobalTrafficService`、`SessionRegistry`）；`EventBus` 只承载通知类事件。

---

## 构建

### 环境要求

- Windows 10 / 11（串口驱动与端口枚举为 Win32 实现）
- Qt 6.8.x（MinGW 64-bit 版本），需包含 Quick、QuickControls2、QuickDialogs2、Network、Concurrent
- CMake ≥ 3.16，Ninja（或使用 Qt Creator 自带工具链）

### Qt Creator

直接用 Qt Creator 打开 `CMakeLists.txt`，选择 **Desktop Qt 6.8.x MinGW 64-bit** 套件，构建并运行即可。

### 命令行

```powershell
# 让 Qt 的 bin 与 MinGW 在 PATH 中
$env:PATH = "D:\QT\Tools\mingw1310_64\bin;D:\QT\6.8.3\mingw_64\bin;" + $env:PATH

cmake -S . -B build -G Ninja `
      -DCMAKE_PREFIX_PATH="D:/QT/6.8.3/mingw_64" `
      -DCMAKE_BUILD_TYPE=Debug

cmake --build build
```

可执行文件为 `build/appjjcom.exe`。

> 单独拷到别的机器运行时，用 `windeployqt --qmldir qml build\appjjcom.exe` 补齐 Qt 运行库（`dist/`、`build/`、`logs/` 已在 `.gitignore` 中排除，不入库）。

可选开关：`-DJJCOM_REQUIRE_SERIAL_PORT=ON` 会强制要求 Qt SerialPort 模块（本项目串口驱动并不使用它，仅在该模块缺失时用于报错提示）。

---

## 已知限制

- **仅支持 Windows**：串口驱动基于 Win32 API，端口友好名依赖 SetupAPI；如需 Linux，需要另写 `/dev/tty*` 枚举与 termios 驱动。
- **N200Pro 无 GPS**：该型号物理上没有 GNSS，`NavFrame.gps_valid` 恒为 0、经纬度恒为 0；当前固件 `air_pressure` 恒为 0，界面显示 0.0 hPa 属正常现象。
- **纯惯导速度会漂移**：无绝对参考时加速度积分必然累积误差，静止段靠 ZUPT 修正，因此"走-停-走"场景可用，长时间连续运动位置不可信。
- **切页不保留页面状态**：见架构要点第 5 条，输入框内容、滚动位置等页面级状态在切页后重置，需要保留的状态应放进 ViewModel。

---

## 文档

- [架构设计文档](docs/ARCHITECTURE.md) —— 分层、驱动抽象、会话模型、模块生命周期、阶段规划与取舍
- [阶段六插件化评估](docs/PHASE6_PLUGIN_EVALUATION.md)
