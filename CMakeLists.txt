cmake_minimum_required(VERSION 3.16)

project(jjcom VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ---- Qt 模块查找（阶段 2 硬依赖） ----
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 QuickDialogs2 Network Concurrent)

# 抑制 QML 模块策略警告
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

# ---- 可选：Qt SerialPort（阶段 3 才需要） ----
find_package(Qt6 OPTIONAL_COMPONENTS SerialPort)

option(JJCOM_REQUIRE_SERIAL_PORT "强制要求 Qt SerialPort（阶段 3+ 使用）" OFF)
if(JJCOM_REQUIRE_SERIAL_PORT AND NOT Qt6SerialPort_FOUND)
    message(FATAL_ERROR
        "缺少 Qt SerialPort 模块。\n"
        "请打开 D:\\QT\\MaintenanceTool.exe -> Add/Remove -> Qt 6.8.3 ->\n"
        "Additional Libraries -> 勾选 Qt Serial Port -> Update 后重新配置。")
endif()

if(Qt6SerialPort_FOUND)
    message(STATUS "Qt SerialPort 已启用")
    add_compile_definitions(JJCOM_HAS_SERIAL_PORT=1)
else()
    message(STATUS "Qt SerialPort 未找到，跳过串口驱动与模块")
endif()

set(CORE_SOURCES
    core/interfaces/ICommunicationDriver.h
    core/communication/CommunicationTypes.h
    core/communication/CommunicationDriverBase.h
    core/communication/CommunicationDriverBase.cpp
    core/communication/CommunicationDriverFactory.h
    core/communication/CommunicationDriverFactory.cpp
    core/module/IModule.h
    core/module/ModuleRegistry.h
    core/module/ModuleRegistry.cpp
    core/module/ModuleListModel.h
    core/module/ModuleListModel.cpp
    core/event/EventBus.h
    core/event/EventBus.cpp
    core/logger/Logger.h
    core/logger/Logger.cpp
    core/config/ConfigService.h
    core/config/ConfigService.cpp
    core/codec/DataCodec.h
    core/protocol/IProtocolParser.h
    core/protocol/BuiltinParsers.h
    core/protocol/BuiltinParsers.cpp
    core/protocol/ProtocolRegistry.h
    core/protocol/ProtocolRegistry.cpp
    core/platform/SerialPortEnumerator.h
    core/platform/SerialPortEnumerator.cpp
    core/error_codes.h
)

set(SERVICE_SOURCES
    services/RingBuffer.h
    services/RingBuffer.cpp
    services/GlobalTrafficService.h
    services/GlobalTrafficService.cpp
    services/SessionRegistry.h
    services/SessionRegistry.cpp
    services/ThemeService.h
    services/ThemeService.cpp
)

set(MODEL_SOURCES
    models/LogModel.h
    models/LogModel.cpp
    models/LogFilterProxyModel.h
    models/LogFilterProxyModel.cpp
    models/MessageLogModel.h
    models/MessageLogModel.cpp
)

# 模块：log（第二阶段真实可用），其余 6 个为占位
set(MODULE_SOURCES
    modules/log/LogModule.h
    modules/log/LogModule.cpp
    modules/log/LogViewModel.h
    modules/log/LogViewModel.cpp
    modules/serial/SerialModule.h
    modules/serial/SerialModule.cpp
    modules/serial/SerialDriver.h
    modules/serial/SerialDriver.cpp
    modules/serial/SerialViewModel.h
    modules/serial/SerialViewModel.cpp
    modules/serial/SerialSessionManager.h
    modules/serial/SerialSessionManager.cpp
    modules/tcp_client/TcpClientModule.h
    modules/tcp_client/TcpClientModule.cpp
    modules/tcp_client/TcpClientDriver.h
    modules/tcp_client/TcpClientDriver.cpp
    modules/tcp_client/TcpClientViewModel.h
    modules/tcp_client/TcpClientViewModel.cpp
    modules/tcp_server/TcpServerModule.h
    modules/tcp_server/TcpServerModule.cpp
    modules/tcp_server/TcpServerDriver.h
    modules/tcp_server/TcpServerDriver.cpp
    modules/tcp_server/TcpServerViewModel.h
    modules/tcp_server/TcpServerViewModel.cpp
    modules/udp/UdpModule.h
    modules/udp/UdpModule.cpp
    modules/udp/UdpDriver.h
    modules/udp/UdpDriver.cpp
    modules/udp/UdpViewModel.h
    modules/udp/UdpViewModel.cpp
    modules/monitor/MonitorModule.h
    modules/monitor/MonitorModule.cpp
    modules/monitor/MonitorViewModel.h
    modules/monitor/MonitorViewModel.cpp
    modules/attitude/AttitudeModule.h
    modules/attitude/AttitudeModule.cpp
    modules/attitude/AttitudeViewModel.h
    modules/attitude/AttitudeViewModel.cpp
    modules/attitude/n200/nav_types.h
    modules/attitude/n200/N200DeviceWorker.h
    modules/attitude/n200/N200DeviceWorker.cpp
    modules/attitude/n200/HiPNUCLink.h
    modules/attitude/n200/HiPNUCLink.cpp
    modules/attitude/n200/HiPNUCCommander.h
    modules/attitude/n200/HiPNUCCommander.cpp
    modules/attitude/n200/HiPNUCAdapter.h
    modules/attitude/n200/HiPNUCAdapter.cpp
    modules/attitude/n200/HiPNUCInsEstimator.h
    modules/attitude/n200/HiPNUCInsEstimator.cpp
    modules/attitude/n200/hipnuc_common.h
    modules/attitude/n200/hipnuc_dec.h
    modules/attitude/n200/hipnuc_dec.c
    modules/protocol/ProtocolModule.h
    modules/protocol/ProtocolModule.cpp
    modules/protocol/ProtocolViewModel.h
    modules/protocol/ProtocolViewModel.cpp
    modules/ota/OtaModule.h
    modules/ota/OtaModule.cpp
    modules/ota/OtaViewModel.h
    modules/ota/OtaViewModel.cpp
)

