# 模块化专业串口调试助手 —— 架构设计文档（第一阶段）

> 状态：**待确认**
> 目标运行环境：Qt 6.8.3 / MinGW 64-bit / Windows 10-11
> 技术栈：Qt 6.8 + C++17 + QML(Qt Quick Controls) + Qt SerialPort + Qt Network + CMake

---

## 1. 需求分析与架构结论

### 1.1 需求归类

把需求拆成"一定要在架构里体现"的四类约束：

| 类别 | 需求原文要点 | 架构落点 |
|---|---|---|
| 通信能力 | 串口/TCP/UDP 统一抽象、可扩展 CAN | `ICommunicationDriver` 统一驱动接口 + 驱动工厂 |
| 功能组织 | 模块低耦合、独立、易增 | `IModule` + `ModuleRegistry` + 模块自带 Controller/ViewModel/Model |
| 界面 | QML 展示、主题统一、Design Tokens | C++ 只暴露 ViewModel/Model，QML 零业务逻辑；`Theme` 单例集中管理令牌 |
| 稳定性 | 不阻塞 UI、大数据量、异常反馈、资源管理 | Qt 异步 IO + 分帧 + 批量刷新 + 环形缓存 + 统一错误对象 + RAII |

### 1.2 关键结论（后续所有设计都基于这五点）

1. **驱动只负责"搬运字节"**，不做格式化、不做协议、不做统计。字节流进入一个**统一的多消费者 RingBuffer**，所有上层组件（UI 分帧、协议解析、文件导出）从这里读，避免多份缓存互相漂移。
2. **每个业务模块 = N 个会话（Session）**，每个会话 = 1 个驱动 + 1 个 Controller + 1 个 ViewModel + N 个 Model。模块本身只负责元信息与会话生命周期；阶段 2-3 每模块只创建 1 个会话，多会话能力在阶段 6 引入，**改动被限制在模块内部**（见第 15.5 节）。
3. **QML 只认 ViewModel**，不 `import` 任何驱动或控制器头文件，也不做 HEX 转换、不做定时发送。ViewModel 在阶段 2-3 注册为 QML 单例，阶段 6 改为"按当前活跃会话动态暴露"（QML 绑定方式不变）。
4. **模块之间零直接引用**：跨模块数据获取必须走**具体的全局 Service getter**（如 `GlobalTrafficService`、`SessionRegistry`）；`EventBus` 只用于"通知性质"事件（主题变化、模块切换、会话生命周期），不承载业务数据。
5. **新增通信方式 = 新增驱动 + 新增模块 + 新增页面 + 一行注册**，不改 `core/`，不改已有模块。

### 1.3 明确不做的事（避免过度设计）

- 不引入第三方 UI 框架（只用 Qt Quick Controls Basic + 自绘组件）。
- 不做 IOC/依赖注入容器，服务通过 `AppContext` 显式传入，编译期可查。
- 不做完整插件热加载（第二阶段只保留注册点，动态库加载留到第六阶段评估）。
- 驱动暂时**不在** `moveToThread` 里跑（理由见第 7 节）。

---

## 2. 架构总览

### 2.1 分层

```
┌──────────────────────────────────────────────────────────────────┐
│  UI 层 (QML only)                                                │
│  Main.qml · layouts · components · pages/serial · pages/tcp ...  │
└───────────────▲──────────────────────────────────────────────────┘
                │ 只绑定 Q_PROPERTY / 调用 Q_INVOKABLE
┌───────────────┴──────────────────────────────────────────────────┐
│  Application 层                                                  │
│  main.cpp · AppInitializer · AppContext · AppRouter · QML 注册    │
└───────────────▲──────────────────────────────────────────────────┘
                │ 创建并装配
┌───────────────┴──────────────────────────────────────────────────┐
│  Modules 层（业务）                                              │
│  serial(Module/Controller/ViewModel/models) · tcp_client · udp   │
│  monitor · protocol · log                                        │
└───────────────▲──────────────────────────────────────────────────┘
                │ 通过统一接口调用，不认具体驱动类型
┌───────────────┴──────────────────────────────────────────────────┐
│  Drivers 层（通信搬运）                                          │
│  SerialDriver · TcpClientDriver · TcpServerDriver · UdpDriver    │
└───────────────▲──────────────────────────────────────────────────┘
                │ 实现
┌───────────────┴──────────────────────────────────────────────────┐
│  Core 层（与业务无关的公共能力）                                  │
│  interfaces · communication · module · event · logger · config   │
│  codec · platform                                                │
└──────────────────────────────────────────────────────────────────┘

  Models 层（可复用的数据模型，被 Modules 使用，不依赖 UI）
  Services 层（可复用的业务服务：统计、文件、编码、配置）
```

臂向说明：`Core` 不依赖任何上层；`Models/Services` 只依赖 `Core`；`Drivers` 只依赖 `Core`；`Modules` 依赖 `Core + Drivers(接口) + Models + Services`；`Application` 依赖全部；`UI` 只依赖 Application 暴露的 QML 类型。

### 2.2 依赖红线（Code Review 时逐条检查）

| 规则 | 反例 |
|---|---|
| `core/` 不得 include `modules/` `drivers/` `qml/` | — |
| `drivers/` 不得 include `modules/` | 驱动里写 `SerialController` |
| 模块 A 不得 include 模块 B | `monitor` 里 `#include "SerialViewModel.h"` |
| QML 不得 include/实例化驱动 | `import jjcom.drivers` |
| ViewModel 不得直接 `new QSerialPort` | 只能通过 Controller |

### 2.3 运行时对象图（第二阶段结束时应达到的状态）

```
QGuiApplication
 └─ AppInitializer
     ├─ ConfigService (QSettings)
     ├─ Logger (控制台 + 滚动文件 + 内存环形) ──> LogModel
     ├─ EventBus（仅通知：主题变化、模块切换、会话生命周期）
     ├─ GlobalTrafficService（按 driverKey 强类型路由，承载业务数据）
     ├─ SessionRegistry（阶段 2-3 占位，阶段 6 激活）
     ├─ CommunicationDriverFactory
     ├─ ModuleRegistry
     │   ├─ SerialModule (serial#0)
     │   │   └─ SerialController
     │   │       ├─ SerialDriver(QSerialPort)
     │   │       ├─ RingBuffer (单会话唯一信源，64MB 上限)
     │   │       ├─ TransportFrameAssembler (传输层分帧)
     │   │       ├─ FrameLogModel / SendHistoryModel
     │   │       └─ SessionStatistics
     │   │   └─ SerialViewModel（QML 单例，按 driverKey 暴露）
     │   ├─ TcpClientModule（第五阶段）
     │   ├─ ...
     │   └─ LogModule
     └─ AppRouter（currentModuleId / pageSource / currentTitle）
QQmlApplicationEngine ── loadFromModule("Jjcom", "Main")
```

---

## 3. 核心抽象设计

### 3.1 统一通信接口 `ICommunicationDriver`

关键设计点：**接口本身就是一个 `QObject`**（含 `Q_OBJECT` 与信号），这样上层只依赖一个类型即可完成 `connect()`，无需额外的桥接类。

```cpp
// core/interfaces/ICommunicationDriver.h
namespace jjcom::core {

enum class ConnectionState { Disconnected, Connecting, Connected, Disconnecting, Error };

struct CommunicationConfig {
    QString      driverType;   // "serial" / "tcp_client" / "tcp_server" / "udp"
    QVariantMap  params;       // 驱动私有参数，键名由各驱动文档定义
};

struct CommunicationError {
    int     code = 0;          // 统一错误码（见 error_codes.h）
    QString message;           // 面向用户的中文提示（可直接弹窗）
    QString detail;            // 原始错误串（只进日志）
    QString source;            // 驱动类型
};

/// 原始接收块：指向 RingBuffer 中一段数据，避免上层 memcpy
struct RawReceiveBlock {
    const char *data;
    qint64      size;
    qint64      ringOffset;    // 在 RingBuffer 中的绝对位置（供导出时定位）
    qint64      timestampMs;
};

class ICommunicationDriver : public QObject {
    Q_OBJECT
    Q_DECLARE_INTERFACE(jjcom::core::ICommunicationDriver,
                        "jjcom.core.ICommunicationDriver/1.0")
public:
    explicit ICommunicationDriver(QObject *parent = nullptr) : QObject(parent) {}
    ~ICommunicationDriver() override = default;

    virtual QString driverType() const = 0;

    virtual bool validateConfiguration(const CommunicationConfig &cfg, QString *reason) const = 0;
    virtual bool setConfiguration(const CommunicationConfig &cfg) = 0;
    virtual CommunicationConfig configuration() const = 0;

    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isConnected() const = 0;
    virtual ConnectionState state() const = 0;

    /// 返回实际写出的字节数；< 0 表示失败。不阻塞。
    virtual qint64 sendData(qint64 channelId, const QByteArray &payload) = 0;

    /// 通道：TCP Client / Serial / UDP 默认 0；TCP Server 每个客户端一个 id
    virtual QList<qint64> channels() const = 0;
    virtual QString channelName(qint64 channelId) const = 0;

    /// 驱动专有能力（DTR / RTS / Break 等），避免上层 dynamic_cast 到具体驱动
    virtual QStringList supportedOptions() const = 0;
    virtual bool setOption(const QString &key, const QVariant &value) = 0;
    virtual QVariant option(const QString &key) const = 0;

    // ---- 线程/插件契约 ----

    /// 将驱动（及其内部子对象）迁移到指定线程，供第六阶段插件/采集线程使用。
    /// 默认实现：直接 QObject::moveToThread；具体驱动可覆盖以做额外清理。
    /// 约束：1) 必须在 open() 前调用；2) 返回 false 时线程归属不变；
    ///       3) 迁移完成前，不得在外部线程调用任何 open/close/sendData。
    virtual bool bindToThread(QThread *target);

    /// 返回当前归属线程；调用方据此判断是否需要 QueuedConnection。
    virtual QThread *boundThread() const { return thread(); }

signals:
    void stateChanged(jjcom::core::ConnectionState state, const QString &detail);
    /// 接收数据：默认 driver=0；TCP Server 每个客户端一个 channelId。
    /// data 指向 RingBuffer，调用方不得长期持有；信号为 Qt::QueuedConnection 时安全。
    void dataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void bytesWritten(qint64 channelId, qint64 bytes);
    void errorOccurred(const jjcom::core::CommunicationError &error);
    void channelAdded(qint64 channelId, const QString &name);
    void channelRemoved(qint64 channelId);
};
}
```

