#ifndef JJCOM_CORE_DATACODEC_H
#define JJCOM_CORE_DATACODEC_H

#include <QByteArray>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace jjcom::core {

/// 解析用户输入的 HEX 字符串，支持 "AA BB"、"AABBCC"、"0xAA,0x55" 等写法
inline QByteArray parseHexString(const QString &text)
{
    QByteArray out;
    const QStringList tokens = text.split(QRegularExpression(QStringLiteral("[\\s,;]+")),
                                          Qt::SkipEmptyParts);
    static const QRegularExpression hexOnly(QStringLiteral("^[0-9A-Fa-f]+$"));

    for (const QString &raw : tokens) {
        QString token = raw;
        if (token.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
            token = token.mid(2);
        if (token.isEmpty() || !hexOnly.match(token).hasMatch())
            continue;
        if (token.size() % 2 != 0)
            token.prepend(QLatin1Char('0'));
        for (int i = 0; i < token.size(); i += 2)
            out.append(static_cast<char>(token.mid(i, 2).toInt(nullptr, 16)));
    }
    return out;
}

/// 将文本或 HEX 输入转换为待发送字节；hex 模式解析失败返回空
inline QByteArray encodePayload(const QString &text, bool hexMode)
{
    return hexMode ? parseHexString(text) : text.toUtf8();
}

} // namespace jjcom::core

#endif
