#pragma once

#include "endpoint.h"
#include "ikcp.h"
#include "session.h"
#include "socket.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

using ClientSocketPtr = SocketPtr<ClientTag>;

class EchoClient {
public:
    EchoClient();
    ~EchoClient() = default;

    EchoClient(const EchoClient&) = delete;
    EchoClient& operator=(const EchoClient&) = delete;

    bool Init(const Endpoint& endpoint);
    void Start();
    void Stop();

    bool Send(const char* data, size_t len);

private:
    void Run();

    std::once_flag m_start_once;

    Endpoint m_endpoint;
    ClientSocketPtr m_socket;
    ClientSessionPtr m_session;

    IUINT32 m_conv{0};

    std::atomic<bool> m_net_running{false};
    std::jthread m_net_thread;
};