设计说明（补充线程/插件契约，解决"继承 QObject 够不够灵活"的质疑）：

- `bindToThread(QThread*)` 显式暴露了线程迁移入口，让宿主（或插件加载器）不需要知道具体驱动是怎么创建内部子对象的。所有驱动内部的 `QSerialPort`、`QTimer`、缓冲队列都**必须在 `bindToThread` 之后、`open()` 之前**创建，或者在 `open()` 里 lazy 创建并显式 `moveToThread`（这是经验 341319 的教训——串口只能在所属线程创建/访问/销毁）。
- `Q_DECLARE_INTERFACE` 让第六阶段的 `QPluginLoader` 可以通过 `qobject_cast<ICommunicationDriver*>` 识别插件产物；插件侧只需在类头加 Q_INTERFACES 宏。
- `dataReceived` 信号仍走 `QByteArray`（拷贝），而 RingBuffer 的统一信源角色在模块内部完成——驱动只发数据，Controller 负责将字节入 RingBuffer 再广播给上层消费者；这样驱动侧不需要知道 RingBuffer 的存在，保持单一职责。
- `channelId` 从第一版就存在，代价极小，却让 TCP Server（多客户端）不需要再改接口。
- 错误统一成 `CommunicationError`，`message` 必须是可直接展示的中文，`detail` 只进日志。

#### open() 与 sendData() 的精确语义

不同通信方式的 open 时序差异巨大：串口 `open()` 在返回 true 时已经物理连接成功；TCP Client `open()` 可能是异步发起，真正连接成功需要等到 `stateChanged(Connected)`；UDP 没有连接但需要绑定 socket。为了统一语义，`open()` 和状态信号必须按以下契约实现：

| 场景 | `open()` 返回值 | `stateChanged` 时序 |
|---|---|---|
| **串口（同步）** | `true` = 物理打开成功（端口存在、可访问、DTR 已拉起） | 立即发 `Connected` |
| **TCP Client（异步）** | `true` = connect 请求成功发起，**并不代表已连接** | 后续异步发 `Connected` 或 `Error` |
| **TCP Server** | `true` = 监听成功 | 立即发 `Connected`（监听器已就绪；具体客户端通过 `channelAdded` 通知） |
| **UDP** | `true` = socket 绑定成功 | 立即发 `Connected`（UDP 是无连接的，这里"Connected"语义为 socket 可收发） |

**统一规则**：`open()` 返回 `false` 时必须**同步**发 `errorOccurred` + `stateChanged(Error)`；`open()` 返回 `true` 时状态仍可能在后续异步变化，Controller / 上层必须**只以 `stateChanged(Connected)` 作为"可以发数据"的判断依据**，不能只看 `open()` 返回值。`sendData()` 在 `state != Connected` 时一律返回 -1 并发 `errorOccurred`。

`sendData()` 返回值 vs `bytesWritten` 信号：

- **`sendData()` 返回值**：驱动**接受写入**的字节数（等于内核/驱动 buffer 已接受的数量）。对于 Qt SerialPort/TcpSocket/UdpSocket，这基本等于 payload 长度。返回 `-1` 表示"参数非法 / 未连接 / 内核拒绝"。
- **`bytesWritten(channelId, bytes)` 信号**：**实际从硬件发送出去的字节数**，由底层 Qt IODevice 的 `bytesWritten` 信号透传。可能滞后于 `sendData()` 返回值，也可能发生在 `sendData()` 之后很久（内核 buffer 排队）。
- 两者统计的差异：
  - SessionStatistics 的 **TX 接受量** = `sendData()` 返回值之和（UI "待发"统计）；
  - SessionStatistics 的 **TX 实际量** = `bytesWritten` 信号之和（UI "已发"统计）；
  - 差值 = 当前内核/驱动 buffer 排队量。

### 3.2 `CommunicationDriverBase`（公共实现基类）

所有驱动继承它，只实现 `doOpen/doClose/doWrite` 三个纯虚函数：

```cpp
// core/communication/CommunicationDriverBase.h
class CommunicationDriverBase : public ICommunicationDriver {
    Q_OBJECT
public:
    bool open() final;      // 状态机校验 → doOpen → setState → 发 stateChanged
    void close() final;     // doClose → setState
    qint64 sendData(qint64 channelId, const QByteArray &payload) final;
        // 状态机 + 连接态校验 → doWrite → 统计 + 发 bytesWritten 或 errorOccurred

protected:
    virtual bool doOpen(QString *error) = 0;
    virtual void doClose() = 0;
    virtual qint64 doWrite(qint64 channelId, const QByteArray &payload) = 0;

    /// 子类在 readyRead 回调里调用；入参必须是 QSerialPort/QUdpSocket/... 返回的原始 chunk，
    /// 基类只发 dataReceived 信号，不写任何缓存、不发 GlobalTrafficService。
    void emitDataReceived(qint64 channelId, const QByteArray &chunk, qint64 timestampMs);

    void setState(ConnectionState s, const QString &detail);
    void reportError(int code, const QString &message, const QString &detail);
};
```

统一在这里完成：
1. 状态机合法性检查（未连接不能 `sendData`）；
2. 所有 `open/close` 的 `stateChanged` 信号只从 `setState` 一处发出；
3. 所有 `errorOccurred` 只从 `reportError` 一处发出，防止各驱动提示不一致；
4. 所有 `bytesWritten` 只从 `sendData` 发出（语义见第 3.1 节"open 与 sendData 语义"）；
5. 日志埋点（驱动生命周期、写入失败、打开超时）。

**驱动明确不做的事**：
- 驱动**不**写 RingBuffer（RingBuffer 的唯一写入者是 Controller，见第 6.1 节）；
- 驱动**不**调用 GlobalTrafficService（Controller 在 RingBuffer 写入成功后才 publish）；
- 驱动**不**分帧、不统计速率、不做 HEX 转换。

这样做的好处：驱动可独立测试（构造一个 Controller 之外的测试订阅 `dataReceived` 即可），且 Controller → RingBuffer → GlobalTrafficService 的调用次序由 Controller 保证一致。

### 3.3 `CommunicationDriverFactory`

```cpp
using Creator = std::function<ICommunicationDriver *(QObject *)>;
void register(const QString &type, Creator);
ICommunicationDriver *create(const QString &type, QObject *parent) const;
QStringList types() const;
```

- 第二阶段为空表；第三阶段注册 `"serial"`；第五阶段注册 `"tcp_client"` 等。
- 模块只写 `factory.create("serial", this)`，不 `#include` 任何驱动头文件。
- 第六阶段若要支持动态库，只需在注册表外再加一个 `loadPlugin(QString path)`。

### 3.4 模块机制

```cpp
// core/module/IModule.h
class IModule {
public:
    virtual ~IModule() = default;
    virtual QString moduleId() const = 0;        // "serial"
    virtual QString displayName() const = 0;     // "串口助手"
    virtual QString iconText() const = 0;        // 导航图标（字符图标/资源名）
    virtual int     order() const = 0;           // 导航排序
    virtual QUrl    pageSource() const = 0;      // qrc:/qt/qml/Jjcom/pages/serial/SerialPage.qml
    virtual bool    initialize(core::AppContext &ctx) = 0;
    virtual void    shutdown() = 0;
};
```

`ModuleRegistry`：

- `registerModule(std::unique_ptr<IModule>)` → 按 `order` 排序；
- `initializeAll(AppContext&)` / `shutdownAll()`（逆序，保证依赖正确释放）；
- 对外暴露 `ModuleListModel`（角色：`moduleId/displayName/icon/order`）给左侧导航栏；
- `findModule(id)` 仅用于 Router。

`AppRouter`（QML 可见单例）：

```cpp
Q_PROPERTY(QString currentModuleId ...)
Q_PROPERTY(QUrl    pageSource ...)   // Loader.source
Q_PROPERTY(QString currentTitle ...)
Q_INVOKABLE void openModule(const QString &moduleId);
```

页面切换由 `Main.qml` 的一个 `Loader` 完成，`Main.qml` 永远不超过 ~80 行：

```qml
Loader {
    id: pageLoader
    anchors.fill: parent
    source: AppRouter.pageSource
    active: AppRouter.pageSource != ""
}
```

`AppContext` 是**只读服务句柄集合**（不是服务定位器）：

```cpp
struct AppContext {
    ConfigService              *config;
    Logger                     *logger;
    EventBus                   *eventBus;
    GlobalTrafficService       *traffic;      // 跨模块通信事件总线（强类型路由）
    SessionRegistry            *sessions;     // 会话生命周期（阶段 2-3 占位）
    ModuleRegistry             *modules;
    CommunicationDriverFactory *drivers;
};
```

模块在 `initialize(AppContext &ctx)` 里按需取指针；第二阶段只使用 `config / logger / modules / drivers`，`traffic / sessions` 在第三阶段启用。

### 3.5 事件总线 `EventBus`（收窄，仅通知性质）

设计教训（经验 1092229）：**广播式 EventBus 在业务数据场景下必然退化为隐式耦合黑洞**。因此 EventBus 被刻意收窄为"通知性质事件"专用，**不得承载任何业务数据**。

```cpp
class EventBus : public QObject {
    Q_OBJECT
public:
    /// 真实路由：维护 topic → QPointer<QObject> 订阅者映射
    int  subscribe(const QString &topic, QObject *receiver, const char *method);
    void unsubscribe(int token);
    /// 异步投递（Qt::QueuedConnection 到订阅者线程）
    void publish(const QString &topic, const QVariantMap &payload = {});
};
```

只允许的 Topic（共 4 个，后续新增必须明确走 Code Review）：

