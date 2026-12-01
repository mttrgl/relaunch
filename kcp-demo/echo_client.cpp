#include "echo_client.h"

#include <print>

EchoClient::EchoClient(const Endpoint& remote) : m_Session(remote) {}

void EchoClient::Run() {
  std::println("[echo_client] started");

  while (true) {
    auto now = kcpNowMs();

    // 1) 发新消息
    if (static_cast<IUINT32>(now - m_LastSendMs) >= SendIntervalMs) {
      auto msg = std::format("hello #{}, kcp works!", m_SeqNum++);
      if (m_Session.Send(msg)) {
        std::println("[echo_client] -> {}", msg);
      } else {
        std::println("[echo_client] send failed");
      }
      m_Session.Update(now);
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
        m_Session.OnNetRecv(m_NetBuf, static_cast<size_t>(n));
      }
    }

    // 3) 收逻辑 echo
    while (true) {
      auto echo = m_Session.TryRecv();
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