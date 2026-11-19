#include "HiPNUCLink.h"

#include <cstring>

namespace {

/* 帧头 5A A5(2) + 数据域长度(2) + CRC16(2)，其后紧跟数据包 tag */
const int kHeaderSize = 6;

} // namespace

HiPNUCLink::HiPNUCLink(QObject *parent)
    : QObject(parent),
      m_frameCount(0)
{
    std::memset(&m_raw, 0, sizeof(m_raw));
}

void HiPNUCLink::reset()
{
    std::memset(&m_raw, 0, sizeof(m_raw));
    m_frameCount = 0;
}

quint8 HiPNUCLink::currentTag() const
{
    return m_raw.buf[kHeaderSize];
}

int HiPNUCLink::feed(const QByteArray &bytes)
{
    int frames = 0;

    for (int i = 0; i < bytes.size(); ++i) {
        const int ret = hipnuc_input(&m_raw, static_cast<uint8_t>(bytes.at(i)) & 0xFF);
        if (ret <= 0) {
            if (ret < 0)
                emit parseError();
            continue;
        }

        ++frames;
        ++m_frameCount;

        switch (currentTag()) {
        case 0x91:
            emit hi91Ready(m_raw.hi91);
            break;
        case 0x92:
            emit hi92Ready(m_raw.hi92);
            break;
        case 0x81:
            emit hi81Ready(m_raw.hi81);
            break;
        case 0x83:
            emit hi83Ready(m_raw.hi83);
            break;
        default:
            break;
        }
    }

    return frames;
}
