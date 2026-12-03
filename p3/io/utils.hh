#pragma once

#include "handle.hh"

#include "p3/error.hh"

#include <fcntl.h>
#include <sys/stat.h>

namespace p3
{

inline int get_file_flags(handle &h)
{
    int flags = fcntl(h.native_handle(), F_GETFL);
    if (flags == -1) P3_THROW_LATEST;
    return flags;
}

inline void set_file_flags(handle &h, int flags)
{
    P3_TRY(fcntl(h.native_handle(), F_SETFL, flags));
}

inline void set_block(handle &h)
{
    int flags = get_file_flags(h);
    if (flags & O_NONBLOCK) {
        set_file_flags(h, flags & ~O_NONBLOCK);
    }
}

inline void set_nonblock(handle &h)
{
    int flags = get_file_flags(h);
    if (!(flags & O_NONBLOCK)) {
        set_file_flags(h, flags | O_NONBLOCK);
    }
}

}