| Topic | 发布者 | 订阅者 | Payload |
|---|---|---|---|
| `app/themeChanged` | `ThemeService` | 无（仅日志） | `{"dark": true}` |
| `module/activated` | `AppRouter` | 日志、可选的 Monitor | `{"moduleId": "serial"}` |
| `session/created` / `session/destroyed` | `SessionRegistry` | Monitor 页面（多会话列表刷新） | `{"sessionId": "serial#1"}` |
| `driver/openFailed` | `CommunicationDriverBase`（仅在驱动层） | 全局提示入口 | `{"driverType":"serial", "message":"..."}` |

### 3.6 `GlobalTrafficService`（承载业务数据的真实总线，按 driverKey 真实路由）

核心约束：**订阅者必须精确指定自己关心的 driverKey，绝不能先收到所有数据再自行过滤**。否则 EventBus 式的"广播 + 自行过滤"会让订阅者对路由规则产生隐式依赖，最终演变成耦合黑洞（经验 1092229）。

`GlobalTrafficService` 内部维护 `driverKey → 订阅者列表` 的路由表。publish 时只向该 driverKey 的订阅者投递，其他 driverKey 的数据**不会**被传递过来。

```cpp
// services/GlobalTrafficService.{h,cpp}
class GlobalTrafficService : public QObject {
    Q_OBJECT
public:
    // ---- 注册 ----

    /// 一个会话接入时调用；driverKey = "<moduleId>#<sessionIndex>"（如 "serial#0"）
    void registerDriverKey(const QString &driverKey);
    void unregisterDriverKey(const QString &driverKey);
    QStringList registeredDriverKeys() const;   // 供 Monitor 页面列出可用数据源

    // ---- 订阅（订阅者必须精确指定 driverKey） ----

    enum class SignalType {
        BytesAppended,   // driver 输出了新原始字节到 RingBuffer
        StateChanged,    // ConnectionState 变化
        ErrorOccurred,   // 错误事件
        BytesSent        // bytesWritten 透传（硬件实际发出）
    };

    /// 返回订阅 token；unsubscribe 时使用；driverKey 为空时订阅所有
    int subscribe(const QString &driverKey, SignalType type,
                  QObject *receiver, const char *method);
    void unsubscribe(int token);

    // ---- Controller 调用入口（publish；RingBuffer 写入成功后才调用） ----

    /// 调用者必须保证：RingBuffer.append(chunk, ts) 已成功返回且 ringOffset 等于本次
    /// 写入起点（RingBuffer::oldestOffset）。Service 不做额外校验，只做路由。
    void publishBytes(const QString &driverKey, qint64 channelId,
                      qint64 ringOffset, qint64 bytes, qint64 timestampMs);
    void publishState(const QString &driverKey, ConnectionState state, const QString &detail = {});
    void publishError(const QString &driverKey, const CommunicationError &error);
    void publishBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);

private:
    // 路由表：driverKey → { SignalType → QVector<SubscriptionEntry> }
    // SubscriptionEntry 持有 QPointer<QObject> + method（防止订阅者析构野指针）
    struct SubscriptionEntry {
        QPointer<QObject> receiver;
        QByteArray        method;
        int               token = 0;
    };
    // 用嵌套 QHash 实现真实路由；publish 时直接查 entry 列表逐个 invokeMethod
    QHash<QString, QHash<SignalType, QVector<SubscriptionEntry>>> m_subs;
};
```

**调用约束**（第 6.3 节接收链路的关键契约）：

| 步骤 | 执行者 | 动作 | 必须在…之后 |
|---|---|---|---|
| ① | Controller | `RingBuffer::append(chunk, ts)` | 驱动发 `dataReceived` |
| ② | Controller | `GlobalTrafficService::publishBytes(driverKey, channelId, ringOffset, bytes, ts)` | **① 必须成功返回** |
| ③ | Controller | `TransportFrameAssembler::feed(chunk, ts)` | ①（RingBuffer 有了数据才能分帧） |
| ④ | GlobalTrafficService | 按路由表 `invokeMethod` 投递 bytesAppended | Controller 调用 publishBytes |
| ⑤ | TransportFrameAssembler / ProtocolParser / RecordFileService | 各自从 RingBuffer 读 | ②（publish 触发但不阻塞 RingBuffer 写） |

为什么要强制 "RingBuffer 写入 → publish" 的顺序？保证订阅者在收到 publishBytes 时，RingBuffer 里一定已经有了对应的字节——否则 ProtocolParser 或 RecordFileService 按 offset 去 RingBuffer 读时可能还读不到（或者读到被 writer 覆盖后的垃圾）。

**线程安全**：所有 publish / subscribe / unsubscribe 操作必须在同一线程（默认 GUI 线程）。若驱动通过 `bindToThread` 迁移到 worker 线程，则 Controller 必须用 `Qt::QueuedConnection` 消费 `dataReceived`，在自己所属线程（GUI）里做 ①-②-③ 三步。这是 `bindToThread` 场景下不崩 UI 的关键——见第 7 节 bindToThread 生命周期流程。

### 3.7 `SessionRegistry`（阶段 6 引入，阶段 2-3 只保留接口）

```cpp
class SessionRegistry : public QObject {
    Q_OBJECT
public:
    QString createSession(const QString &moduleId);      // 返回 "moduleId#N"
    void    destroySession(const QString &sessionKey);
    QObject *viewModel(const QString &sessionKey) const;
signals:
    void sessionCreated(const QString &sessionKey);
    void sessionDestroyed(const QString &sessionKey);
};
```

阶段 2-3 每模块只创建 1 个 session（`serial#0`、`tcp_client#0` ...），`AppRouter` 的 `currentSessionKey` 始终等于 `<currentModuleId>#0`；阶段 6 要多会话时，只需在各模块的 Module 实现里加一个"创建新会话"的槽，`SessionRegistry` 和 `AppRouter` 的契约不变，QML 侧加一个标签栏。

### 3.8 协议解析扩展点（第六阶段用，第一阶段只留接口）

```cpp
// core/interfaces/IProtocolParser.h
class IProtocolParser {
public:
    virtual ~IProtocolParser() = default;
    virtual QString name() const = 0;                       // "Modbus RTU"
    virtual bool    canHandle(const QByteArray &frame) const = 0;
    virtual QVariantMap parse(const QByteArray &frame) const = 0;  // 字段名 -> 值（供 UI 表格）
};
```

`ProtocolRegistry` 按 `name` 注册；Monitor 页面从注册表生成下拉框。**新增 Modbus 只增加一个解析器文件 + 一行注册**。

---

## 4. 模块内部结构（以串口为例，其余模块同构）

```
modules/serial/
├── SerialModule.{h,cpp}        装配者：创建 Controller/ViewModel/Model，注册 QML 类型
├── SerialController.{h,cpp}    业务核心：配置持久化、帧组装、缓存、定时发送、文件导出
├── SerialViewModel.{h,cpp}     QML 门面：属性 + 槽 + 校验 + 单位换算
└── models/
    ├── SerialPortListModel.{h,cpp}    串口列表（端口/描述/VID/PID）
    └── QuickCommandModel.{h,cpp}      常用指令（增删改查 + 持久化）
```

职责边界（写代码时按此判断"这行代码该放哪"）：

| 类 | 允许做的事 | 禁止做的事 |
|---|---|---|
| `SerialModule` | 构造依赖、注册 QML 单例、向 Registry 提供元信息 | 任何业务逻辑 |
| `SerialController` | 驱动生命周期、分帧、缓存策略、统计、定时器、文件读写、持久化 | 任何 UI 文案拼装、任何 QML 类型 |
| `SerialViewModel` | 暴露属性/槽、参数合法性提示、显示模式枚举转换 | 直接触碰驱动、直接读写文件、直接持有 QSerialPort |
| Model | 只做 `beginInsertRows/endInsertRows` 等数据容器职责 | 编码转换、发起通信 |

ViewModel 暴露面（第三阶段实现清单）：

```cpp
// 配置
Q_PROPERTY(QString portName ...)   Q_PROPERTY(int baudRate ...)
Q_PROPERTY(int dataBits ...)       Q_PROPERTY(int stopBits ...)
Q_PROPERTY(int parity ...)         Q_PROPERTY(int flowControl ...)
// 状态
Q_PROPERTY(int state ...)          Q_PROPERTY(QString stateText ...)
Q_PROPERTY(bool paused ...)        Q_PROPERTY(bool autoScroll ...)
Q_PROPERTY(int  displayMode ...)   Q_PROPERTY(bool showTimestamp ...)
Q_PROPERTY(QString filterKeyword ...)
// 模型
Q_PROPERTY(SerialPortListModel* ports ...)  Q_PROPERTY(FrameLogModel* receive ...)
Q_PROPERTY(SendHistoryModel* history ...)   Q_PROPERTY(SessionStatistics* stats ...)
// 动作
Q_INVOKABLE void refreshPorts();   Q_INVOKABLE bool openPort();  Q_INVOKABLE void closePort();
Q_INVOKABLE bool send(QString text, int mode);
Q_INVOKABLE void startPeriodicSend(int intervalMs, int repeat);
Q_INVOKABLE void stopPeriodicSend();
Q_INVOKABLE void clearReceive();   Q_INVOKABLE void clearStatistics();
Q_INVOKABLE bool exportReceive(QString path, int format);
Q_INVOKABLE bool loadSendFile(QString path);
Q_INVOKABLE void setDtr(bool);  Q_INVOKABLE void setRts(bool);  Q_INVOKABLE void sendBreak();
Q_INVOKABLE void clearDeviceBuffers();
```

---

## 5. 工程目录树（完整，标注落地阶段）

