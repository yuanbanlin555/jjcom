#include "HiPNUCCommander.h"

#include <QStringList>

QByteArray HiPNUCCommander::make(const QString &command)
{
    return QByteArray(command.toLatin1()) + "\r\n";
}

QByteArray HiPNUCCommander::logFrame(int msgTag, int hz)
{
    // HI13 ASCII LOG 指令的消息关键字 = tag 对应的十六进制名
    // 0x91 → "HI91", 0x92 → "HI92"（之前写的 IMU91/IMU92 是错的！）
    const QString msg = (msgTag == MsgHi92) ? QStringLiteral("HI92")
                                            : QStringLiteral("HI91");

    if (hz <= 0)
        return make(QStringLiteral("LOG %1 ONTIME 0").arg(msg));

    const double period = 1.0 / static_cast<double>(hz);
    const QString periodStr = QString::number(period, 'g', 8);

    return make(QStringLiteral("LOG %1 ONTIME %2").arg(msg, periodStr));
}

QByteArray HiPNUCCommander::unlogAll()
{
    return make(QStringLiteral("UNLOGALL"));
}

QByteArray HiPNUCCommander::logEnable(bool enable)
{
    return make(enable ? QStringLiteral("LOG ENABLE") : QStringLiteral("LOG DISABLE"));
}

QByteArray HiPNUCCommander::queryVersion()
{
    return make(QStringLiteral("LOG VERSION"));
}

QByteArray HiPNUCCommander::queryUserConfig()
{
    return make(QStringLiteral("LOG USRCONFIG"));
}

QByteArray HiPNUCCommander::queryComConfig()
{
    return make(QStringLiteral("LOG COMCONFIG"));
}

QByteArray HiPNUCCommander::setBaud(int baud)
{
    return make(QStringLiteral("SERIALCONFIG %1").arg(baud));
}

QByteArray HiPNUCCommander::saveConfig()
{
    return make(QStringLiteral("SAVECONFIG"));
}

QByteArray HiPNUCCommander::reboot()
{
    return make(QStringLiteral("REBOOT"));
}

QByteArray HiPNUCCommander::factoryReset()
{
    return make(QStringLiteral("FRESET"));
}

QByteArray HiPNUCCommander::setAttMode(int mode)
{
    return make(QStringLiteral("CONFIG ATT MODE %1").arg(mode));
}

QByteArray HiPNUCCommander::levelAttitude()
{
    return make(QStringLiteral("CONFIG ATT RST 3"));
}

QByteArray HiPNUCCommander::setYaw(int mode, double deg)
{
    return make(QStringLiteral("CONFIG YAW %1 %2")
                    .arg(mode)
                    .arg(QString::number(deg, 'f', 2)));
}

QByteArray HiPNUCCommander::setInstallMatrix(const double matrix[9])
{
    if (!matrix)
        return QByteArray();

    QStringList values;
    values.reserve(9);
    for (int i = 0; i < 9; ++i)
        values << QString::number(matrix[i], 'g', 8);

    return make(QStringLiteral("CONFIG IMU URFR ") + values.join(','));
}

QByteArray HiPNUCCommander::gyroBiasAutoCal(int seconds)
{
    return make(QStringLiteral("FCAL WB AUTO %1").arg(seconds));
}

bool HiPNUCCommander::isAck(const QString &line)
{
    return line.trimmed().compare(QStringLiteral("OK"), Qt::CaseInsensitive) == 0;
}

bool HiPNUCCommander::isError(const QString &line)
{
    return line.trimmed().compare(QStringLiteral("ERR"), Qt::CaseInsensitive) == 0;
}
