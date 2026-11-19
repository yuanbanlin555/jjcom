#ifndef JJCOM_CORE_IMODULE_H
#define JJCOM_CORE_IMODULE_H

#include <QUrl>
#include <QString>

namespace jjcom::core {

class AppContext;

/// 模块接口。每个功能模块实现此接口。
class IModule {
public:
    virtual ~IModule() = default;

    virtual QString moduleId() const = 0;          // "serial"
    virtual QString displayName() const = 0;       // "串口助手"
    virtual QString iconText() const = 0;          // 导航图标字符
    virtual int     order() const = 0;             // 排序
    virtual QUrl    pageSource() const = 0;        // qrc:/qt/qml/jjcom/pages/...
    virtual bool    initialize(core::AppContext &ctx) = 0;
    virtual void    shutdown() = 0;
};

} // namespace jjcom::core

#endif
