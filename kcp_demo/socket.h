#pragma once

#include "endpoint.h"

#include <arpa/inet.h>
#include <netinet/in.h>

#include <format>
#include <memory>
#include <string>

class Socket {
public:
    Socket();
    ~Socket();

    auto Fd() const {
        return m_fd;
    }
    auto Peer() const {
        return m_peer;
    }
    auto PeerInfo() const {
        return std::format("{}:{}", inet_ntoa(m_peer.sin_addr), ntohs(m_peer.sin_port));
    }

    bool Init(const Endpoint& endpoint);
    bool Bind();
    bool SetOptions();
    bool Connect();

private:
    int m_fd{-1};
    Endpoint m_endpoint;
    sockaddr_in m_peer;
};

using SocketPtr = std::shared_ptr<Socket>;
