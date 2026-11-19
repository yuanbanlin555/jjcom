#include "core/platform/SerialPortEnumerator.h"

#include <QHash>
#include <QRegularExpression>
#include <QSettings>

#include <algorithm>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <setupapi.h>

#ifndef DIGCF_PRESENT
#define DIGCF_PRESENT 0x00000002
#endif
#ifndef SPDRP_FRIENDLYNAME
#define SPDRP_FRIENDLYNAME 0x0000000C
#endif

namespace jjcom::core {

namespace {

// GUID_DEVCLASS_PORTS：串口设备类。直接写字面量，避免依赖 devguid.h 里的宏是否可用
const GUID kPortsClassGuid = {0x4d36e978, 0xe325, 0x11ce,
                              {0xbf, 0xc1, 0x08, 0x00, 0x2b, 0xe1, 0x03, 0x18}};

/// 从设备友好名里抽出端口号：'USB-SERIAL CH340 (COM3)' -> 'COM3'
QString portNameFromDescription(const QString &description)
{
    static const QRegularExpression comPattern(QStringLiteral("COM(\\d+)"),
                                               QRegularExpression::CaseInsensitiveOption);
    const auto match = comPattern.match(description);
    if (!match.hasMatch())
        return QString();
    return QStringLiteral("COM") + match.captured(1);
}

} // namespace

QList<SerialPortInfo> SerialPortEnumerator::availablePorts()
{
    // 1) 用 SetupAPI 枚举"端口"设备类，拿到系统友好名（如 USB-SERIAL CH340 (COM3)）
    QHash<QString, QString> friendlyByPort;
    HDEVINFO devInfo = ::SetupDiGetClassDevsW(&kPortsClassGuid, nullptr, nullptr, DIGCF_PRESENT);
    if (devInfo != INVALID_HANDLE_VALUE) {
        SP_DEVINFO_DATA devData;
        ::ZeroMemory(&devData, sizeof(devData));
        devData.cbSize = sizeof(devData);

        for (DWORD index = 0; ::SetupDiEnumDeviceInfo(devInfo, index, &devData); ++index) {
            WCHAR friendly[512] = {0};
            DWORD required = 0;
            if (!::SetupDiGetDeviceRegistryPropertyW(devInfo, &devData, SPDRP_FRIENDLYNAME, nullptr,
                                                     reinterpret_cast<PBYTE>(friendly),
                                                     static_cast<DWORD>(sizeof(friendly) - sizeof(WCHAR)),
                                                     &required))
                continue;

            const QString desc = QString::fromWCharArray(friendly).trimmed();
            const QString port = portNameFromDescription(desc);
            if (port.isEmpty())
                continue;
            // 复合设备可能同端口出现多条记录，保留第一条有意义的友好名
            if (!friendlyByPort.contains(port))
                friendlyByPort.insert(port, desc);
        }
        ::SetupDiDestroyDeviceInfoList(devInfo);
    }

    // 2) QueryDosDevice 确认端口真实存在（不会打开设备，可安全枚举 COM1~COM256）
    QList<SerialPortInfo> infos;
    for (int index = 1; index <= 256; ++index) {
        const QString name = QStringLiteral("COM%1").arg(index);
        WCHAR target[512];
        if (::QueryDosDeviceW(reinterpret_cast<LPCWSTR>(name.utf16()), target, 512) == 0)
            continue;

        SerialPortInfo info;
        info.portName = name;
        info.description = friendlyByPort.value(name, name);
        infos.append(info);
    }

    // 3) 注册表兜底：个别驱动只写 SERIALCOMM 而未注册 DOS 设备名
    if (infos.isEmpty()) {
        QSettings reg(QStringLiteral("HKEY_LOCAL_MACHINE\\HARDWARE\\DEVICEMAP\\SERIALCOMM"),
                      QSettings::NativeFormat);
        for (const QString &key : reg.allKeys()) {
            const QString port = reg.value(key).toString();
            if (port.isEmpty())
                continue;
            SerialPortInfo info;
            info.portName = port;
            info.description = friendlyByPort.value(port, port);
            infos.append(info);
        }
    }

    std::sort(infos.begin(), infos.end(), [](const SerialPortInfo &a, const SerialPortInfo &b) {
        return a.portName.mid(3).toInt() < b.portName.mid(3).toInt();
    });
    return infos;
}

QStringList SerialPortEnumerator::portNames()
{
    QStringList ports;
    const QList<SerialPortInfo> infos = availablePorts();
    ports.reserve(infos.size());
    for (const SerialPortInfo &info : infos)
        ports.append(info.portName);
    return ports;
}

} // namespace jjcom::core
