#pragma once

#include <unistd.h>

namespace p3
{

class handle
{
public:
    using native_t = int;
    static constexpr native_t invalid_handle = -1;
    
    handle(): fd_(invalid_handle) {}
    handle(native_t handle): fd_(handle) {};
    handle(handle &&other) { assign(other); }
    ~handle() { if (valid()) close(); }
    handle &operator=(handle &&other) {
        if (fd_ == other.fd_) return *this;
        if (valid()) close();
        assign(other);
        return *this;
    }
    bool valid() { return fd_ != invalid_handle; }
    void detach() { fd_ = invalid_handle; }
    bool close() {
        bool ok = ::close(fd_) == 0;
        detach();
        return ok;
    }
    native_t native_handle() { return fd_; }

protected:
    void set_handle(native_t handle) { fd_ = handle; }

private:
    native_t fd_;

    void assign(handle &other) {
        fd_ = other.fd_;
        other.detach();
    }
};

}
