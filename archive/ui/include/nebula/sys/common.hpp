#pragma once

#include <cstdint>
#include <string>

namespace nebula {
namespace sys {

enum class Error {
    None = 0,
    InvalidArgument,
    NotFound,
    AlreadyExists,
    PermissionDenied,
    IoError,
    NotSupported,
    Timeout,
    Unknown
};

struct Status {
    Error code = Error::None;
    std::string message;

    explicit operator bool() const noexcept
    {
        return code == Error::None;
    }
};

} // namespace sys
} // namespace nebula
