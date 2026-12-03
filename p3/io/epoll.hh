#pragma once

#include "handle.hh"

#include "p3/error.hh"

#include <sys/epoll.h>

#include <cerrno>
#include <span>

namespace p3
{

class epoll: public handle
{
public:
    enum events
    {
        in = EPOLLIN,
        out = EPOLLOUT,
        error = EPOLLERR,
        hup = EPOLLHUP,
    };

    static epoll create(int flags = 0)
    {
        epoll ep;
        int fd = epoll_create1(flags);
        if (fd == -1) P3_THROW_LATEST;
        ep.set_handle(fd);
        return ep;
    }
    
    void add(handle &ih, struct epoll_event e)
    {
        P3_TRY(epoll_ctl(native_handle(), EPOLL_CTL_ADD, ih.native_handle(), &e));
    }
    
    void mod(handle &ih, struct epoll_event e)
    {
        P3_TRY(epoll_ctl(native_handle(), EPOLL_CTL_MOD, ih.native_handle(), &e));
    }
    
    void del(handle &ih)
    {
        P3_TRY(epoll_ctl(native_handle(), EPOLL_CTL_DEL, ih.native_handle(), nullptr));
    }
    
    std::span<struct epoll_event> wait(std::span<struct epoll_event> events)
    {
        while (true) {
            int nevent = epoll_wait(native_handle(), events.data(), events.size(), -1);
            if (nevent == -1) {
                if (errno == EINTR) continue;
                P3_THROW_LATEST;
            }
            return events.first(nevent);
        }
    }
};

}
