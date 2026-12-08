#include "echo_server.h"
#include "common.h"
#include "ikcp.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/poll.h>
#include <sys/socket.h>

#include <cerrno>
#include <print>
#include <vector>

PeerKey make_peer_key(const sockaddr_in& peer) {
    uint32_t ip = ntohl(peer.sin_addr.s_addr);
    uint16_t port = ntohs(peer.sin_port);
    return (static_cast<uint64_t>(ip) << 16) | port;
}

EchoServer::EchoServer(const Endpoint& endpoint)
    : m_endpoint(endpoint) {
}

EchoServer::~EchoServer() {
}

bool EchoServer::Init() {
    m_socket = std::make_shared<Socket>();
    if(!m_socket->Init(m_endpoint)) {
        return false;
    }
    if(!m_socket->SetOptions()) {
        return false;
    }
    if(!m_socket->Bind()) {
        return false;
    }
    return true;
}

auto EchoServer::Start() -> void {
    std::println("server started: {}", static_cast<std::string>(m_endpoint));

    std::call_once(m_start_once, [this]() {
        m_echo_running.store(true);
        m_echo_thread = std::jthread([this]() {
            EchoLoop();
        });

        m_net_running.store(true);
        m_net_thread = std::jthread([this]() {
            NetLoop();
        });
    });
}

auto EchoServer::Stop() -> void {
    m_net_running.store(false, std::memory_order_relaxed);
    if(m_net_thread.joinable()) {
        m_net_thread.join();
    }

    m_echo_running.store(false, std::memory_order_relaxed);
    if(m_echo_thread.joinable()) {
        m_echo_thread.join();
    }
}

bool EchoServer::PushEcho(EchoMessagePtr msg) {
    std::lock_guard lock(m_recv_queue_lock);
    m_recv_queue.push(std::move(msg));
    m_recv_queue_cv.notify_one();
    return true;
}

auto EchoServer::EchoLoop() -> void {
    std::println("[echo_server] echoing...");
    while(m_echo_running.load(std::memory_order_relaxed)) {
        std::unique_lock lock(m_recv_queue_lock);
        m_recv_queue_cv.wait(lock, [this]() {
            return !m_recv_queue.empty() || !m_echo_running.load(std::memory_order_relaxed);
        });

        if(!m_echo_running.load(std::memory_order_relaxed)) {
            break;
        }

        std::vector<EchoMessagePtr> batch;
        while(!m_recv_queue.empty()) {
            batch.push_back(std::move(m_recv_queue.front()));
            m_recv_queue.pop();
        }
        lock.unlock();

        for(auto& msg : batch) {
            std::println("[echo_server] receive echo: {}", msg->data);
            auto session = GetSession(msg->session_id);
            if(session == nullptr) {
                continue;
            }
            session->Send(msg->data.c_str(), static_cast<int>(msg->data.size()));
        }
    }
}

void EchoServer::NetLoop() {
    auto raw_buf = std::array<char, RecvBufSize>{};
    auto recv_buf = std::array<char, RecvBufSize>{};
    auto pfd = pollfd{m_socket->Fd(), POLLIN, 0};

    while(m_net_running.load(std::memory_order_relaxed)) {
        auto ret = ::poll(&pfd, 1, PollTimeoutMs);
        if(ret < 0) {
            if(errno == EINTR) {
                continue;
            }
            std::println("[echo_server] poll failed: {}", errno);
            break;
        }

        auto current_ms = kcp_now_ms();
        if(pfd.revents & POLLIN) {
            while(true) {
                sockaddr_in peer{};
                socklen_t peer_len = sizeof(peer);
                auto n = ::recvfrom(m_socket->Fd(), raw_buf.data(), raw_buf.size(), 0, (sockaddr*)&peer, &peer_len);
                if(n < 0) {
                    if(errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                        break;
                    }
                    std::println("[echo_server] recvfrom failed: {}", errno);
                    break;
                }
                if(n == 0) {
                    continue;
                }

                auto conv = ikcp_getconv(static_cast<void*>(raw_buf.data()));
                auto session = GetSession(conv);
                if(session == nullptr) {
                    session = CreateSession(conv, peer);
                }
                if(session != nullptr) {
                    session->Input(raw_buf.data(), static_cast<size_t>(n));

                    while(true) {
                        auto recv_n = session->Recv(recv_buf.data(), recv_buf.size());
                        if(recv_n <= 0) {
                            break;
                        }
                        auto msg = std::make_unique<EchoMessage<IUINT32>>();
                        msg->session_id = conv;
                        msg->data.assign(recv_buf.data(), static_cast<size_t>(recv_n));
                        PushEcho(std::move(msg));
                    }
                }
            }
        }

        UpdateSessions(current_ms);
        CleanupTimeout(current_ms);
    }
}

auto EchoServer::CreateSession(IUINT32 conv, const sockaddr_in& peer) -> ServerSessionPtr {
    auto key = make_peer_key(peer);
    {
        std::lock_guard lock(m_peer_conv_lock);
        auto it = m_peer_conv_map.find(key);
        if(it != m_peer_conv_map.end()) {
            return nullptr;
        }
        m_peer_conv_map.emplace(key, conv);
    }

    auto session = std::make_shared<ServerSession>();
    if(!session->Init(m_socket, conv, peer)) {
        {
            std::lock_guard lock(m_peer_conv_lock);
            m_peer_conv_map.erase(key);
        }
        return nullptr;
    }

    {
        std::unique_lock lock(m_sessions_lock);
        m_sessions.emplace(conv, session);
    }
    return session;
}

auto EchoServer::GetSession(IUINT32 conv) -> ServerSessionPtr {
    std::shared_lock lock(m_sessions_lock);
    auto it = m_sessions.find(conv);
    if(it != m_sessions.end()) {
        return it->second;
    }
    return nullptr;
}

auto EchoServer::UpdateSessions(IUINT32 now_ms) -> void {
    std::shared_lock lock(m_sessions_lock);
    for(auto&& [_, session] : m_sessions) {
        session->Update(now_ms);
    }
}

auto EchoServer::CleanupTimeout(IUINT32 now_ms) -> void {
    std::vector<std::pair<IUINT32, PeerKey>> removed;
    {
        std::unique_lock lock(m_sessions_lock);
        std::erase_if(m_sessions, [&](const auto& kv) {
            if(!kv.second->Timeout(now_ms)) {
                return false;
            }

            auto peer = kv.second->Peer();
            removed.emplace_back(kv.first, make_peer_key(peer));
            std::println("[echo_server] session {} timeout, removed. total: {}", kv.first, m_sessions.size() - 1);
            return true;
        });
    }

    if(!removed.empty()) {
        std::lock_guard lock(m_peer_conv_lock);
        for(auto& [conv, key] : removed) {
            m_peer_conv_map.erase(key);
        }
    }
}