```text
jjcom/
├── CMakeLists.txt                      [阶段2 改写]
├── README.md                           [阶段2]
├── docs/
│   ├── ARCHITECTURE.md                 [本文件]
│   ├── drivers.md                      [阶段3：串口驱动使用说明]
│   └── qml_conventions.md              [阶段2：QML 编码约定]
│
├── app/
│   ├── main.cpp                        [阶段2 替换现有 main.cpp]
│   ├── AppInitializer.{h,cpp}          创建服务、注册驱动、注册模块、注册 QML 类型
│   ├── AppContext.h
│   ├── AppRouter.{h,cpp}
│   └── QmlTypeRegistration.{h,cpp}     集中式 qmlRegister*（唯一一处）
│
├── core/
│   ├── interfaces/
│   │   ├── ICommunicationDriver.h
│   │   ├── IModule.h
│   │   └── IProtocolParser.h
│   ├── communication/
│   │   ├── CommunicationDriverBase.{h,cpp}
│   │   ├── CommunicationDriverFactory.{h,cpp}
│   │   ├── TransportFrameAssembler.{h,cpp}   传输层分帧（空闲间隔或固定长度，非协议分帧）
│   │   └── CommunicationTypes.h
│   ├── module/
│   │   ├── ModuleRegistry.{h,cpp}
│   │   └── ModuleListModel.{h,cpp}
│   ├── event/
│   │   └── EventBus.{h,cpp}
│   ├── logger/
│   │   ├── Logger.{h,cpp}
│   │   └── RotatingFileSink.{h,cpp}
│   ├── config/
│   │   └── ConfigService.{h,cpp}
│   ├── codec/
│   │   └── DataCodec.{h,cpp}           HEX/ASCII/UTF-8 编解码 + 严格校验（纯函数）
│   ├── platform/
│   │   ├── SerialPortInfo.h            端口信息结构（跨平台）
│   │   └── SerialPortInfo_win.cpp      VID/PID/描述（SetupAPI）
│   └── error_codes.h
│
├── drivers/
│   ├── serial/
│   │   ├── SerialDriver.{h,cpp}
│   │   ├── SerialConfig.{h,cpp}        类型化配置 <-> CommunicationConfig 转换
│   │   └── SerialPortEnumerator.{h,cpp}
│   ├── tcp/
│   │   ├── TcpClientDriver.{h,cpp}     [阶段5]
│   │   └── TcpServerDriver.{h,cpp}     [阶段5]
│   └── udp/
│       └── UdpDriver.{h,cpp}           [阶段5]
│
├── models/
│   ├── FrameLogModel.{h,cpp}           接收/监控通用的帧记录模型（限行 + 批量插入）
│   ├── SendHistoryModel.{h,cpp}
│   ├── LogModel.{h,cpp}
│   └── StatisticsTypes.h
│
├── services/
│   ├── RingBuffer.{h,cpp}             单会话原始字节流，多消费者只读游标，支持范围锁定
│   ├── SessionStatistics.{h,cpp}       字节数/帧数/速率(EMA)/时长/错误数
│   ├── GlobalStatusService.{h,cpp}     底部状态栏聚合（订阅 GlobalTrafficService.stateChanged）
│   ├── GlobalTrafficService.{h,cpp}   跨模块通信事件总线（强类型信号）
│   ├── SessionRegistry.{h,cpp}         会话生命周期管理（阶段 2-3 占位，阶段 6 激活）
│   ├── RecordFileService.{h,cpp}       TXT/CSV/BIN 导出（QtConcurrent，从 RingBuffer 读）
│   ├── ThemeService.{h,cpp}            主题模式持久化
│   └── ProtocolRegistry.{h,cpp}        [阶段6]
│
├── modules/
│   ├── serial/                         见第 4 节
│   ├── tcp_client/                     [阶段5]
│   ├── tcp_server/                     [阶段5]
│   ├── udp/                            [阶段5]
│   ├── monitor/                        [阶段6]
│   ├── protocol/                       [阶段6]
│   └── log/                            [阶段2 最小可用，阶段4 完善过滤/导出]
│
├── qml/
│   ├── Main.qml                        [阶段2] 顶部栏 + 导航 + Loader + 状态栏
│   ├── layouts/
│   │   ├── AppShell.qml
│   │   ├── TitleBar.qml
│   │   ├── SideNav.qml
│   │   └── StatusBar.qml
│   ├── themes/
│   │   ├── Theme.qml                   pragma Singleton（令牌唯一来源）
│   │   └── ThemeDark.qml / ThemeLight.qml（调色板数据）
│   ├── components/
│   │   ├── AppButton.qml  IconButton.qml  AppComboBox.qml
│   │   ├── AppTextField.qml  AppCheckBox.qml  SectionPanel.qml
│   │   ├── Toast.qml  InformationDialog.qml
│   │   ├── StatsChip.qml  ConnectionBadge.qml
│   │   └── MonoTextArea.qml
│   └── pages/
│       ├── serial/
│       │   ├── SerialPage.qml
│       │   ├── SerialConfigPanel.qml
│       │   ├── ReceivePanel.qml
│       │   ├── SendPanel.qml
│       │   ├── SidePanel.qml           历史/常用指令/统计（可折叠）
│       │   └── AdvancedPanel.qml       DTR/RTS/Break/缓冲清理
│       ├── tcp_client/ ...  tcp_server/ ...  udp/ ...
│       ├── monitor/ ...
│       └── log/ LogPage.qml
│
├── resources/
│   ├── icons/*.svg
│   └── resources.qrc
│
├── tests/
│   ├── CMakeLists.txt
│   ├── tst_datacodec.cpp               阶段3（HEX 校验、UTF-8 截断）
│   ├── tst_frameassembler.cpp          阶段4
│   └── tst_configservice.cpp           阶段2
│
└── importedcontent/                    现有 Figma 占位目录，阶段2 移除 CMake 挂载
```

### 5.1 CMake 组织

单个可执行目标 + 按层分组的源文件列表（拆静态库会引出 QML 插件注册的额外复杂度，当前不划算）：

```cmake
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 SerialPort Network Concurrent Test)

set(CORE_SOURCES      core/... )
set(DRIVER_SOURCES    drivers/... )
set(MODEL_SOURCES     models/... )
set(SERVICE_SOURCES   services/... )
set(MODULE_SOURCES    modules/... )
set(APP_SOURCES       app/... )

qt_add_executable(appjjcom ${APP_SOURCES} ${CORE_SOURCES} ${DRIVER_SOURCES}
                  ${MODEL_SOURCES} ${SERVICE_SOURCES} ${MODULE_SOURCES})
qt_add_qml_module(appjjcom URI Jjcom VERSION 1.0 QML_FILES ${QML_FILES})
```

QML 资源路径约定：`qml/` 下文件通过 `QT_RESOURCE_ALIAS` 去掉 `qml/` 前缀，使模块根 = `qml/`，从而 `engine.loadFromModule("Jjcom", "Main")` 与 `import "components"` 这类相对导入都成立。（阶段2 首次编译时验证 alias 行为，若 Qt 版本不支持则退回 `engine.load(QUrl("qrc:/qt/qml/Jjcom/qml/Main.qml"))`，QML 内容不受影响。）

C++ 侧 QML 类型注册集中在 `QmlTypeRegistration.cpp`：

```cpp
qmlRegisterSingletonInstance("Jjcom.Core", 1, 0, "AppRouter", router);
qmlRegisterSingletonInstance("Jjcom.Core", 1, 0, "ThemeService", themeService);
qmlRegisterSingletonInstance("Jjcom.Core", 1, 0, "GlobalStatus", globalStatus);
qmlRegisterSingletonInstance("Jjcom.Modules.Serial", 1, 0, "SerialViewModel", serialVm);
```

QML 页面 `import Jjcom.Modules.Serial 1.0` 后使用 `SerialViewModel`，C++ 与 QML 之间只有这一条契约。

---

## 6. 会话数据流（修正版，解决分帧、缓存一致性、多会话扩展质疑）

### 6.1 统一 RingBuffer：唯一信源与多 Reader 完整模型

**驱动只输出原始字节流，不做任何切分**。字节进入**会话级 RingBuffer**（每个会话一个，默认 64MB 上限，可配 8MB–512MB）。**所有上层组件都从 RingBuffer 读，这是唯一信源**——因此"显示内容"、"协议解析结果"、"导出文件"三者之间永远不会出现不一致，它们只是同一份原始字节的不同视图。

#### RingBuffer 公开接口（`services/RingBuffer.{h,cpp}`）

```cpp
class RingBuffer : public QObject {
    Q_OBJECT
public:
    explicit RingBuffer(qint64 maxBytes = 64 * 1024 * 1024, QObject *parent = nullptr);

    // ---- Writer API（仅 Controller 调用，会话内唯一 writer） ----

    /// 写入；返回本次写入起点的绝对 offset（作为 publishBytes 的 ringOffset 参数）。
    /// 若被拒绝（全部被锁定），返回 -1；此时上层会收到 publishBytes 失败信号。
    qint64 append(const QByteArray &chunk, qint64 timestampMs);
    qint64 append(const char *data, qint64 size, qint64 timestampMs);

    /// 清空所有数据（同时释放所有 lock）；仅在"用户手动清空原始数据"时调用。
    void clear();

    // ---- Reader API（多 Reader，每个消费者一个独立 Reader 对象） ----

    /// 为一个新消费者创建 Reader；返回 Reader 对象（由调用方持有，析构时自动释放锁）。
    /// startOffset 传入 -1 表示从 oldestOffset 开始（典型用法）。
    class Reader;
    Reader *createReader(qint64 startOffset = -1);

    // ---- 状态查询 ----

    qint64 oldestOffset() const;   // 最早未被丢弃的字节 offset
    qint64 newestOffset() const;   // 最新字节之后的 offset（下一次 append 的起点）
    qint64 available()   const;   // newestOffset - oldestOffset（当前有效字节数）
    qint64 capacity()    const;   // 最大容量

signals:
    void appendRejected(qint64 requestedBytes);  // 全部被锁定时 append 被拒绝
    void dataDropped(qint64 droppedBytes, qint64 oldestOffsetAfter);  // writer 覆盖未锁定字节

    // ---- Reader 内部类 ----

    class Reader {
    public:
        Reader(RingBuffer *buf, qint64 startOffset);
        ~Reader();                               // 析构时自动 releaseLock
        Reader(const Reader &) = delete;
        Reader &operator=(const Reader &) = delete;

        qint64 cursor() const;                   // 当前读位置（绝对 offset）
        bool   available() const;                // cursor 到 newestOffset 之间是否有数据

        /// 从 cursor 开始读 maxBytes 字节；最多读到 newestOffset。
        /// dataOut 必须已分配 ≥ maxBytes 的空间；返回实际读取字节数。
        qint64 read(char *dataOut, qint64 maxBytes);

        /// 将 cursor 移动到绝对 offset（必须 ≥ oldestOffset，否则被截断）。
        void   seek(qint64 absOffset);
        /// 将 cursor 移动到 newestOffset（跳过所有未读数据）。
        void   skipToEnd();

        /// 锁定 [cursor, cursor + length) 区间不被 writer 覆盖。
        /// 必须在 read() 之前或之后调用；析构时自动解锁。
        void   lockRange(qint64 length);
        /// 显式解锁（析构前调用）；解锁后 writer 可覆盖该范围。
        void   unlockRange();
        bool   hasLock() const;
    };
};
```

