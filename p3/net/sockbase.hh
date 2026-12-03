#pragma once

#include "p3/error.hh"
#include "p3/io/handle.hh"
#include "p3/util.hh"

#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <span>
#include <tuple>

namespace p3
{

class sock_base: public handle
{
protected:
    static constexpr int conn_errors[] =
    { 
        EINPROGRESS,
        ENETUNREACH,
        EINTR,
        ECONNREFUSED,
        ETIMEDOUT 
    };

    static constexpr int rw_errors[] =
    {
        EAGAIN,
        EWOULDBLOCK,
        ECONNRESET,
        ETIMEDOUT,
        EINTR,
        EPIPE
    };

    void bind(auto addr)
    {
        auto res = addr.to_system();
        P3_TRY(::bind(native_handle(), (struct sockaddr *)&res, sizeof res));
    }

    void listen(int backlog)
    {
        P3_TRY(::listen(native_handle(), backlog));
    }

    template <typename Addr> 
    std::tuple<int, Addr> accept(int flags)
    {
        typename Addr::system_type addr;
        socklen_t sz = sizeof addr;
        int fd = ::accept4(native_handle(), (struct sockaddr *)&addr, &sz, flags);
        if (fd == -1) P3_THROW_LATEST;
        return {fd, Addr::from_system(addr)};
    }

    bool connect_nothrow(auto addr)
    {
        auto res = addr.to_system();
        int _ = ::connect(native_handle(), (struct sockaddr *)&res, sizeof res);
        if (_ == 0) return true;
        if (utils::in(errno, conn_errors)) return false;
        P3_THROW_LATEST;
    }

    void connect(auto addr)
    {
        if (!connect_nothrow(addr)) P3_THROW_LATEST;
    }

    ssize_t recv_nothrow(std::span<char> buf, int flags = 0)
    {
        // 虽然是nothrow语义，这里只对容忍的错误放行；下同
        ssize_t n = ::recv(native_handle(), buf.data(), buf.size_bytes(), flags);
        if (n == -1 && !utils::in(errno, rw_errors)) {
            P3_THROW_LATEST;
        }
        return n;
    }

    ssize_t send_nothrow(std::span<const char> buf, int flags = 0)
    {
        ssize_t n = ::send(native_handle(), buf.data(), buf.size_bytes(), flags);
        if (n == -1 && !utils::in(errno, rw_errors)) {
            P3_THROW_LATEST;
        }
        return n;
    }

    size_t recv(std::span<char> buf, int flags = 0)
    {
        ssize_t n = recv_nothrow(buf, flags);
        if (n < 0) P3_THROW_LATEST;
        return n;
    }

    size_t send(std::span<const char> buf, int flags = 0)
    {
        ssize_t n = send_nothrow(buf, flags);
        if (n < 0) P3_THROW_LATEST;
        return n;
    }

    // 返回剩余待写入的字节数；0代表完全成功，出错返回非零值
    size_t send_exact(std::span<const char> buf, int flags = 0)
    {
        while (!buf.empty()) {
            ssize_t n = send_nothrow(buf, flags);
            if (n < 0) break;
            buf = buf.subspan(n);
        }
        return buf.size_bytes();
    }

    template <typename T>
    T get_option(int level, int name)
    {
        T t;
        socklen_t s = sizeof t;
        P3_TRY(getsockopt(native_handle(), level, name, &t, &s));
        return t;
    }

    void set_option(int level, int name, auto value)
    {
        P3_TRY(setsockopt(native_handle(), level, name, &value, sizeof value));
    }

    template <typename Addr>
    Addr addr()
    {
        typename Addr::system_type addr;
        socklen_t sz = sizeof addr;
        P3_TRY(getsockname(native_handle(), (struct sockaddr *) &addr, &sz));
        return Addr::from_system(addr);
    }

    template <typename Addr>
    Addr peer_addr()
    {
        typename Addr::system_type addr;
        socklen_t sz = sizeof addr;
        P3_TRY(getpeername(native_handle(), (struct sockaddr *) &addr, &sz));
        return Addr::from_system(addr);
    }

    bool shutdown(int how)
    {
        int _ = ::shutdown(native_handle(), how);
        if (_ == 0) return true;
        // 例如收到了RST
        else if (errno == ENOTCONN) return false;
        P3_THROW_LATEST;
    }

public:
    static sock_base create(int domain, int type, int proto = 0)
    {
        sock_base s;
        int fd = socket(domain, type, proto);
        if (fd == -1) P3_THROW_LATEST;
        s.set_handle(fd);
        return s;
    }

    error_t get_error()
    {
        return get_option<int>(SOL_SOCKET, SO_ERROR);
    }
};

enum proto_variant
{
    tcp,
    tcp_bound,
    tcp_listening,
    tcp_connected,
};

template <proto_variant P, typename Addr>
class sock;

}
