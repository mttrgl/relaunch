#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>

#include "common.h"
#include "ikcp.h"

// 单个 KCP 连接：封装一个 ikcpcb + 远端地址
// 服务器端一个客户端 = 一个 Session
// 客户端端一个服务器 = 一个 Session
class Session {
public:
  Session(UdpSocket *socket, const struct sockaddr_in &remote, IUINT32 conv = 0);
  ~Session();

  Session(const Session &) = delete;
  Session &operator=(const Session &) = delete;

  int Input(const char *data, size_t len);
  int Send(const char *data, size_t len);
  int Recv(char *buf, size_t bufSize);
  void Update(IUINT32 nowMs);

  IUINT32 LastNetRecvMs() const { return m_LastNetRecvMs; }
  const struct sockaddr_in &Remote() const { return m_RemoteAddr; }
  bool Matches(const struct sockaddr_in &other) const;

  static int OnKcpOutput(const char *buf, int len, ikcpcb *kcp, void *user);

private:
  ikcpcb *m_Kcp = nullptr;
  UdpSocket *m_Socket = nullptr;
  struct sockaddr_in m_RemoteAddr{};
  IUINT32 m_LastNetRecvMs = 0;

  char m_RxBuf[2048]{};
};