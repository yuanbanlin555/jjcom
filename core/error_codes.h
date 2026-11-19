#ifndef JJCOM_CORE_ERROR_CODES_H
#define JJCOM_CORE_ERROR_CODES_H

namespace jjcom::core {

enum class ErrorCode {
    Ok = 0,
    DriverNotConnected = 1001,
    DriverOpenFailed = 1002,
    DriverWriteFailed = 1003,
    DriverDeviceGone = 1004,
    InvalidConfiguration = 2001,
    InvalidHexInput = 2002,
    FileReadFailed = 3001,
    FileWriteFailed = 3002,
    InternalError = 9000,
};

}

#endif
