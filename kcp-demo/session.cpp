#include "session.h"
#include "common.h"

#include <unistd.h>

int kcp_output(const char* buf, int len, ikcpcb* kcp, void* user) {
  auto session = static_cast<Session*>(user);
  auto peer = session->Peer();
  auto n = ::sendto(session->Fd(), buf, static_cast<size_t>(len), 0, (const sockaddr*)&peer, sizeof(peer));
  if (n < 0) {
    return -1;
  }
  return static_cast<int>(n);
}

Session::Session() {}

Session::~Session() {
  if (m_Kcp) {
    ikcp_release(m_Kcp);
    m_Kcp = nullptr;
  }
}

auto Session::Init(int socketFd, const sockaddr_in& peer, IUINT32 conv) -> bool {
  m_Fd = socketFd;
  m_Peer = peer;
  m_Conv = conv;

  m_Kcp = ikcp_create(conv, this);
  if (m_Kcp == nullptr) {
    return false;
  }

  ikcp_setoutput(m_Kcp, kcp_output);
  ikcp_setmtu(m_Kcp, 1400);
  ikcp_wndsize(m_Kcp, 128, 128);
  ikcp_nodelay(m_Kcp, /*nodelay=*/0, /*interval=*/10, /*resend=*/0, /*nc=*/0);

  return true;
}

auto Session::Input(const char* data, size_t len) -> int {
  m_LastNetRecvMs = kcp_now_ms();
  return ikcp_input(m_Kcp, data, static_cast<int>(len));
}

auto Session::Send(const char* data, size_t len) -> int { return ikcp_send(m_Kcp, data, static_cast<int>(len)); }

auto Session::Recv(char* buf, size_t bufSize) -> int { return ikcp_recv(m_Kcp, buf, static_cast<int>(bufSize)); }

auto Session::Update(IUINT32 nowMs) -> void { ikcp_update(m_Kcp, nowMs); }