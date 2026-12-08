#pragma once

#include "ikcp.h"
#include "socket.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>

IUINT32 kcp_now_ms();

class SessionBase {
public:
    int m_fd{-1};
    sockaddr_in m_peer{};

    int Fd() const {
        return m_fd;
    }
    const sockaddr_in& Peer() const {
        return m_peer;
    }
};

template <typename Tag>
    requires SessionTag<Tag>
class Session : public SessionBase {
public:
    using SocketPtrType = SocketPtr<Tag>;

    explicit Session();
    ~Session();

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    static constexpr bool IsServer = IsServerTag<Tag>;
    static constexpr bool IsClient = IsClientTag<Tag>;

    auto Conv() const {
        return m_conv;
    }
    auto PeerInfo() const -> std::string {
        char ip_str[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &m_peer.sin_addr, ip_str, sizeof(ip_str));
        return std::format("{}:{}", ip_str, ntohs(m_peer.sin_port));
    }
    auto Timeout(IUINT32 now_ms) const {
        return (now_ms - m_last_recv_ms) > SessionTimeoutMs;
    }

    bool Init(SocketPtrType sock, IUINT32 conv, sockaddr_in peer = sockaddr_in{});
    void Update(IUINT32 now_ms);

    int Input(const char* data, size_t len);
    int Send(const char* data, size_t len);
    int Recv(char* buf, size_t buf_size);

private:
    SocketPtrType m_socket;

    IUINT32 m_last_recv_ms{0};
    IUINT32 m_conv{0};
    ikcpcb* m_kcp{nullptr};
};

using ServerSession = Session<ServerTag>;
using ClientSession = Session<ClientTag>;
using ServerSessionPtr = std::shared_ptr<ServerSession>;
using ClientSessionPtr = std::shared_ptr<ClientSession>;