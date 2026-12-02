#ifndef JJCOM_CORE_DATACODEC_H
#define JJCOM_CORE_DATACODEC_H

#include <QByteArray>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace jjcom::core {

/// 解析用户输入的 HEX 字符串，支持 "AA BB"、"AABBCC"、"0xAA,0x55" 等写法
/// 注意容错策略：非法片段被"跳过"而不是整体报错 —— 所以 "AA ZZ BB" 会得到 0xAA 0xBB，
/// 界面不会提示哪个片段有问题。要严格校验的话得用返回 bool + 错误信息的形式。
inline QByteArray parseHexString(const QString &text)
{
    QByteArray out;
    // 用空格/逗号/分号做分隔符，多种写法都能吃
    const QStringList tokens = text.split(QRegularExpression(QStringLiteral("[\\s,;]+")),
                                          Qt::SkipEmptyParts);
    static const QRegularExpression hexOnly(QStringLiteral("^[0-9A-Fa-f]+$"));
    // static：这个正则只编译一次，避免每帧调用都重新构造

    for (const QString &raw : tokens) {
        QString token = raw;
        if (token.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
            token = token.mid(2);                    // 去掉 0x 前缀
        if (token.isEmpty() || !hexOnly.match(token).hasMatch())
            continue;                                // 非法片段直接丢
        if (token.size() % 2 != 0)
            token.prepend(QLatin1Char('0'));         // 奇数位补 0：单写 "A" 当成 0x0A
        for (int i = 0; i < token.size(); i += 2)
            out.append(static_cast<char>(token.mid(i, 2).toInt(nullptr, 16)));
            // 每 2 个十六进制字符 -> 1 字节
    }
    return out;
}

/// 将文本或 HEX 输入转换为待发送字节；hex 模式解析失败返回空
/// hexMode 为 false 时按 UTF-8 编码（所以中文也能直接发）
inline QByteArray encodePayload(const QString &text, bool hexMode)
{
    return hexMode ? parseHexString(text) : text.toUtf8();
}

} // namespace jjcom::core

#endif