#### RingBuffer 内部状态与生命周期

| 内部成员 | 含义 |
|---|---|
| `m_data` | `QByteArray`；物理存储（环形使用） |
| `m_oldestOffset` | 最早未被丢弃的字节的**绝对 offset**（单调递增，永不归零） |
| `m_newestOffset` | 下一次 append 的起点的绝对 offset（单调递增） |
| `m_locks: QHash<qint64, qint64>` | 绝对起点 → 长度；当前所有被 Reader 锁定的区间（可能重叠，Writer 取并集） |

#### Writer 操作：append 的精确行为

1. 计算需要的空间：`needed = chunk.size()`。
2. **没有任何 Reader 持有锁**（`m_locks` 为空）：
   - 如果 `available() + needed > capacity`：先丢弃最老的 `available() + needed - capacity` 字节（前移 `m_oldestOffset`）；
   - 写入，返回旧的 `m_newestOffset` 作为 `ringOffset`。
3. **存在 Reader 持有的锁**：
   - 找到最早锁起点 `lockStart` 与最早锁之前无锁可丢弃的范围：`droppableEnd = min(最早锁起点, m_newestOffset)`；
   - 如果 `needed ≤ droppableEnd - m_oldestOffset`：丢弃 `[m_oldestOffset, droppableEnd - needed]` 区间，成功写入；
   - **否则（全部被锁住）**：发出 `appendRejected`，返回 `-1`；Controller 收到 `-1` 后**不调用 publishBytes**，把数据缓存到临时 pending 队列并在下次写入成功后再 publish（避免丢字节）。

关键规则：
- **Writer 永远不会覆盖被锁定的字节**——任何 Reader 的锁都不会被强制剥夺。
- Writer 的 append 被拒绝时，**会话的接收不会整体停止**，只是这一个 chunk 被延后（Controller 内部有 pending 队列缓冲，上限 256KB；超限才丢并记日志）。这样保证"某个 Reader 长时间不读"不会阻塞整个通信系统。
- Reader 析构时自动解锁——Controller 持有的 TransportFrameAssembler/ProtocolParser/RecordFileService 都有独立的 Reader，各自生命周期结束不会互相影响。

#### Reader 操作：生命周期、游标、锁

- `createReader(startOffset=-1)`：创建后 Reader 的初始 cursor = `startOffset == -1 ? m_oldestOffset : startOffset`。**新建 Reader 时自动从 oldestOffset 起**，所以 TransportFrameAssembler 在会话开始时创建一个 Reader，之后就跟着 cursor 增量读取。
- `read(char *out, maxBytes)`：最多读 `maxBytes`，实际可读范围 `[cursor, min(cursor + maxBytes, m_newestOffset)]`。读完后 cursor 前移实际读取的字节数。
- `lockRange(length)`：在读取一个需要持久持有数据的区间（如 RecordFileService 要把 BIN 导出在后台线程写盘时）调用。被锁的区间不会被 writer 覆盖，即使 Reader 长时间不去读其他位置也不会有问题——因为锁本身就声明了"这段数据必须保留到我解锁"。
- **TransportFrameAssembler 不 lock**：它只做分帧决策，读完全部数据就扔掉，cursor 跟着前进。这意味着它落后太久时，被它还没读的字节可能已被 writer 覆盖——这是可接受的，因为 TransportFrameAssembler 的数据只用于"当前 UI 显示"，协议层和导出都有自己独立的 Reader（必要时还会 lock）。
- **ProtocolParser 在做完整帧解析时会 lock 该帧区间**：保证解析过程中 writer 不会覆盖它正在处理的数据。解析完解锁。
- **RecordFileService 在启动导出时 lock [oldestOffset, newestOffset) 的全部区间**：防止导出过程中 writer 覆盖；导出完成解锁。导出期间 writer append 被拒绝，数据暂存 pending 队列。

#### 处理策略汇总表

| 场景 | 行为 | 后续 |
|---|---|---|
| Writer 正常 append，无锁 | 直接写入，必要时丢最老未锁定字节 | publishBytes 正常走 |
| Writer append，部分有锁 | 丢锁之前的老字节，锁区域保留 | publishBytes 正常走 |
| Writer append，全部被锁 | append 返回 -1；Controller 把 chunk 存 pending 队列（上限 256KB） | pending 队列超限才丢，记日志；解锁后 flush pending |
| Reader 长时间落后不 read | 被 Reader 还没读到的字节若**没被锁**，可以被 writer 覆盖 | Reader 下次 read 返回 0 或读到跳变数据；TransportFrameAssembler 场景可接受；协议/导出不 lock 就会出问题——这是 Reader 职责 |
| Reader lock 了一段后长时间不 unlock | writer append 被拒绝 | Writer 走 pending 队列；但如果 pending 超限，会触发丢失（见上）。**长时间 lock 必须有超时**，导出场景显式持有锁不超过几秒，协议解析 lock 毫秒级 |
| 导出期间 writer 还在继续收数据 | RecordFileService 锁全区间 → writer pending；pending 不丢（64MB 锁上限） | 导出完成解锁后，pending 批量 flush |
| 会话停止接收（用户关闭连接） | Driver close；Controller 停止 feed；RingBuffer 保留数据供用户查看/导出 | 再次打开新会话 → 新建 RingBuffer |
| clear() | 所有数据丢弃，所有 lock 释放，pending 清空 | 后续 append 正常走 |

#### 谁在什么时候 lock？

| 组件 | lock 策略 | 最长时长 | 为什么 |
|---|---|---|---|
| TransportFrameAssembler（UI 分帧） | **永不 lock** | — | 只用于 UI 显示，被覆盖可接受 |
| FrameLogModel 的 pause 场景 | 暂停时 cursor 停止前进，隐含"旧数据需要保留"——但**不 lock**（因为暂停时 writer 可以继续写，RingBuffer 不会丢） | — | pause 不影响 writer；恢复后从 cursor 继续 |
| ProtocolParser（阶段 6） | 每解析一帧，lock 帧区间 | 毫秒级 | 解析过程中 writer 不能覆盖 |
| RecordFileService 导出 | lock 导出范围内全部数据 | 几秒 | 导出是后台 QtConcurrent 任务，必须保证读出的数据一致 |
| 其他业务组件（测试工具、Monitor 页面） | 自行决定是否 lock | — | — |



### 6.2 三层分帧模型：澄清"空闲间隔不是协议分帧"

串口本身没有天然的消息边界。本架构显式把分帧分成**三个独立层次**，各自解决不同问题：

| 层次 | 组件 | 分帧依据 | 产出 | 消费者 |
|---|---|---|---|---|
| **传输层**（必须） | `TransportFrameAssembler` | 空闲间隔 ≥ `frameGapMs`（默认 5ms，可配）或固定长度（≥ 256B） | `TransportFrame{offset, length, timestamp}` | `FrameLogModel`（UI ListView） |
| **协议层**（可选，阶段 6） | `IProtocolParser` 子类 | 协议定义的边界（CRC、魔数+长度、`\r\n`、字节间隔阈值等） | `ProtocolMessage{offset, length, fields}` | 协议面板、Monitor 页面 |
| **原始流**（永不切分） | 无 | — | RingBuffer 里的连续字节 | `RecordFileService`（BIN/TXT/CSV 导出） |

要点：
- **传输层分帧纯粹为了 UI 可读性**——把一长串字节按"设备发完一次"切成几行，时间戳/方向/字节数按帧记录。这**不是协议边界**，不应该被当作完整的消息去解析；协议层有独立的分帧逻辑。
- **协议层是可插拔的**：用户选择 Modbus RTU 时，它用 CRC+地址+长度切；选择 ASCII 时，它用 `\r\n` 切；可以同时启用多个协议，各自独立从同一 RingBuffer 读取，互不干扰。
- **原始流从不被切分**：导出 BIN 时从 RingBuffer 的 `[oldestOffset, newestOffset]` 直接写盘，与"显示了什么"完全解耦——用户暂停显示 10 分钟后导出，导出的还是这 10 分钟里的全部原始字节。

### 6.3 接收链路（统一版本：写入 RingBuffer → publishBytes → 上层消费）

```
硬件 → QSerialPort::readyRead (事件驱动)
  → SerialDriver（在其所属线程）
     ├─ QSerialPort::readAll() → chunk
     └─ emitDataReceived(0, chunk, ts)    // 基类 helper，只发 dataReceived 信号
                                         // 若驱动已 bindToThread 到 worker，
                                         //    → Controller 用 Qt::QueuedConnection 消费
                                         // （第 7 节 "bindToThread 生命周期"）

  → SerialController::onDataReceived(chunk, ts)     // 必须在 Controller 所属线程
     │
     │  ① RingBuffer::append(chunk, ts)             ← 唯一 writer，唯一信源
     │     返回 ringOffset；若返回 -1 → chunk 入 pending 队列
     │     │
     │  ② GlobalTrafficService::publishBytes(       ← 写入成功后才 publish
     │       driverKey="serial#0", channelId=0,
     │       ringOffset, bytes=chunk.size(), ts)
     │     // Service 按 driverKey 路由，只通知精确订阅者
     │     │
     │  ③ TransportFrameAssembler::feed(chunk, ts)
     │     // Assembler 自己持有一个不 lock 的 Reader，
     │     // 按 cursor 增量读取，做传输层分帧（只影响 UI 显示）
     │     // 20ms 合并刷新定时器
     │     → FrameLogModel::appendFrames(rows)
     │     → QML ListView（自动滚动 / 暂停 / 搜索过滤 / 高亮）
     │
     ├─ SessionStatistics::addRx(chunk.size())      ← 每块立即累加
     └─ （可选，阶段 6）ProtocolParser 各实例
           // 各自持有独立的 Reader，从 RingBuffer 读连续原始字节，
           // 独立做协议层分帧（不经过 TransportFrameAssembler）
           // 需要时 lockRange 保证解析过程不被覆盖

  → （任意时刻，后台线程）RecordFileService
     // 持有独立 Reader + 导出范围 lock
     // 从 RingBuffer 指定 offset 范围直接写 BIN/TXT/CSV
```

