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
    using event = struct epoll_event;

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
    
    void add(handle &h, event e) { ctl(EPOLL_CTL_ADD, h, &e); }
    void mod(handle &h, event e) { ctl(EPOLL_CTL_MOD, h, &e); }    
    void del(handle &h) { ctl(EPOLL_CTL_DEL, h, nullptr); }
    
    std::span<event> wait(std::span<event> events)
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

private:
    void ctl(int op, handle &h, event *e)
    {
        P3_TRY(epoll_ctl(native_handle(), op, h.native_handle(), e));
    }
};

}
