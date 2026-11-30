#include "session.h"

#include <cstring>

Session::Session(UdpSocket *socket, const struct sockaddr_in &remote, IUINT32 conv)
    : m_Socket(socket), m_RemoteAddr(remote), m_LastNetRecvMs(kcpNowMs()) {
  m_Kcp = ikcp_create(conv, this);
  ikcp_setoutput(m_Kcp, OnKcpOutput);
  ikcp_setmtu(m_Kcp, 1400);
  ikcp_wndsize(m_Kcp, 128, 128);
  ikcp_nodelay(m_Kcp, /*nodelay=*/0, /*interval=*/10, /*resend=*/0, /*nc=*/0);
}

Session::~Session() {
  if (m_Kcp) {
    ikcp_release(m_Kcp);
    m_Kcp = nullptr;
  }
}

bool Session::Matches(const struct sockaddr_in &other) const {
  return m_RemoteAddr.sin_port == other.sin_port && m_RemoteAddr.sin_addr.s_addr == other.sin_addr.s_addr;
}

int Session::Input(const char *data, size_t len) {
  m_LastNetRecvMs = kcpNowMs();
  return ikcp_input(m_Kcp, data, static_cast<int>(len));
}

int Session::Send(const char *data, size_t len) { return ikcp_send(m_Kcp, data, static_cast<int>(len)); }

int Session::Recv(char *buf, size_t bufSize) { return ikcp_recv(m_Kcp, buf, static_cast<int>(bufSize)); }

void Session::Update(IUINT32 nowMs) { ikcp_update(m_Kcp, nowMs); }

int Session::OnKcpOutput(const char *buf, int len, ikcpcb * /*kcp*/, void *user) {
  auto *self = static_cast<Session *>(user);
  auto n = self->m_Socket->SendTo(buf, static_cast<size_t>(len), self->m_RemoteAddr);
  return static_cast<int>(n);
}