#include "echo_client.h"
#include "common.h"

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
        m_socket->Connect();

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

void EchoClient::Run() {
    auto echo_buf = std::array<char, 2048>{};
    while(true) {
        sockaddr_in peer{};
        socklen_t peer_len = sizeof(peer);
        auto ret = ::recvfrom(m_socket->Fd(), echo_buf.data(), echo_buf.size(), 0, (sockaddr*)&peer, &peer_len);
        if(ret < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                continue;
            }
            std::println("[echo_client] recvfrom failed: {}", errno);
            break;
        }
        if(ret == 0) {
            continue;
        }
        std::println("[echo_client] : {}", echo_buf.data());
    }
}