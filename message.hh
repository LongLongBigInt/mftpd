#pragma once

#include "globals.hh"

#include "p3/net/sockaddr.hh"
#include "p3/net/tcpsock.hh"

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>

#define FTPD_CODE(codename, codevalue, msgfmt) \
struct codename { \
    static constexpr int value = codevalue; \
    static constexpr const char *message = msgfmt; \
};

namespace ftpd_code {
    // 错误或不支持的命令
    FTPD_CODE(unrecognized_cmd, 500,
        "Syntax error, command %s unrecognized.")
    // 消息过长（超过FTPD_MAX_MESSAGE）
    FTPD_CODE(message_too_long, 500,
        "Syntax error, command too long.")
    // 消息为空
    FTPD_CODE(empty_cmd, 500,
        "Syntax error, command is empty.")

    // 命令参数错误
    FTPD_CODE(invalid_argument, 501,
        "Syntax error in parameters or arguments.")
    // 不合理的命令序列
    FTPD_CODE(bad_cmd_sequence, 503,
        "Bad sequence of commands.")

    // 一般命令成功
    FTPD_CODE(common_ok, 200,
        "Command %s OK.")
    // 文件操作命令成功
    FTPD_CODE(action_ok, 250,
        "Requested file action OK, completed.")
    // 操作的对象不是普通文件
    FTPD_CODE(target_not_file, 550,
        "The requested path is not a file.")
    // 操作的对象不是目录
    FTPD_CODE(target_not_dir, 550,
        "The requested path is not a directory.")
    // 操作的对象已经存在
    FTPD_CODE(target_exist, 550,
        "Path or file already exists")
    // 操作失败，服务器错误
    FTPD_CODE(action_error, 550,
        "File action fail: %s.")

    // 文件忙
    FTPD_CODE(busy, 450,
        "Requested file action not taken.")
    // 权限不够
    FTPD_CODE(not_allowed, 550,
        "Accessing the path is not allowed.")
    // 操作需要认证
    FTPD_CODE(require_auth, 530,
        "Not logged in.")
    // 服务暂时不可用（ip会话数达到限制）
    FTPD_CODE(service_not_available, 421,
        "Service not available, closing control connection.")

    // 数据连接正常建立，before_transfer -> in_transfer
    FTPD_CODE(transfer_open, 150,
        "Opening data connection for %s.")
    // 数据连接建立时被 QUIT/REIN 打断，before_transfer -> idle
    FTPD_CODE(open_transfer_interrupted, 425,
        "Can't open data connection.")
    // 数据连接未建立，因为没设置传输模式
    FTPD_CODE(mode_not_set, 425,
        "Can't open data connection; send PASV/PORT first.")
    // 数据连接建立时被 ABOR 打断，before_transfer -> idle
    FTPD_CODE(ABOR_before_transfer, 226,
        "Transfer aborted.")
    // 数据连接建立时出错（例如连接问题），before_transfer -> idle
    FTPD_CODE(open_transfer_error, 425,
        "Can't open data connection: %s.")
    // 数据连接正常结束，in_transfer -> idle
    FTPD_CODE(transfer_complete, 226,
        "Transfer complete.")
    // 数据连接进行中被 ABOR 中断，in_transfer -> idle
    FTPD_CODE(ABOR_in_transfer, 426,
        "Connection closed; transfer aborted by user.")
    // 数据连接进行中出现网络问题，in_transfer -> idle
    FTPD_CODE(transfer_network_error, 426,
        "Connection closed; transfer aborted.")
    // 数据连接进行中服务器本地错误，in_transfer -> idle
    FTPD_CODE(transfer_local_error, 451,
        "Requested action aborted; local error in processing.")
        
    // 新连接/用户切换
    FTPD_CODE(welcome, 220,
        "%s")
    // 用户登录成功 need_pass -> auth
    FTPD_CODE(logged_in, 230,
        "User logged in.")
    // 用户登出 auth -> before_auth
    FTPD_CODE(bye, 221,
        "%s")
    // 需要密码 before_auth -> need_pass
    FTPD_CODE(require_pass, 331,
        "Password required for %s.")
    // 认证失败 need_pass -> before_auth
    FTPD_CODE(auth_fail, 530,
        "Authentication failed.")
    // 发出USER但已登录
    FTPD_CODE(already_logged_in, 501,
        "Not supported. Send REIN + USER for relogin")

    // 特殊命令响应
    FTPD_CODE(PASV, 227,
        "Entering Passive Mode (%hhu,%hhu,%hhu,%hhu,%hhu,%hhu).")
    FTPD_CODE(PWD, 257,
        "\"%s\" is the current directory.")
    FTPD_CODE(MKD, 257,
        "\"%s\" directory created.")
}

template <typename code>
void respond(sock<tcp_connected, ip> &stream, auto... args) {
    char buf[FTPD_MAX_RES_LEN];
    size_t off = 0;
    off += sprintf(buf + off, "%d ", code::value);
    int len = snprintf(buf + off, sizeof(buf)-off-2, code::message, args...);
    off = std::min(off + len, sizeof(buf) - 2);
    buf[off++] = '\r';
    buf[off++] = '\n';
    size_t left = stream.send_exact({buf, off});
    if (left) {
        // FTP协议规定客户端必须在收到上一条消息后才发送新消息
        // 因此合法的连接在响应时缓冲区为空，不会阻塞
        // 这里我们对轻微的违规（如一些USER+PASS串行化的客户端）不予追究
        // 但如果发送缓冲区已经大到装不下了，将要阻塞，这里直接shutdown()
        // 这将发送RST，并且触发epoll::error，留给epoll::in分支做
        if (errno == EAGAIN) {
            stream.shutdown(SHUT_RDWR);
        }
        // 其他错误，这里我们不处理，同样留给epoll::in的分支去做
        return;
    } 
}