**关键契约**：
- **① 必须在 ② 之前**（RingBuffer 写入成功 → publishBytes），否则订阅者收到 publishBytes 时去 RingBuffer 按 offset 读会读不到数据（读到 writer 覆盖后的垃圾）。
- **③ 不一定要在 ② 之后**——Controller 可以直接 feed 给 TransportFrameAssembler 而不用等 publishBytes；但 publishBytes 也会触发 Assembler（如果它订阅了 bytesAppended）。当前设计：TransportFrameAssembler 由 Controller 直接 feed（③ 与 ② 并列但都在 ① 之后），ProtocolParser/RecordFileService 通过 GlobalTrafficService 订阅。
- **SessionStatistics.addRx 在 RingBuffer 写入成功之前不调用**——保证字节统计与实际入 RingBuffer 的字节数一致（若 append 被拒绝则不计入统计）。

### 6.4 发送链路（与原方案一致，无变化）

```
QML 输入 → SerialViewModel::send(text, mode)
  → DataCodec::validate/encode（HEX 严格校验：仅 0-9A-F 与空白，长度必须成对，禁止 0x 前缀混用）
  → SerialController::sendPayload(bytes)
  → 追加 CR/LF/CRLF → driver->sendData(0, bytes)
  → CommunicationDriverBase：连接态检查 + 写入 + errorOccurred(失败提示)
  → SendHistoryModel 记录 + SessionStatistics 累加 TX + bytesWritten 回写
```

### 6.5 多会话下的数据流（阶段 6 引入）

每个会话独占一个 RingBuffer 和一套 TransportFrameAssembler/FrameLogModel/ProtocolParser，Controller 通过 `GlobalTrafficService` 用 `driverKey`（`serial#0`、`serial#1`）区分。Monitor/Protocol/Log 页面通过 `driverKey` 订阅——想同时看两个串口的流量，就同时 connect 两个 driverKey，完全不涉及模块间 include。

---

### 7. 线程模型与性能设计

#### 7.1 总体结论

| 事项 | 结论 | 理由 |
|---|---|---|
| 阶段 2-3 通信驱动线程 | **GUI 主线程** | Qt 的 QSerialPort/QTcpSocket/QUdpSocket 是异步事件驱动，本身不阻塞；跨线程搬运引入队列与生命周期风险（经验 341319 表明在非所属线程操作 QSerialPort 会立即触发 parenting 崩溃） |
| 阶段 6 采集线程 | 驱动调用 `bindToThread(worker)` 后 `open()` | 架构已预留契约（见 7.2），Controller 通过 QueuedConnection 消费 |
| RingBuffer 操作线程 | **始终在 Controller 所属线程**（GUI 线程或 Controller 绑定线程） | 单一 writer + 多 Reader 无锁即可 |
| 文件导出 / 大文件读取 | `QtConcurrent::run` + 结果信号回 Controller 线程 | 64MB BIN 写盘不能卡 UI；RingBuffer 读区间被 lock 期间 writer 不能覆盖 |
| GlobalTrafficService 调度 | 全部内部 `invokeMethod` 用 `Qt::QueuedConnection` | 保证 publish 与 subscribe 解耦、可跨线程；订阅者的 receiver 指针会在执行前校验线程亲和性 |

#### 7.2 `bindToThread()` 生命周期流程（**可执行**的步骤序列）

驱动迁移到 worker 线程是第六阶段才启用的能力，但接口契约必须第一阶段就冻结。以下是从"宿主创建驱动"到"宿主销毁驱动"的完整时序，必须严格遵守任何一个步骤，否则会崩溃（经验 341319）：

```
=== 阶段 A：创建（GUI 线程） ===
1. GUI 线程里 factory.create("serial", nullptr) → SerialDriver 被 new 出来
2. Controller（也在 GUI 线程）拿到驱动指针，connect(&driver, dataReceived, Controller, onDataReceived, Qt::QueuedConnection)
   // 必须显式 QueuedConnection：数据在 worker 线程产出，Controller 在 GUI 线程消费
3. [可选] Controller → Driver → bindToThread(workerThread)
   // 具体驱动实现：
   //   bool SerialDriver::bindToThread(QThread *t) {
   //       moveToThread(t);                // 先把自己 move 过去
   //       return true;
   //   }
   // 驱动**绝对不能**在这里 new QSerialPort 或 QTimer——它们必须在目标线程内创建
4. 此时驱动状态：QThread = workerThread，但 QSerialPort/QTimer 还不存在

=== 阶段 B：打开（驱动自己的线程） ===
5. Controller 发 open() 时（任意线程，因 Q_INVOKABLE 会自动 dispatch 到驱动线程）
   CommunicationDriverBase::open() final:
     if (state_ != Disconnected) return false;
     setState(Connecting);
     ok = doOpen(error);                 // 子类实现在驱动线程内创建 QSerialPort + open
6. SerialDriver::doOpen:
     m_port = new QSerialPort(this);    // 在**驱动线程**内创建（this 已在该线程）
     m_port->open();
     // readyRead 在驱动线程内触发 readAll → emitDataReceived → dataReceived 信号
7. open() 返回 true → setState(Connected) → Controller 通过 QueuedConnection 收到

=== 阶段 C：数据收发 ===
   驱动线程:  dataReceived(chunk, ts) ──QueuedConnection──▶ Controller.onDataReceived
   Controller 线程 (GUI):  RingBuffer.append → publishBytes → TransportFrameAssembler.feed
   发送:     Controller → driver->sendData()  // 任意线程，IODevice::write 线程安全

=== 阶段 D：关闭（任何线程发起，必须驱动线程内执行实际清理） ===
8. Controller 调 driver->close()（任意线程）
   CommunicationDriverBase::close() final:
     if (state_ == Disconnected) return;
     setState(Disconnecting);
     doClose();
     setState(Disconnected);
9. SerialDriver::doClose:
     m_port->close();
     delete m_port;  // 在驱动线程内销毁
     m_port = nullptr;

=== 阶段 E：销毁（驱动自己的线程） ===
10. Controller/QObject 树销毁时，驱动作为 Controller child 会自动 delete
    Qt 会在驱动所属线程触发析构，此时 QSerialPort 已在 doClose 里 delete 过，安全
```

**违反契约时的后果**：
- 在 `bindToThread` 前创建了 QSerialPort → 移到 worker 后 QSerialPort 还在 GUI 线程，`moveToThread` 触发 "Cannot create children for a parent that is in a different thread"（经验 341319 典型崩溃）。
- Controller 忘了 `Qt::QueuedConnection` 消费 dataReceived → Controller 的 onDataReceived 在 worker 线程执行，里面 append RingBuffer，UI 定时器又在 GUI 线程读——多线程无锁读写 RingBuffer 立即数据竞争。
- `close()` 在 Controller 线程执行 → `m_port->close()` 在错误线程操作 QSerialPort，崩溃。

**阶段 2-3 的简化**：阶段 2-3 不调用 `bindToThread`，驱动、Controller、RingBuffer 全部在 GUI 线程，QueuedConnection 约束仍然成立（QueuedConnection 跨同线程自动退化为 DirectConnection，没有额外开销）。

#### 7.3 性能验收（阶段 4）

921600bps 连续灌包 10 分钟，UI 滚动流畅、内存稳定（±10MB 内）、行数/统计正确、暂停恢复不丢数据、清空显示后 RingBuffer 仍保留原始字节、清空 RingBuffer 后统计归零。

---

## 8. 配置、日志与错误处理

### 8.1 配置（`ConfigService`，QSettings/INI，组织名 + 应用名固定）

```ini
[core]            themeMode=dark|light|system
[ui]              windowGeometry / navWidth / splitterSizes
[modules/serial]  portName, baudRate, dataBits, stopBits, parity, flowControl
                  displayMode, autoScroll, showTimestamp, frameGapMs, maxRows
                  sendText, sendMode, periodMs, saveDir
```

规则：**模块只读写自己前缀下的键**，键名集中定义在各自 `*Keys.h`，避免散落魔法字符串。

### 8.2 日志（`Logger`）

- 级别：Debug/Info/Warning/Error；分类用 `QString` 域（`serial`、`tcp`、`ui`、`cfg`）；
- 三个 sink：控制台、滚动文件（`./logs/app-YYYYMMDD.log`，单文件 5MB、保留 5 个）、内存环形（5000 条 → `LogModel` 供日志页展示/过滤/导出）；
- 安装 `qInstallMessageHandler`，把 Qt/QML 自身告警也收进日志；
- 文件写入按批 flush（避免每条日志一次 IO）。

### 8.3 错误处理原则

1. 底层返回错误码，中间层翻译成中文提示，UI 只负责展示（`InformationDialog`，不用 `QMessageBox`）。
2. 可恢复错误（写失败、暂时未连接）不断连接；不可恢复错误（端口消失）→ 关闭连接并给出明确原因。
3. 所有用户可见异常都必须"**有提示 + 有日志 + 状态不脏**"（三件事缺一不可）。
4. 禁止 `catch(...)` 吞异常、禁止空 `if` 里静默失败。

---

## 9. 主题与 Design Tokens

`qml/themes/Theme.qml`（`pragma Singleton`）是**唯一**颜色/尺寸来源，页面禁止写死色值：

