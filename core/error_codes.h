#ifndef JJCOM_CORE_ERROR_CODES_H
#define JJCOM_CORE_ERROR_CODES_H

namespace jjcom::core {

/// 统一错误码。按千位分段，方便从日志里一眼看出错在哪一层：
///   1xxx 通信驱动层   2xxx 配置/输入校验层   3xxx 文件层   9xxx 兜底
/// 现在多数调用点仍返回 bool + lastError 字符串，这个枚举是给后续替换成"返回错误码"预案的。
enum class ErrorCode {
    Ok = 0,                    // 成功
    DriverNotConnected = 1001, // 驱动未连接就发数据/收数据
    DriverOpenFailed = 1002,   // 打开端口或建连失败（占用、权限、地址错）
    DriverWriteFailed = 1003,  // 写失败（对端断开、缓冲区满）
    DriverDeviceGone = 1004,   // 设备被拔出（读返回错误）
    InvalidConfiguration = 2001, // 参数非法（波特率、端口号、帧长等）
    InvalidHexInput = 2002,    // HEX 文本解析失败（奇数个字符、含非十六进制字符）
    FileReadFailed = 3001,     // 固件/配置文件读失败
    FileWriteFailed = 3002,    // 导出/落盘失败
    InternalError = 9000,      // 未分类的内部错误
};

}

#endif