set(APP_SOURCES
    main.cpp
    app/AppContext.h
    app/AppInitializer.h
    app/AppInitializer.cpp
    app/AppRouter.h
    app/AppRouter.cpp
    app/QmlTypeRegistration.h
    app/QmlTypeRegistration.cpp
)

set(QML_FILES
    qml/Main.qml
    qml/themes/Theme.qml
    qml/layouts/AppShell.qml
    qml/layouts/TitleBar.qml
    qml/layouts/SideNav.qml
    qml/layouts/StatusBar.qml
    qml/components/AppButton.qml
    qml/components/IconButton.qml
    qml/components/AppComboBox.qml
    qml/components/AppTextField.qml
    qml/components/AppCheckBox.qml
    qml/components/SectionPanel.qml
    qml/components/Toast.qml
    qml/components/InformationDialog.qml
    qml/components/StatsChip.qml
    qml/components/ConnectionBadge.qml
    qml/components/MessageLogPanel.qml
    qml/components/SendPanel.qml
    qml/components/MultiSendDialog.qml
    qml/components/AppSlider.qml
    qml/components/HeadingGauge.qml
    qml/components/AttitudeGauge.qml
    qml/pages/log/LogPage.qml
    qml/pages/serial/SerialPage.qml
    qml/pages/tcp_client/TcpClientPage.qml
    qml/pages/tcp_server/TcpServerPage.qml
    qml/pages/udp/UdpPage.qml
    qml/pages/monitor/MonitorPage.qml
    qml/pages/attitude/AttitudePage.qml
    qml/pages/protocol/ProtocolPage.qml
    qml/pages/ota/OtaPage.qml
)

# QML 资源别名：去掉 qml/ 前缀，使模块根 = qml/
foreach(qml IN LISTS QML_FILES)
    file(RELATIVE_PATH _alias "${CMAKE_CURRENT_SOURCE_DIR}/qml" "${CMAKE_CURRENT_SOURCE_DIR}/${qml}")
    set_source_files_properties(${qml} PROPERTIES QT_RESOURCE_ALIAS "${_alias}")
endforeach()

# Theme.qml 为 pragma Singleton，必须在 qmldir 中声明为 singleton，
# 否则 QML 引擎把它当普通组件，Theme.xxx 静态访问会失败
set_source_files_properties(qml/themes/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_executable(appjjcom
    ${APP_SOURCES}
    ${CORE_SOURCES}
    ${SERVICE_SOURCES}
    ${MODEL_SOURCES}
    ${MODULE_SOURCES}
)

qt_add_qml_module(appjjcom
    URI jjcom
    VERSION 1.0
    QML_FILES ${QML_FILES}
    RESOURCES
        assets/1.png
)

target_include_directories(appjjcom PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/modules/attitude/n200
)

target_link_libraries(appjjcom PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Network
    Qt6::Concurrent
)

# 串口友好名枚举依赖 SetupAPI（仅 Windows）
if(WIN32)
    target_link_libraries(appjjcom PRIVATE setupapi)
endif()

if(Qt6SerialPort_FOUND)
    target_link_libraries(appjjcom PRIVATE Qt6::SerialPort)
endif()

set_target_properties(appjjcom PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

install(TARGETS appjjcom
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