```qml
pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: ThemeService.dark
    // 颜色
    readonly property color bgBase:        dark ? "#111317" : "#F5F6F8"
    readonly property color bgSurface:     dark ? "#1A1D23" : "#FFFFFF"
    readonly property color bgSurfaceAlt:  dark ? "#20242B" : "#F0F2F5"
    readonly property color border:        dark ? "#2B3037" : "#DDE1E6"
    readonly property color textPrimary:   dark ? "#E6E9EF" : "#1C1F23"
    readonly property color textSecondary: dark ? "#9AA3AF" : "#5C6672"
    readonly property color accent:        dark ? "#4C8DFF" : "#2563EB"
    readonly property color success:       dark ? "#3DD68C" : "#12A150"
    readonly property color warning:       dark ? "#F5B94A" : "#B45309"
    readonly property color danger:        dark ? "#F26D6D" : "#C62828"
    readonly property color rxText:        dark ? "#C7D2FE" : "#1E3A8A"
    readonly property color txText:        dark ? "#A7F3D0" : "#065F46"
    readonly property color highlight:     dark ? "#7C5A00" : "#FFE9A8"
    // 排版
    readonly property string fontUi:   "Microsoft YaHei UI"
    readonly property string fontMono: "Cascadia Mono"
    readonly property int fsCaption: 12; readonly property int fsBody: 13
    readonly property int fsTitle: 16; readonly property int fsHeader: 18
    // 间距 / 圆角 / 控件
    readonly property int sp1: 4; sp2: 8; sp3: 12; sp4: 16; sp5: 24
    readonly property int radiusSm: 4; radiusMd: 6; radiusLg: 10
    readonly property int controlHeight: 30; iconButtonSize: 28
    readonly property int titleBarHeight: 44; navWidth: 200; statusBarHeight: 26
}
```

切换由 `ThemeService`（C++）持久化 `themeMode`，QML 只监听属性变化；**任何页面都不允许出现字面量色值**（阶段2 起用 grep 检查）。

---

## 10. 扩展路径分析

### 10.1 新增一种通信方式（以 TCP Client 为例）

| 需要新增 | 需要修改 |
|---|---|
| `drivers/tcp/TcpClientDriver.{h,cpp}` | `AppInitializer`：`drivers->register("tcp_client", ...)` 一行 |
| `modules/tcp_client/{TcpClientModule,TcpClientController,TcpClientViewModel}.{h,cpp}` + `models/` | `CMakeLists.txt`：源文件与 QML 文件列表 |
| `qml/pages/tcp_client/*.qml` | 无 |
| — | `core/`、`drivers/serial/`、`modules/serial/`：**零改动** |

### 10.2 UDP / TCP Server

- UDP：`channelId` 用远端地址哈希映射（接口已预留），UI 增加"远端地址"列。
- TCP Server：`channelAdded/channelRemoved` 已预留，模块内部维护通道表，QML 侧多一个通道下拉框。

### 10.3 Modbus / 自定义协议

- 只增加 `services/parsers/ModbusRtuParser.cpp` + `ProtocolRegistry::register`；
- 协议层直接从 RingBuffer 读原始字节（**不经过** `TransportFrameAssembler`），产出结构化字段；Monitor 页面消费；`SerialController` 不改。
- 若协议层需要跨驱动复用 → 位于 `core/communication/`，与具体驱动无关。

### 10.4 动态插件（第六阶段评估）

注册点已就位：`CommunicationDriverFactory` + `ModuleRegistry` + `ProtocolRegistry`。只需加 `PluginLoader`（`QPluginLoader` + `IPlugin` 接口），不改现有代码。

---

## 11. 风险清单与对策

| # | 风险 | 影响 | 对策 |
|---|---|---|---|
| R1 | **当前 Qt 6.8.3 安装缺 Qt Serial Port 模块**（已核实 `D:/QT/6.8.3/mingw_64/lib/cmake` 无 `Qt6SerialPort`，bin 下无 DLL） | 阶段 2 可正常编译；阶段 3 阻塞 | 阶段 2 CMake 已改为 OPTIONAL 查找（见 12.5）；进入阶段 3 前必须用 MaintenanceTool 勾选 Qt Serial Port，或在 CMake GUI 手动 `JJCOM_REQUIRE_SERIAL_PORT=ON` 强制报错 |
| R2 | VID/PID 无法从 QSerialPort 获取 | 需求未满足 | `core/platform/SerialPortInfo_win.cpp` 用 SetupAPI 读 `VID_/PID_` 与 friendly name（MinGW 可链 `setupapi`）；非 Windows 降级为空值 |
| R3 | 高波特率下 ListView 卡顿 | 体验差 | 20ms 合并刷新 + 行数上限 + `reuseItems` + 关闭逐行动画；预留"纯文本缓冲模式"作为降级方案 |
| R4 | 无边框自绘窗口在 Windows 缩放下偶发错位 | 视觉/交互缺陷 | 使用 `QQuickWindow::startSystemMove/startSystemResize`（Qt 6.8 可用），8 向缩放热区；预留"原生标题栏"回退开关 |
| R5 | QML 子目录类型名/资源别名行为与预期不符 | 阶段2 返工 | 阶段2 第一件事就是最小验证：alias 方案失败则改 `engine.load(QUrl)`，QML 文件结构不变 |
| R6 | 跨模块通信形成隐式耦合 | 难维护 | EventBus 已收窄为纯通知（4 个 topic），业务数据全部走强类型 `GlobalTrafficService`；Code Review 把关 |
| R7 | ViewModel 膨胀成"第二 Controller" | 违反分层 | 强制规则：ViewModel 不含任何循环/定时器/IO，单文件 ≤ 250 行，超出即拆分 |
| R8 | 传输层分帧的 frameGapMs 设置不当导致显示帧粘连/碎帧 | 显示可读性 | 默认 5ms 且可调；同时保证"字节统计不受传输层分帧影响" |
| R9 | 中文/UTF-8 跨传输层帧截断 | 显示层临时乱码 | 有状态 UTF-8 解码器 + 单测覆盖；协议层直接读 RingBuffer 不受显示帧边界影响 |
| R10 | 定时发送 + 串口异常拔插 | 崩溃 | 驱动状态机统一判空；Controller 在 `stateChanged` 非 Connected 时停表 |
| R11 | 日志与 RingBuffer 双份大数据 | 内存膨胀 | 内存日志上限 5000 条；RingBuffer 上限 64MB（多消费者、范围锁定）；显示模型 2000 行；全部可配 |
| R12 | 未来多串口需求 | 可能重构 | 会话模型已预留（`SessionRegistry` + `driverKey` 路由），见第 15.5 节；改动被限制在模块内部 |

---

## 12. 阶段计划与验收标准

| 阶段 | 交付 | 验收（必须实际编译 + 运行） |
|---|---|---|
| 2 基础框架 | 目录骨架、CMake、AppInitializer、主题、导航、路由、日志页（最小）、空模块页、RingBuffer/GlobalTrafficService 最小骨架 | 编译通过；可切换 7 个模块页；深/浅主题切换全部生效；窗口缩放正常；日志页能看到启动日志 |
| 3 串口核心 | 扫描/配置/开关/收发/HEX/定时/保存/统计；RingBuffer 多 Reader 全量实现；TransportFrameAssembler | 真机串口：收发互通、HEX 校验拦截非法输入、定时发送可停、TXT/CSV/BIN 可导出、拔插不崩溃 |
| 4 串口完善 | 性能、搜索过滤、高亮、历史/收藏、异常提示、大流量测试 | 921600bps 10 分钟压测达标（见 7.3 节） |
| 5 扩展通信 | TCP Client/Server、UDP 接入统一接口 | 三模块与串口共用同一套 UI 组件与统计服务，互不影响 |
| 6 高级功能 | 协议解析、数据监控、多会话、插件评估 | 新增协议不改既有模块代码 |

### 12.5 CMake 阶段感知配置（与 Qt SerialPort 可选查找对齐）

**目标**：阶段 2 在 Qt SerialPort 未安装时也能正常配置和编译；阶段 3 启用串口模块时必须有 Qt SerialPort，缺失则给出明确中文报错。

**根 CMakeLists.txt 的核心策略**：

```cmake
# ---- 阶段 2 必须有的（无 SerialPort 也能编译） ----
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network Concurrent Test)

# ---- 可选：Qt SerialPort ----
# 如果安装了就注册到 cmake target；没安装就跳过。
find_package(Qt6 OPTIONAL_COMPONENTS SerialPort)

# 编译选项：用户（或阶段 3 的 CMakeLists.txt）可以显式要求
option(JJCOM_REQUIRE_SERIAL_PORT "在配置阶段强制要求 Qt SerialPort（用于阶段 3+）" OFF)
if(JJCOM_REQUIRE_SERIAL_PORT AND NOT Qt6SerialPort_FOUND)
    message(FATAL_ERROR
        "缺少 Qt SerialPort 模块。\n"
        "请打开 D:\\QT\\MaintenanceTool.exe → Add/Remove → Qt 6.8.3 →\n"
        "Additional Libraries → 勾选 Qt Serial Port → Update 后重新配置。")
endif()

# ---- 条件性加入串口驱动与模块 ----
if(Qt6SerialPort_FOUND)
    message(STATUS "Qt SerialPort 已启用，将构建 drivers/serial 与 modules/serial")
    set(SERIAL_SOURCES
        drivers/serial/SerialDriver.cpp
        ...)
    add_compile_definitions(JJCOM_HAS_SERIAL_PORT=1)
else()
    message(STATUS "Qt SerialPort 未找到，跳过 drivers/serial 与 modules/serial。\n"
                   "如需启用，先用 MaintenanceTool 安装。")
    set(SERIAL_SOURCES "")
endif()

# 最终 executable
qt_add_executable(appjjcom
    ${APP_SOURCES} ${CORE_SOURCES} ${DRIVER_SOURCES}
    ${MODEL_SOURCES} ${SERVICE_SOURCES} ${MODULE_SOURCES}
    ${SERIAL_SOURCES}
)
target_link_libraries(appjjcom PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Concurrent)
if(Qt6SerialPort_FOUND)
    target_link_libraries(appjjcom PRIVATE Qt6::SerialPort)
endif()
```

阶段 2 的 CMake 流程：`find_package Qt6 REQUIRED Quick QuickControls2 Network Concurrent Test` 成功 → `find_package OPTIONAL SerialPort` 返回未找到（`Qt6SerialPort_FOUND = FALSE`） → `JJCOM_HAS_SERIAL_PORT` 未定义 → 编译通过，串口模块占位页在运行时显示"未启用"提示（`SerialViewModel` 里根据宏缺失提前 return）。

