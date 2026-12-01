#pragma once

#include "ikcp.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

constexpr auto SessionTimeoutMs = 30 * 1000; // 30 seconds

class Session {
public:
  Session();
  ~Session();

  Session(const Session&) = delete;
  Session& operator=(const Session&) = delete;

  auto Init(int socketFd, const sockaddr_in& peer, IUINT32 conv = 0) -> bool;

  auto Fd() const { return m_Fd; }
  auto Conv() const { return m_Conv; }
  auto Peer() const { return m_Peer; }
  auto PeerInfo() const -> std::string {
    return std::format("{}:{}", inet_ntoa(m_Peer.sin_addr), ntohs(m_Peer.sin_port));
  }

  auto Timeout(IUINT32 nowMs) -> bool const { return (nowMs - m_LastNetRecvMs) > SessionTimeoutMs; }

  auto Input(const char* data, size_t len) -> int;
  auto Send(const char* data, size_t len) -> int;
  auto Recv(char* buf, size_t bufSize) -> int;
  auto Update(IUINT32 nowMs) -> void;

private:
  int m_Fd{-1};
  sockaddr_in m_Peer{};

  IUINT32 m_LastNetRecvMs{0};
  IUINT32 m_Conv{0};
  ikcpcb* m_Kcp{nullptr};
};