#pragma once

#include <unistd.h>

// 消除循环依赖error
template <typename E>
class iohandle_tmpl {
    int fd_;
    E *evloop_ = nullptr;

    void assign(iohandle_tmpl &other) {
        fd_ = other.fd_;
        evloop_ = other.evloop_;
        other.detach();
    }

protected:
    void set_handle(int handle) {
        fd_ = handle;
    }

public:
    static constexpr int invalid_handle = -1;
    iohandle_tmpl(): fd_(invalid_handle) {}
    iohandle_tmpl(int handle): fd_(handle) {};
    iohandle_tmpl(iohandle_tmpl &&other) {
        assign(other);
    }
    ~iohandle_tmpl() { if (valid()) close(); }
    iohandle_tmpl &operator=(iohandle_tmpl &&other) {
        if (fd_ == other.fd_) return *this;
        if (valid()) close();
        assign(other);
        return *this;
    }
    bool valid() { return fd_ != invalid_handle; }
    bool close() {
        bool ok = ::close(fd_) == 0;
        detach();
        if (ok && evloop_) evloop_->dec();
        return ok;
    }
    void detach() { fd_ = invalid_handle; }
    int native_handle() { return fd_; }
    void set_evloop(E *evloop) { evloop_ = evloop; }
    E *evloop() { return evloop_; }
};

class epoll;

using iohandle = iohandle_tmpl<epoll>;