阶段 3 时两种启用方式二选一：
- 用户通过 MaintenanceTool 安装 Qt SerialPort 后重新配置 → `Qt6SerialPort_FOUND = TRUE` → 自动启用；
- 或者在 CMake GUI 里手动 `JJCOM_REQUIRE_SERIAL_PORT=ON`，缺失直接 FATAL_ERROR。

**设计理由**：不让 CMake 强制阻塞阶段 2 的开发，也不让阶段 3 出现"忘了安装 SerialPort 导致编译报 100 行找不到头文件"的困惑。`JJCOM_HAS_SERIAL_PORT` 宏让 C++ 侧可以有条件编译 SerialModule 的注册逻辑，且 SerialViewModel 在运行时显示友好的禁用原因。

---

## 13. 环境前置条件

1. **Qt Serial Port 模块（阶段 3 必需，阶段 2 可选）**：`D:/QT/6.8.3/mingw_64` 下当前没有 `Qt6SerialPort`（已核实）。阶段 2 编译不受影响（CMake 做了可选查找）；进入阶段 3 前必须安装：打开 `D:\QT\MaintenanceTool.exe` → Add/Remove → Qt 6.8.3 → Additional Libraries 勾选 **Qt Serial Port** → Update。
2. Qt Network / Concurrent / Test / Quick / QuickControls2 已存在（已核实），是阶段 2 硬依赖。
3. 编译器/构建套件：MinGW 64-bit（现有构建目录 `build/Desktop_Qt_6_8_3_MinGW_64_bit_Debug` 可用）。
4. 现有根目录的 `main.cpp`、`Main.qml`、`CMakeLists.txt` 属于模板生成的 Hello World，阶段 2 将被替换（不保留原始内容）。
5. `importedcontent/` 是 Figma 导入占位（无 `CMakeLists.txt`），阶段 2 移除其加载代码。

---

## 14. 决策确认

| # | 决策 | 结论 |
|---|---|---|
| D1 | 窗口外壳 | **无边框 + 自绘标题栏**（`startSystemMove` / `startSystemResize` 实现拖拽与 8 向缩放） |
| D2 | 接收区实现 | **分帧 `FrameLogModel` + `ListView`**（逐条时间戳/方向/字节数，支持搜索、过滤、暂停、高亮；默认限 2000 行，20ms 批量刷新） |
| D3 | 会话模型 | **每模块单会话**（ViewModel 注册为 QML 单例） |

以上三项已确认，第二阶段的代码将按此结论实现。唯一仍待外部处理的前置条件是第 13 节的 **Qt Serial Port 模块安装**（不影响第二阶段，影响第三阶段）。

---

## 15. 架构修正与补全（针对 5 个质疑的修订记录）

本章节逐条回应，原文档中的对应段落已同步改写，这里给出集中索引供实现时对照。

### 15.1 通信接口：`ICommunicationDriver` 继承 `QObject` 的灵活性

**质疑**：后续插件加载和跨线程迁移是否足够灵活。

**修正**（第 3.1 节已改写）：
- 新增 `bindToThread(QThread*)`：把线程迁移入口显式暴露出来。所有驱动内部的 `QSerialPort`、`QTimer`、缓冲队列**必须在 `bindToThread` 之后、`open()` 之前**创建——彻底避免经验 341319 中"跨线程 parenting 崩溃"。
- 新增 `Q_DECLARE_INTERFACE`：让 `QPluginLoader` + `qobject_cast<ICommunicationDriver*>` 这条插件加载链路能工作。第六阶段动态插件时，宿主只需创建一个 QThread 调 `bindToThread`，不需要知道具体驱动实现细节。
- 保持接口本身是 `QObject`：这样上层只需 `connect()` 就能消费所有信号，不需要额外的桥接层；`QueuedConnection` 自动处理跨线程调度。

**结论**：继承 `QObject` 本身是正确选择；`bindToThread` + `Q_DECLARE_INTERFACE` 补足了线程迁移和插件契约，后续扩展灵活。

### 15.2 EventBus：是否真的需要

**质疑**：避免模块间出现隐式依赖。

**修正**（第 3.5/3.6 节已改写）：
- **EventBus 被刻意收窄为"纯通知"**：只剩 4 个 topic（主题变化、模块切换、会话生命周期、驱动打开失败），payload 不超过 5 个字段，后续新增必须 Code Review。
- **业务数据全部走强类型 Service**：原 EventBus 里 `comm/raw`、`comm/state` 这类必须按会话/驱动/通道过滤的事件，迁到新组件 `GlobalTrafficService`（`services/GlobalTrafficService.{h,cpp}`），用强类型信号替代字符串 topic。
- `GlobalTrafficService` 维护 `driverKey → 信号路由`，Monitor/Protocol/Log 等模块只 `connect` 自己关心的 driverKey，不会收到广播后自己过滤——这从根上消除了"订阅者必须理解隐式 topic 语义"的耦合黑洞。

**结论**：EventBus 不是不需要，而是**被严格限定用途**——它只处理"通知"，不处理"数据"；数据传递有更显式的 Service。

### 15.3 分帧机制：传输层分帧 ≠ 协议分帧

**质疑**：串口本身没有通用的消息边界，空闲间隔分帧不能等同于协议分帧。

**修正**（第 6.2 节已改写，新增三层分帧模型）：

把之前的"一个 FrameAssembler 管所有"改成三个独立层次：

| 层次 | 组件 | 职责 | 消费者 |
|---|---|---|---|
| 传输层 | `TransportFrameAssembler` | 让 ListView 显示好看（空闲间隔或固定长度切行） | `FrameLogModel`（UI） |
| 协议层 | `IProtocolParser` 子类（阶段 6） | 按协议真正的边界（CRC/魔数+长度/`\r\n` 等）切 | 协议面板、Monitor |
| 原始流 | 无（RingBuffer 原样） | 导出时直接读原始字节，与显示完全解耦 | `RecordFileService` |

关键点：
- **传输层分帧只影响 UI，绝不作为协议解析的输入**——协议层直接读 RingBuffer 里的连续原始字节，从根本上避免了"空闲间隔恰好卡在 CRC 中间"的问题。
- 可以同时启用多个协议，它们各自独立从 RingBuffer 读，互不干扰（同一个串口可以同时跑 Modbus RTU 解析器和自定义帧探测器）。
- 传输层分帧的 `frameGapMs` 设置不当（帧粘连/碎帧）只影响显示可读性，绝不影响字节统计、协议解析和文件导出。

**结论**：原设计中"FrameAssembler 是业务核心"的定位错了——它只是 UI 辅助。三层分离后，串口"没有通用消息边界"的特性被正确保留，协议边界交给可插拔的协议层。

### 15.4 数据缓存一致性

**质疑**：原始数据缓存、显示缓存和导出数据之间如何保证一致性。

**修正**（第 6.1/6.3 节已改写）：

引入**会话级 RingBuffer**（`services/RingBuffer.{h,cpp}`）作为**唯一信源**：
- 驱动输出原始字节 → Controller 写入 RingBuffer；
- TransportFrameAssembler、各 ProtocolParser、RecordFileService **全部从 RingBuffer 读**；
- 不存在第二份原始缓存。

RingBuffer 的关键机制：
- 单 writer、多 reader，每个 reader 独立游标；
- `lockRange(offset, length)` 让 reader 锁定某段数据不被 writer 覆盖（导出 BIN 时调用）；
- 满时优先丢弃未锁定的最老字节；全部锁定时拒绝写入并提示上层。

由此得到一致性保证：
- **显示内容、协议解析结果、导出文件**三者之间永远不会出现不一致——它们只是同一份原始字节的不同视图。
- "清空显示" ≠ "清空 RingBuffer"：前者只影响 TransportFrameAssembler 的显示输出，后者是单独的 `RingBuffer::clear()`。
- 用户暂停显示 10 分钟后导出 BIN，导出的还是这 10 分钟里的全部原始字节（显示暂停不影响 RingBuffer 写入）。

**结论**：统一 RingBuffer + 多消费者只读游标 + 范围锁定，消除了原方案中"ReceiveArchive 与 FrameAssembler 各自持有一份原始数据"的一致性隐患。

### 15.5 多会话扩展：从单会话到多会话的迁移成本

**质疑**：当前每个模块单会话，未来如果需要同时打开多个串口，是否需要调整架构。

**修正**（第 3.7/6.5 节已改写，架构从根上支持）：

引入 `SessionRegistry`（`services/SessionRegistry.{h,cpp}`）和 `driverKey` 路由：

```
driverKey = "<moduleId>#<sessionIndex>"
例：serial#0（阶段 2-3 唯一会话）
    serial#1（阶段 6 新建会话）
```

迁移路径（**改动被限制在模块内部**）：
1. 阶段 2-3：每模块只创建 1 个 session，driverKey = `serial#0`，ViewModel 注册为 QML 单例（`qmlRegisterSingletonInstance`）；QML 侧没有会话概念。
2. 阶段 6：`SerialModule` 内部加"创建/销毁会话"槽；`SerialController` 每个会话独立持有一份 `{driver, RingBuffer, TransportFrameAssembler, FrameLogModel}`；ViewModel 由单例改为"按 `currentSessionKey` 动态暴露"（`Q_PROPERTY` 指向当前会话的 ViewModel 实例）；QML 侧加一个标签栏。

**不需要改的**：`GlobalTrafficService`、`SessionRegistry`、`AppRouter`、`IModule` 接口、所有其他模块、`core/` 下任何文件。

Monitor/Protocol/Log 页面的"同时看两个串口"需求：`GlobalTrafficService` 的信号自带 driverKey，Monitor 页只需要同时 connect 两个 driverKey，完全不涉及模块间 include。

**结论**：多会话能力从一开始就预留了正确的扩展点；阶段 6 激活时改动范围被控制在 `modules/serial/` 内部，不扩散到 core 或其他模块。这是架构正确性带来的好处——不需要为了"以后可能要多会话"而在阶段 2-3 就做复杂的多实例管理。
