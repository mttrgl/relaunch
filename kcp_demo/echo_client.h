#pragma once

#include "endpoint.h"
#include "socket.h"

#include <atomic>
#include <mutex>
#include <thread>

class EchoClient {
public:
    EchoClient();
    ~EchoClient() = default;

    EchoClient(const EchoClient&) = delete;
    EchoClient& operator=(const EchoClient&) = delete;

    bool Init(const Endpoint& endpoint);
    void Start();
    void Stop();

private:
    void Run();

    std::once_flag m_start_once;

    Endpoint m_endpoint;
    SocketPtr m_socket;

    std::atomic<bool> m_net_running{false};
    std::jthread m_net_thread;
};