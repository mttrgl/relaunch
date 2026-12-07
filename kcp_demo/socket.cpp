#include "socket.h"
#include "common.h"
#include "endpoint.h"

#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <print>

Socket::Socket() {
}

Socket::~Socket() {
    if(m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
}

bool Socket::Init(const Endpoint& endpoint) {
    m_fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if(m_fd < 0) {
        std::println("[socket] socket failed: {}", errno);
        return false;
    }

    m_endpoint = endpoint;
    return true;
}

bool Socket::Bind() {
    sockaddr_in listen_addr{};
    listen_addr.sin_family = AF_INET;
    listen_addr.sin_port = htons(m_endpoint.port);
    auto ret = ::inet_pton(AF_INET, m_endpoint.ip.c_str(), &listen_addr.sin_addr);
    if(ret <= 0) {
        std::println("[socket] inet_pton failed: {}", errno);
        return false;
    }

    ret = ::bind(m_fd, (sockaddr*)&listen_addr, sizeof(listen_addr));
    if(ret < 0) {
        std::println("[socket] bind failed: {}", errno);
        return false;
    }

    std::println("[socket] listening on {}:{}", m_endpoint.ip, m_endpoint.port);
    return true;
}

bool Socket::SetOptions() {
    int opt = 1;
    auto ret = ::setsockopt(m_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    if(ret < 0) {
        std::println("[socket] setsockopt(SO_REUSEADDR) failed: {}", errno);
        return false;
    }

    ret = ::setsockopt(m_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
    if(ret < 0 && errno != EPERM) {
        std::println("[socket] setsockopt(SO_REUSEPORT) failed: {}", errno);
    }

    constexpr int RecvBufSize = 4 * 1024 * 1024;
    constexpr int SendBufSize = 4 * 1024 * 1024;
    ret = ::setsockopt(m_fd, SOL_SOCKET, SO_RCVBUF, &RecvBufSize, sizeof(RecvBufSize));
    if(ret < 0) {
        std::println("[socket] setsockopt(SO_RCVBUF) failed: {}", errno);
        return false;
    }
    ret = ::setsockopt(m_fd, SOL_SOCKET, SO_SNDBUF, &SendBufSize, sizeof(SendBufSize));
    if(ret < 0) {
        std::println("[socket] setsockopt(SO_SNDBUF) failed: {}", errno);
        return false;
    }

    auto flags = ::fcntl(m_fd, F_GETFL, 0);
    if(flags < 0) {
        std::println("[socket] fcntl(F_GETFL) failed: {}", errno);
        return false;
    }
    ret = ::fcntl(m_fd, F_SETFL, flags | O_NONBLOCK);
    if(ret < 0) {
        std::println("[socket] fcntl(F_SETFL) failed: {}", errno);
        return false;
    }

    return true;
}

bool Socket::Connect() {
    auto ret = ::connect(m_fd, (sockaddr*)&m_peer, sizeof(m_peer));
    if(ret < 0) {
        std::println("[socket] connect failed: {}", errno);
        return false;
    }
    return true;
}