#pragma once

#include "endpoint.h"
#include "ikcp.h"
#include "message.h"
#include "session.h"
#include "socket.h"

#include <atomic>
#include <condition_variable>
#include <flat_map>
#include <memory>
#include <mutex>
#include <queue>
#include <shared_mutex>
#include <thread>

using PeerKey = uint64_t;
using EchoMessagePtr = std::unique_ptr<EchoMessage<IUINT32>>;
using ServerSocketPtr = SocketPtr<ServerTag>;

class EchoServer {
public:
    explicit EchoServer(const Endpoint& endpoint);
    ~EchoServer();

    EchoServer(const EchoServer&) = delete;
    EchoServer& operator=(const EchoServer&) = delete;

    bool Init();
    void Start();
    void Stop();

    bool PushEcho(EchoMessagePtr msg);

private:
    void EchoLoop();
    void NetLoop();

    auto CreateSession(IUINT32 conv, const sockaddr_in& peer) -> ServerSessionPtr;
    auto GetSession(IUINT32 conv) -> ServerSessionPtr;

    void UpdateSessions(IUINT32 now_ms);
    void CleanupTimeout(IUINT32 now_ms);

private:
    using ECHO_QUEUE = std::queue<EchoMessagePtr>;
    using SESSION_MAP = std::flat_map<IUINT32, ServerSessionPtr>;
    using PEER_CONV_MAP = std::flat_map<PeerKey, IUINT32>;

    static constexpr size_t RecvBufSize = 2048;

    std::once_flag m_start_once;

    Endpoint m_endpoint;
    ServerSocketPtr m_socket;

    std::shared_mutex m_sessions_lock;
    SESSION_MAP m_sessions;

    std::mutex m_peer_conv_lock;
    PEER_CONV_MAP m_peer_conv_map;

    std::mutex m_recv_queue_lock;
    std::condition_variable m_recv_queue_cv;
    ECHO_QUEUE m_recv_queue;

    std::atomic<bool> m_echo_running{false};
    std::jthread m_echo_thread;

    std::atomic<bool> m_net_running{false};
    std::jthread m_net_thread;
};