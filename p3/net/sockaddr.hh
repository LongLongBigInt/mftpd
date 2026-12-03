#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <cstring>
#include <string>

namespace p3
{

struct ip
{
    in_port_t port;
    in_addr_t addr;
    
    enum: in_addr_t
    {
        any = 0x00000000,
        loopback = 0x7f000001,
    };

    using system_type = struct sockaddr_in;

    static ip from_system(system_type s)
    {
        return {.port = ntohs(s.sin_port),
                .addr = ntohl(s.sin_addr.s_addr)};
    }

    system_type to_system() const
    {
        return {.sin_family = AF_INET,
                .sin_port = htons(port),
                .sin_addr = { htonl(addr) }};
    }

    std::string string() const
    {
        char buf[INET_ADDRSTRLEN + 6];
        in_addr_t naddr = htonl(addr);
        inet_ntop(AF_INET, &naddr, buf, INET_ADDRSTRLEN);
        size_t len1 = strlen(buf);
        int len2 = sprintf(buf + len1 , ":%u", port);
        return {buf, len1 + len2};
    }
};

struct CIDR
{
    in_addr_t base;
    int mask;

    bool test(in_addr_t addr) const
    {
        in_addr_t M = -1u << mask;
        return (addr & M) == (base & M);
    }
};

}
