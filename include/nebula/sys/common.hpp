#pragma once

#include <string>

namespace nebula {
namespace sys {

enum class Error {
    None = 0,
    NotFound,
    PermissionDenied,
    InvalidArgument,
    NotSupported,
    IoError,
    InternalError,
};

inline const char* errorString(Error error)
{
    switch (error) {
        case Error::None: return "None";
        case Error::NotFound: return "NotFound";
        case Error::PermissionDenied: return "PermissionDenied";
        case Error::InvalidArgument: return "InvalidArgument";
        case Error::NotSupported: return "NotSupported";
        case Error::IoError: return "IoError";
        case Error::InternalError: return "InternalError";
    }
    return "Unknown";
}

struct Status {
    Error error = Error::None;
    std::string message;

    bool ok() const noexcept
    {
        return error == Error::None;
    }
};

template <typename T>
struct Result {
    Status status;
    T value{};

    bool ok() const noexcept
    {
        return status.ok();
    }
};

} // namespace sys
} // namespace nebula
