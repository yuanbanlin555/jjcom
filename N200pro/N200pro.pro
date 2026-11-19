# =====================================================================
# N200pro —— HiPNUC N200Pro（HI13 模组）设备库
#
# 只做一件事：串口收发 + HI91 帧解析 + 纯惯导积分，输出公共数据结构。
# 不含任何 UI、不依赖 sigma（FDILink）、不依赖 MAP_BTS。
# 其他项目要复用 N200Pro，链接本库 + common/nav_types.h 即可。
#
# 注意：本设备物理上没有 GPS，NavFrame.gps_valid 恒为 0、经纬度恒为 0。
# =====================================================================

QT += core serialport
TEMPLATE = lib
CONFIG += staticlib c++17

include($$PWD/../api/api.pri)

msvc {
    QMAKE_CFLAGS   += /utf-8
    QMAKE_CXXFLAGS += /utf-8
}

INCLUDEPATH += $$PWD $$PWD/../common
DEPENDPATH  += $$PWD $$PWD/../common

SOURCES += \
    N200DeviceWorker.cpp \
    hipnuc_dec.c \
    HiPNUCLink.cpp \
    HiPNUCCommander.cpp \
    HiPNUCAdapter.cpp \
    HiPNUCInsEstimator.cpp

HEADERS += \
    N200DeviceWorker.h \
    hipnuc_dec.h \
    hipnuc_common.h \
    HiPNUCLink.h \
    HiPNUCCommander.h \
    HiPNUCAdapter.h \
    HiPNUCInsEstimator.h \
    $$PWD/../common/nav_types.h

CONFIG(debug, debug|release) {
    TARGET  = N200prod
    DESTDIR = $$OUT_PWD/../bin/debug
} else {
    TARGET  = N200pro
    DESTDIR = $$OUT_PWD/../bin/release
}
