#pragma once

#include "globals.hh"

#include "p3/net/sockaddr.hh"
#include "yaml-cpp/node/node.h"
#include "yaml-cpp/yaml.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

#define FTPD_DEFAULT_HOME_PATH "/"
#define FTPD_DEFAULT_HOST ip::loopback
#define FTPD_DEFAULT_CONTROL_PORT 21
#define FTPD_DEFAULT_DATA_PORT 0
#define FTPD_DEFAULT_MAX_CONNECTIONS 4096
#define FTPD_DEFAULT_MAX_CONNECTIONS_PER_IP 0
#define FTPD_DEFAULT_IDLE_TIMEOUT 300

#define FTPD_DEFAULT_WELCOME_MESSAGE \
    "Service ready for new user."
#define FTPD_DEFAULT_BYE_MESSAGE \
    "Bye."

bool parse_ip(const char *str, in_addr_t &addr) {
    in_addr a;
    bool ok = inet_aton(str, &a) == 1;
    if (!ok) return false;
    addr = ntohl(a.s_addr);
    return true;
}

bool resolve_dir(YAML::Node node, fs::path &path) {
    if (!node) return false;
    std::error_code ec;
    auto p = fs::path(node.Scalar()).lexically_normal();
    bool ok = fs::is_directory(p, ec);
    if (!ok) {
        WARNING(
            "config: path '%s' is not a directory or not reachable",
            node.Scalar().c_str()
        );
        return false;
    }
    path = p;
    return true;
}

// 为了方便，这里直接修改 CIDR_str
bool parse_CIDR(char *CIDR_str, p3::CIDR &item) {
    auto &[addr, mask] = item;
    char *slash = strchr(CIDR_str, '/');
    if (slash) *slash = '\0';
    if (!parse_ip(CIDR_str, addr)) return false;
    int prefix = slash ? atoi(slash + 1) : 32;
    if (prefix <= 0 || prefix > 32) return false;
    mask = 32 - prefix;
    return true;
}

struct user_info {
    std::string_view name, pass;
    fs::path home;

    user_info(YAML::Node node, const fs::path &default_home): 
        name(node["name"].Scalar()),
        pass(node["pass"].Scalar()) 
    {
        if (!resolve_dir(node["home"], home)) {
            home = default_home;
        }
    }
};

struct config
{
    in_addr_t host = 
        FTPD_DEFAULT_HOST;

    in_port_t port = 
        FTPD_DEFAULT_CONTROL_PORT;

    in_addr_t pasv_ip;

    in_port_t port_mode_port =
        FTPD_DEFAULT_DATA_PORT;

    unsigned int max_connections = 
        FTPD_DEFAULT_MAX_CONNECTIONS;

    unsigned int max_connections_per_ip = 
        FTPD_DEFAULT_MAX_CONNECTIONS_PER_IP;

    unsigned int idle_timeout = 
        FTPD_DEFAULT_IDLE_TIMEOUT;

    fs::path default_home = 
        FTPD_DEFAULT_HOME_PATH;

    const char *welcome_message = 
        FTPD_DEFAULT_WELCOME_MESSAGE;

    const char *bye_message = 
        FTPD_DEFAULT_BYE_MESSAGE;

    void load(const char *path) {
        root = YAML::LoadFile(path);

        load_ip_value("host", host);
        load_value("port", port);
        load_value("welcome-message", welcome_message);
        load_value("bye-message", bye_message);
        if (!load_ip_value("pasv-ip", pasv_ip)) pasv_ip = host;
        load_value("max-connections", max_connections);
        load_value("max-connections-per-ip", max_connections_per_ip);
        load_value("idle-timeout", idle_timeout);
        load_value("default-home", default_home);
        load_allowed_ip("allowed-ip");
        load_users("user");
    }

    bool ip_allowed(in_addr_t addr) {
        return allowed_ips.empty() || 
            std::any_of(allowed_ips.begin(), allowed_ips.end(),
                        [addr](p3::CIDR rule) { return rule.test(addr); });
    }

    bool ip_acceptable(in_addr_t addr) {
        return max_connections_per_ip == 0 ||
            G::ip_connections[addr] < max_connections_per_ip;
    }

    std::optional<user_info> get_user(const char *name) {
        auto it = users.find(name);
        if (it == users.end()) return std::nullopt;
        return it->second;
    }

private:
    YAML::Node root;
    std::vector<p3::CIDR> allowed_ips;
    std::unordered_map<std::string_view, user_info> users;

    bool load_value_(const char *key, auto &dest, auto &&try_load) {
        YAML::Node n = root[key];
        if (!n) return false;
        if (try_load(n, dest)) return true;
        WARNING("config: %s: bad value '%s'", key, n.Scalar().c_str());
        return false;
    }

    // decode() 可能在返回 false 时修改，这里防止其行为
    template <typename T>
    bool load_value(const char *key, T &val) {
        return load_value_(key, val, [](YAML::Node node, T &dest) {
            T val;
            bool ok = YAML::convert<T>::decode(node, val);
            if (ok) dest = val;
            return ok;
        });
    }

    bool load_value(const char *key, const char * &dest) {
        return load_value_(key, dest, [](YAML::Node node, const char * &dest) {
            if (!node.IsScalar()) return false;
            dest = node.Scalar().c_str();
            return true;
        });
    }

    bool load_value(const char *key, fs::path &path) {
        return load_value_(key, path, resolve_dir);
    }

    bool load_ip_value(const char *key, in_addr_t &addr) {
        return load_value_(key, addr, [](YAML::Node node, in_addr_t &addr) {
            return parse_ip(node.Scalar().c_str(), addr);
        });
    }

    void load_allowed_ip(const char *key) {
        for (YAML::Node node : root[key]) {
            p3::CIDR item;
            if (parse_CIDR((char *) node.Scalar().c_str(), item)) {
                allowed_ips.push_back(item);
            } else {
                WARNING("config: %s: bad entry '%s'",
                        key, node.Scalar().c_str());
            }
        }
        if (allowed_ips.empty()) {
            INFO("config: %s: no allowed ip configured, allow all", key);
        }
    }

    void load_users(const char *key) {
        for (YAML::Node node : root[key]) {
            auto &name = node["name"].Scalar();
            if (name.empty()) {
                WARNING("config: %s: missing name, ignore", key);
                continue;
            };
            auto [_, ok] = users.emplace(name, user_info{node, default_home});
            if (!ok) {
                WARNING("config: %s: duplicate user '%s', ignore", 
                    key, name.c_str());
            }
        }
        if (users.empty()) {
            ERROR("config: %s: no user configured, abort", key);
            std::exit(EXIT_FAILURE);
        }
    }
};

namespace G {
    config cfg;
};
