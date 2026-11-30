#include "echo_server.h"

#include <cerrno>
#include <print>

namespace {
constexpr int SessionTimeoutMs = 10000;
constexpr int UpdateIntervalMs = 100;
} // namespace

EchoServer::EchoServer(uint16_t port) : m_LastTickMs(kcpNowMs()) {
  m_Socket.SetReuseAddr();
  m_Socket.Bind(port);
  m_Socket.SetNonBlocking();
  m_Socket.SetRcvBuf();

  m_Sessions.reserve(8192);

  for (int i = 0; i < MaxBatch; ++i) {
    m_Iovecs[i].iov_base = m_BatchData[i].data();
    m_Iovecs[i].iov_len = m_BatchData[i].size();
    m_Msgs[i].msg_hdr.msg_name = &m_Remotes[i];
    m_Msgs[i].msg_hdr.msg_namelen = sizeof(struct sockaddr_in);
    m_Msgs[i].msg_hdr.msg_iov = &m_Iovecs[i];
    m_Msgs[i].msg_hdr.msg_iovlen = 1;
    m_Msgs[i].msg_hdr.msg_control = nullptr;
    m_Msgs[i].msg_hdr.msg_controllen = 0;
  }

  std::println("[echo_server] ready on port {}, sessions reserved=8192", port);
}

void EchoServer::Run() {
  while (true) {
    m_CurrentMs = kcpNowMs();

    auto elapsed = static_cast<IUINT32>(m_CurrentMs - m_LastTickMs);
    auto waitMs = (elapsed >= UpdateIntervalMs) ? 0 : (UpdateIntervalMs - elapsed);

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(m_Socket.GetFd(), &fds);
    struct timeval tv{static_cast<time_t>(waitMs / 1000), static_cast<suseconds_t>((waitMs % 1000) * 1000)};

    int r = ::select(m_Socket.GetFd() + 1, &fds, nullptr, nullptr, &tv);
    if (r < 0) {
      if (errno == EINTR)
        continue;
      std::perror("select");
      continue;
    }

    if (r > 0 && FD_ISSET(m_Socket.GetFd(), &fds)) {
      OnUdpRead();
    }

    if (static_cast<IUINT32>(kcpNowMs() - m_LastTickMs) >= UpdateIntervalMs) {
      OnTimerTick();
      m_LastTickMs = kcpNowMs();
    }
  }
}

void EchoServer::OnTimerTick() {
  for (auto &kv : m_Sessions) {
    kv.second->Update(m_CurrentMs);
  }
  CleanupTimeout();

  static IUINT32 last_report = 0;
  if (static_cast<IUINT32>(m_CurrentMs - last_report) >= 1000) {
    std::println("[echo_server] active sessions: {}", m_Sessions.size());
    last_report = m_CurrentMs;
  }
}

void EchoServer::OnUdpRead() {
  while (true) {
    int n = ::recvmmsg(m_Socket.GetFd(), m_Msgs, MaxBatch, 0, nullptr);
    if (n < 0) {
      if (errno == EAGAIN || errno == EWOULDBLOCK)
        break;
      if (errno == EINTR)
        continue;
      std::perror("recvmmsg");
      break;
    }
    if (n == 0)
      break;

    for (int i = 0; i < n; ++i) {
      auto recvLen = m_Msgs[i].msg_len;
      auto &remote = m_Remotes[i];

      auto *session = FindOrCreateSession(remote);
      session->Input(m_BatchData[i].data(), recvLen);

      while (true) {
        char payload[2048];
        int got = session->Recv(payload, sizeof(payload));
        if (got <= 0)
          break;
        session->Send(payload, static_cast<size_t>(got));
      }
    }
  }
}

Session *EchoServer::FindOrCreateSession(const struct sockaddr_in &remote) {
  auto key = RemoteKey::From(remote);
  auto it = m_Sessions.find(key);
  if (it != m_Sessions.end())
    return it->second.get();

  auto sess = std::make_unique<Session>(&m_Socket, remote, /*conv=*/0);
  auto *raw = sess.get();
  m_Sessions.emplace(key, std::move(sess));
  return raw;
}

void EchoServer::CleanupTimeout() {
  for (auto it = m_Sessions.begin(); it != m_Sessions.end();) {
    auto idle = static_cast<IUINT32>(m_CurrentMs - it->second->LastNetRecvMs());
    if (idle > SessionTimeoutMs) {
      it = m_Sessions.erase(it);
    } else {
      ++it;
    }
  }
}