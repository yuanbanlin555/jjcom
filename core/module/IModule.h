#ifndef JJCOM_CORE_IMODULE_H
#define JJCOM_CORE_IMODULE_H

#include <QUrl>
#include <QString>

namespace jjcom::core {

class AppContext;

/// 模块接口。每个功能模块（串口/TCP/UDP/监控/姿态/协议/OTA/日志）实现此接口。
/// 一个模块 = 一个导航项 + 一个页面 + 它自己的 ViewModel 和驱动。
/// 新增功能页面的标准做法：实现 IModule -> 在 AppInitializer 里 registerModule 一行。
class IModule {
public:
    virtual ~IModule() = default;

    virtual QString moduleId() const = 0;          // 唯一标识，如 "serial"
    virtual QString displayName() const = 0;       // 侧边导航显示名，如 "串口助手"
    virtual QString iconText() const = 0;          // 导航图标字符（用字体字符代替图片）
    virtual int     order() const = 0;             // 排序权重，越小越靠上
    virtual QUrl    pageSource() const = 0;        // 页面 qrc 路径：qrc:/qt/qml/jjcom/pages/...
    virtual bool    initialize(core::AppContext &ctx) = 0;   // 建 ViewModel、注册驱动/会话；失败返回 false
    virtual void    shutdown() = 0;                // 释放资源（关闭端口、注销会话）
};

} // namespace jjcom::core

#endif
