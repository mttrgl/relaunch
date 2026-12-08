#include "echo_client.h"
#include "common.h"

#include <sys/poll.h>
#include <sys/socket.h>

#include <cerrno>
#include <print>

EchoClient::EchoClient() {
}

bool EchoClient::Init(const Endpoint& endpoint) {
    m_socket = std::make_unique<Socket>();
    if(!m_socket->Init(endpoint)) {
        return false;
    }
    if(!m_socket->SetOptions()) {
        return false;
    }

    m_endpoint = endpoint;
    return true;
}

void EchoClient::Start() {
    std::call_once(m_start_once, [this]() {
        auto peer = m_endpoint.SockaddrIn();
        m_session = std::make_shared<ClientSession>();
        if(!m_session->Init(std::move(m_socket), m_conv, peer)) {
            std::println("[echo_client] session init failed");
            return;
        }

        m_net_running.store(true);
        m_net_thread = std::jthread([this]() {
            Run();
        });
    });
}

void EchoClient::Stop() {
    m_net_running.store(false, std::memory_order_relaxed);
    if(m_net_thread.joinable()) {
        m_net_thread.join();
    }
}

bool EchoClient::Send(const char* data, size_t len) {
    if(!m_session) {
        return false;
    }
    m_session->Send(data, static_cast<int>(len));
    m_session->Update(kcp_now_ms());
    return true;
}

void EchoClient::Run() {
    auto raw_buf = std::array<char, 2048>{};
    auto recv_buf = std::array<char, 2048>{};
    auto pfd = pollfd{m_session->Fd(), POLLIN, 0};

    int tick = 0;
    while(m_net_running.load(std::memory_order_relaxed)) {
        auto ret = ::poll(&pfd, 1, PollTimeoutMs);
        if(ret < 0) {
            if(errno == EINTR) {
                continue;
            }
            std::println("[echo_client] poll failed: {}", errno);
            break;
        }

        auto current_ms = kcp_now_ms();

        if(pfd.revents & POLLIN) {
            while(true) {
                sockaddr_in peer{};
                socklen_t peer_len = sizeof(peer);
                auto n = ::recvfrom(m_session->Fd(), raw_buf.data(), raw_buf.size(), 0, (sockaddr*)&peer, &peer_len);
                if(n < 0) {
                    if(errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                        break;
                    }
                    std::println("[echo_client] recvfrom failed: {}", errno);
                    break;
                }
                if(n == 0) {
                    continue;
                }

                m_session->Input(raw_buf.data(), static_cast<size_t>(n));

                while(true) {
                    auto recv_n = m_session->Recv(recv_buf.data(), recv_buf.size());
                    if(recv_n <= 0) {
                        break;
                    }
                    std::println("[echo_client] recv: {}",
                                 std::string_view(recv_buf.data(), static_cast<size_t>(recv_n)));
                }
            }
        }

        if(++tick % 100 == 0) {
            std::string msg = std::format("hello from client, tick={}", tick);
            m_session->Send(msg.c_str(), static_cast<int>(msg.size()));
        }

        m_session->Update(current_ms);
    }
}