#include "echo_client.h"

#include <print>

namespace {
constexpr int SendIntervalMs = 1000;
constexpr int UpdateIntervalMs = 100;
constexpr int SelectTimeoutUs = 50 * 1000;
} // namespace

namespace {
void ParseAddr(const std::string &addr, std::string &host, uint16_t &port) {
  auto colon = addr.find(':');
  if (colon == std::string::npos) {
    std::fprintf(stderr, "bad addr: %s\n", addr.c_str());
    std::exit(1);
  }
  host = addr.substr(0, colon);
  port = static_cast<uint16_t>(std::atoi(addr.substr(colon + 1).c_str()));
}
} // namespace

EchoClient::EchoClient(const std::string &serverAddr)
    : m_Connection([&] {
        std::string host;
        uint16_t port;
        ParseAddr(serverAddr, host, port);
        return Connection(&m_Socket, host, port);
      }()) {}

void EchoClient::Run() {
  std::println("[echo_client] started");

  while (true) {
    auto now = kcpNowMs();

    // 1) 发新消息
    if (static_cast<IUINT32>(now - m_LastSendMs) >= SendIntervalMs) {
      auto msg = std::format("hello #{}, kcp works!", m_SeqNum++);
      if (m_Connection.Send(msg)) {
        std::println("[echo_client] -> {}", msg);
      } else {
        std::println("[echo_client] send failed");
      }
      m_Connection.Update(now);
      m_LastSendMs = now;
      m_LastUpdateMs = now;
    }

    // 2) 收 UDP 原始包
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(m_Socket.GetFd(), &fds);
    struct timeval tv{0, SelectTimeoutUs};
    int r = ::select(m_Socket.GetFd() + 1, &fds, nullptr, nullptr, &tv);
    if (r > 0 && FD_ISSET(m_Socket.GetFd(), &fds)) {
      struct sockaddr_in from{};
      auto n = m_Socket.RecvFrom(m_NetBuf, sizeof(m_NetBuf), from);
      if (n > 0) {
        m_Connection.OnNetRecv(m_NetBuf, static_cast<size_t>(n));
      }
    }

    // 3) 收逻辑 echo
    while (true) {
      auto echo = m_Connection.TryRecv();
      if (echo.empty())
        break;
      std::println("[echo_client] <- {}", echo);
    }

    // 4) 定时 update
    if (static_cast<IUINT32>(now - m_LastUpdateMs) >= UpdateIntervalMs) {
      m_Connection.Update(now);
      m_LastUpdateMs = now;
    }
  }
}