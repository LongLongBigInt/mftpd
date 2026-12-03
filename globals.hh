#pragma once

#include "p3/io/efd.hh"
#include "p3/io/epoll.hh"
#include "p3/net/sockaddr.hh"
#include "p3/net/tcpsock.hh"

#include <cstdio>
#include <filesystem>
#include <unordered_map>

#define FTPD_ENABLE_LOG

#define FTPD_MAX_MSG_LEN 4096
#define FTPD_MAX_RES_LEN 4096
#define FTPD_BACKLOG 100
#define FTPD_DEFAULT_CONFIG_PATH "/etc/ftpd/config.yaml"

#ifdef FTPD_ENABLE_LOG
    #define DEBUG(FMT, ...) printf("[DEBUG] " FMT "\n", __VA_ARGS__)
    #define INFO(FMT, ...) printf("[INFO] " FMT "\n", __VA_ARGS__)
    #define WARNING(FMT, ...) printf("[WARNING] " FMT "\n", __VA_ARGS__)
    #define ERROR(FMT, ...) printf("[ERROR] " FMT "\n", __VA_ARGS__)
#else
    #define DEBUG(...)
    #define INFO(...)
    #define WARNING(...)
    #define ERROR(...)
#endif

namespace fs = std::filesystem;
using namespace p3;

namespace G
{
    epoll ep;
    std::unordered_map<void *, uint32_t> skips;
    sock<tcp_listening, ip> ctl;
    bool listening = true;
    int connections;
    std::unordered_map<in_addr_t, int> ip_connections;
}
