#pragma once

#include "endpoint.h"
#include "ikcp.h"
#include "message.h"
#include "socket.h"

constexpr auto SessionTimeoutMs = 30 * 1000;

class Session {
public:
    explicit Session();
    ~Session();

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    auto Conv() const {
        return m_conv;
    }
    auto Fd() const {
        return m_socket->Fd();
    }
    auto Peer() const {
        return m_socket->Peer();
    }
    auto PeerInfo() const {
        return m_socket->PeerInfo();
    }
    auto Timeout(IUINT32 now_ms) const {
        return (now_ms - m_last_recv_ms) > SessionTimeoutMs;
    }

    bool Init(SocketPtr sock, IUINT32 conv = 0);
    void Update(IUINT32 now_ms);

    int Input(const char* data, size_t len);
    int Send(const char* data, size_t len);
    int Recv(char* buf, size_t buf_size);

private:
    SocketPtr m_socket;

    IUINT32 m_last_recv_ms{0};
    IUINT32 m_conv{0};
    ikcpcb* m_kcp{nullptr};
};

using SessionPtr = std::shared_ptr<Session>;