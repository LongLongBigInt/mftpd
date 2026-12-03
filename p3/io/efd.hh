#pragma once

#include "handle.hh"

#include "p3/error.hh"

#include <sys/eventfd.h>

#include <cerrno>

namespace p3
{

class efd: public handle
{
public:
    using value_type = eventfd_t;
    static constexpr value_type try_again = 0;
    static constexpr value_type unit = 1;

    static efd create(int initval = 0, int flags = 0)
    {
        efd ef;
        int fd = eventfd(initval, flags);
        if (fd == -1) P3_THROW_LATEST;
        ef.set_handle(fd);
        return ef;
    }

    value_type get()
    {
        value_type v;
        int _ = eventfd_read(native_handle(), &v);
        if (_ == -1) {
            if (errno != EAGAIN) {
                P3_THROW_LATEST;
            }
            return try_again;
        }
        return v;
    }

    void set(value_type v)
    {
        P3_TRY(eventfd_write(native_handle(), v));
    }
};

}
