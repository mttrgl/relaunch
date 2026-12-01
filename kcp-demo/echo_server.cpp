#include "echo_server.h"
#include "common.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <print>

auto make_peer_key(const sockaddr_in& peer) -> EchoServer::PeerKey {
  uint32_t ip = ntohl(peer.sin_addr.s_addr);
  uint16_t port = ntohs(peer.sin_port);
  return (static_cast<uint64_t>(ip) << 16) | port;
}

EchoServer::EchoServer(const Endpoint& endpoint) : m_Endpoint(endpoint) {}

EchoServer::~EchoServer() {
  if (m_Fd >= 0) {
    ::close(m_Fd);
  }
}

auto EchoServer::Init() -> bool {
  m_Fd = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (m_Fd < 0) {
    std::println("[echo_server] socket failed: {}", errno);
    return false;
  }

  int opt = 1;
  auto ret = ::setsockopt(m_Fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  if (ret < 0) {
    std::println("[echo_server] setsockopt(SO_REUSEADDR) failed: {}", errno);
    return false;
  }

  ret = ::setsockopt(m_Fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
  if (ret < 0 && errno != EPERM) {
    std::println("[echo_server] setsockopt(SO_REUSEPORT) failed: {}", errno);
  }

  constexpr int RecvBufSize = 4 * 1024 * 1024;
  constexpr int SendBufSize = 4 * 1024 * 1024;
  ret = ::setsockopt(m_Fd, SOL_SOCKET, SO_RCVBUF, &RecvBufSize, sizeof(RecvBufSize));
  if (ret < 0) {
    std::println("[echo_server] setsockopt(SO_RCVBUF) failed: {}", errno);
    return false;
  }
  ret = ::setsockopt(m_Fd, SOL_SOCKET, SO_SNDBUF, &SendBufSize, sizeof(SendBufSize));
  if (ret < 0) {
    std::println("[echo_server] setsockopt(SO_SNDBUF) failed: {}", errno);
    return false;
  }

  sockaddr_in listenAddr{};
  listenAddr.sin_family = AF_INET;
  listenAddr.sin_port = htons(m_Endpoint.port);
  ret = ::inet_pton(AF_INET, m_Endpoint.ip.c_str(), &listenAddr.sin_addr);
  if (ret <= 0) {
    std::println("[echo_server] inet_pton failed: {}", errno);
    return false;
  }

  ret = ::bind(m_Fd, (sockaddr*)&listenAddr, sizeof(listenAddr));
  if (ret < 0) {
    std::println("[echo_server] bind failed: {}", errno);
    return false;
  }

  auto flags = ::fcntl(m_Fd, F_GETFL, 0);
  if (flags < 0) {
    std::println("[echo_server] fcntl(F_GETFL) failed: {}", errno);
    return false;
  }
  ret = ::fcntl(m_Fd, F_SETFL, flags | O_NONBLOCK);
  if (ret < 0) {
    std::println("[echo_server] fcntl(F_SETFL) failed: {}", errno);
    return false;
  }

  std::println("[echo_server] listening on {}:{}", m_Endpoint.ip, m_Endpoint.port);
  return true;
}

auto EchoServer::Start() -> bool {
  if (!m_Running.test_and_set()) {
    return false;
  }

  m_NetThread = std::jthread([this]() {
    std::println("[echo_server] network thread started");
    Loop();
  });
  return true;
}

auto EchoServer::Stop() -> void {
  m_Running.clear();
  if (m_NetThread.joinable()) {
    m_NetThread.join();
  }
}

auto EchoServer::Echo() -> void {
  std::println("[echo_server] echoing...");
  while (m_Running.test()) {
    auto now = kcp_now_ms();
    UpdateSessions(now);
    CleanupTimeout(now);
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

auto EchoServer::Loop() -> void {
  constexpr int PollTimeoutMs = 10;

  char echoBuf[2048];
  pollfd pfd{m_Fd, POLLIN, 0};

  while (m_Running.test()) {
    auto ret = ::poll(&pfd, 1, PollTimeoutMs);
    if (ret < 0) {
      if (errno == EINTR) {
        continue;
      }
      std::println("[echo_server] poll failed: {}", errno);
      break;
    }

    auto currentMs = kcp_now_ms();
    if (pfd.revents & POLLIN) {
      while (true) {
        sockaddr_in peer{};
        socklen_t peerLen = sizeof(peer);
        auto n = ::recvfrom(m_Fd, echoBuf, sizeof(echoBuf), 0, (sockaddr*)&peer, &peerLen);
        if (n < 0) {
          if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
            continue;
          }
          std::println("[echo_server] recvfrom failed: {}", errno);
          break;
        }
        if (n == 0) {
          std::println("[echo_server] recvfrom 0 bytes");
          continue;
        }

        auto session = GetSession(m_Fd, peer);
        if (session == nullptr) {
          continue;
        }

        session->Input(echoBuf, static_cast<long>(n));
      }
    }

    UpdateSessions(currentMs);
    CleanupTimeout(currentMs);
  }
}

auto EchoServer::GetSession(int socketFd, const sockaddr_in& peer) -> std::shared_ptr<Session> {
  auto key = make_peer_key(peer);
  auto it = m_Sessions.find(key);
  if (it != m_Sessions.end()) {
    return it->second;
  }

  auto session = std::make_shared<Session>();
  if (!session->Init(socketFd, peer)) {
    std::println("[echo_server] failed to create session for {}:{}", ntohl(peer.sin_addr.s_addr), ntohs(peer.sin_port));
    return nullptr;
  }
  m_Sessions.emplace(key, session);
  return session;
}

auto EchoServer::UpdateSessions(IUINT32 nowMs) -> void {
  for (auto&& [key, session] : m_Sessions) {
    session->Update(nowMs);
  }
}

auto EchoServer::CleanupTimeout(IUINT32 nowMs) -> void {
  std::erase_if(m_Sessions, [this, nowMs](const auto& kv) {
    if (!kv.second->Timeout(nowMs)) {
      return false;
    }
    std::println("[echo_server] session{} timeout, removed. total: {}", kv.first, m_Sessions.size() - 1);
    return true;
  });
}
