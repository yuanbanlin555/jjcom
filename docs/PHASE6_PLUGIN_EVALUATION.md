# 第六阶段 · 插件化方案评估

> 范围：评估"通信驱动 / 协议解析器"以插件形式动态加载的可行性与代价。
> 结论：**保留接口与注册点，暂不实现动态加载**。本文档只做决策记录，不含代码。

## 1. 现状前提

- 驱动：`ICommunicationDriver` 已带 `Q_DECLARE_INTERFACE` 与 `bindToThread()` 契约，
  可由 `CommunicationDriverFactory` 按类型创建。
- 协议：`IProtocolParser` + `ProtocolRegistry`，内置三种解析器均通过注册表挂载。
- 模块：`IModule` + `ModuleRegistry`，编译期注册，页面为 QML 资源。
- 构建目标：Windows 10/11 + Qt 6.8.3 MinGW 64-bit，Debug/Release 双配置。

新增驱动/协议当前只需：
1. 实现接口；
2. 在工厂/注册表登记一行；
3. 重新编译主程序。

这套机制已经满足"新增能力不改既有业务模块代码"，插件化只解决"不重新编译"。

## 2. 三种可选形态

| 方案 | 机制 | 优点 | 主要问题 |
|---|---|---|---|
| Qt 插件（`QPluginLoader`） | 动态库 + `Q_PLUGIN_METADATA` + `Q_INTERFACES` | Qt 原生、`qobject_cast` 直接识别接口；可携带 QML 资源 | **ABI 强绑定**：插件必须与主程序同 Qt 版本、同编译器、同运行库（MinGW 同 runtime）、同 Debug/Release；签名/扫描策略与杀软误报 |
| 普通动态库（C ABI 导出） | `QLibrary` + `extern "C"` 工厂函数 | ABI 稳定、可用任意语言实现 | 需自行维护句柄/生命周期与类型擦除；无法直接跨 DLL 传递 QObject 派生类；QML 资源需另行注册 |
| QML 模块（`qmlRegisterType` / 动态 import） | 插件只提供 QML 组件或 JS | 纯 UI 扩展成本最低 | 无法承载驱动/协议这类 C++ 业务能力；QML 侧仍要 C++ 单例，绕不开 ABI |

## 3. 关键风险

1. **ABI 风险（决定性）**
   Qt 插件依赖 C++ ABI 与 Qt 私有布局。用户侧一旦升级 Qt 小版本或切换 MSVC/MinGW，
   第三方插件必须全部重编。对本项目"单机离线串口工具"的定位，收益远小于维护成本。
2. **部署风险**
   插件 DLL 需与主程序同目录或在固定插件目录；缺少依赖 DLL 时的错误对最终用户不可读，
   需要额外的加载诊断与版本校验。
3. **线程契约**
   驱动可在 `bindToThread()` 后迁移线程，插件卸载时必须保证线程已停止、对象已销毁，
   否则会出现"库已卸载但对象仍在"的悬空调用。插件生命周期需要严格引用计数。
4. **资源与 QML**
   插件若携带 QML，需要 `qt_add_qml_module` 生成独立 URI 并处理 import 路径、
   缓存与版本冲突；调试难度明显高于现有多目录源码。
5. **测试成本**
   当前 CI/本地验证是"整包构建 + 运行"。插件化后需要额外的加载/卸载、重复加载、
   缺失依赖、版本不匹配用例。

## 4. 决策

- **保留以下扩展点，不实现动态加载：**
  - `CommunicationDriverFactory::registerDriver(type, creator)`
  - `ProtocolRegistry::registerParser(id, creator)`
  - `ModuleRegistry::registerModule(...)`
  - `ICommunicationDriver` 的 `Q_DECLARE_INTERFACE` 与 `bindToThread()` 契约
- **新增驱动/协议仍走"编译期注册"**：一行注册 + 重新构建，符合当前迭代节奏。
- **触发重新评估的条件（任一满足再启动插件化）：**
  1. 需要在不重新发版的情况下向现场分发新驱动/协议；
  2. 第三方（非本项目仓库）需要独立交付驱动；
  3. 驱动数量增长到编译时间或包体成为明显瓶颈；
  4. 出现跨平台（Linux/macOS）交付需求，需要按平台分发二进制。

## 5. 若未来启用，推荐路径

1. 优先做 **Qt 插件**（而非 C ABI）：接口已具备 `Q_DECLARE_INTERFACE`，改造成本最低。
2. 固定一套"插件 SDK 版本号 + Qt 版本 + 编译器"三元组，加载时校验，不匹配直接拒绝并给出中文提示。
3. 插件目录固定为 `plugins/<type>/`，加载失败只记录日志、不阻断主程序启动。
4. 卸载流程：先 `close()` 驱动 → 等待工作线程退出 → 销毁对象 → 再 `unload()`；
   或直接采用"只加载不卸载"的保守策略（进程退出时统一释放）。
5. 协议解析器插件优先于驱动插件试点：无硬件依赖、可离线验证、风险最低。
