#pragma once

#include <cerrno>
#include <system_error>

#define P3_THROW_SYSTEM(x) \
throw std::system_error(x, std::system_category(), __func__)

#define P3_THROW_LATEST P3_THROW_SYSTEM(errno)

#define P3_TRY(expr) \
if (expr == -1) { P3_THROW_LATEST; }

namespace p3
{

class errno_guard
{
    int errno_;
public:
    errno_guard() { errno_ = errno; errno = 0; }
    ~errno_guard() { errno = errno_; }
};

}
