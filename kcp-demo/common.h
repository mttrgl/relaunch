#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <print>

#include "ikcp.h"

inline void IgnoreSigpipe() {
  struct sigaction sa{};
  sa.sa_handler = SIG_IGN;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGPIPE, &sa, nullptr);
}

inline IUINT32 kcpNowMs() {
  const auto now =
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch());
  return static_cast<IUINT32>(now.count());
}

class UdpSocket {
public:
  UdpSocket() {
    m_Fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (m_Fd < 0) {
      std::perror("socket()");
      std::exit(1);
    }
  }

  ~UdpSocket() {
    if (m_Fd >= 0) {
      ::close(m_Fd);
      m_Fd = -1;
    }
  }

  UdpSocket(const UdpSocket &) = delete;
  UdpSocket &operator=(const UdpSocket &) = delete;

  void Bind(uint16_t port) {
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (::bind(m_Fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
      std::perror("bind()");
      std::exit(1);
    }
  }

  void SetNonBlocking() {
    int flags = ::fcntl(m_Fd, F_GETFL, 0);
    if (flags < 0) {
      std::perror("fcntl F_GETFL");
      std::exit(1);
    }
    ::fcntl(m_Fd, F_SETFL, flags | O_NONBLOCK);
  }

  void SetReuseAddr() {
    int one = 1;
    ::setsockopt(m_Fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
  }

  void SetRcvBuf(int bytes = 4 * 1024 * 1024) {
    ::setsockopt(m_Fd, SOL_SOCKET, SO_RCVBUF, &bytes, sizeof(bytes));
    int actual = 0;
    socklen_t len = sizeof(actual);
    ::getsockopt(m_Fd, SOL_SOCKET, SO_RCVBUF, &actual, &len);
    actual /= 2;
    std::println("[UdpSocket] SO_RCVBUF = {} bytes", actual);
  }

  ssize_t SendTo(const char *data, size_t len, const struct sockaddr_in &remote) const {
    return ::sendto(m_Fd, data, len, 0, (struct sockaddr *)&remote, sizeof(remote));
  }

  ssize_t RecvFrom(char *buf, size_t bufSize, struct sockaddr_in &remoteOut) const {
    socklen_t addrLen = sizeof(remoteOut);
    return ::recvfrom(m_Fd, buf, bufSize, 0, (struct sockaddr *)&remoteOut, &addrLen);
  }

  int GetFd() const { return m_Fd; }

private:
  int m_Fd = -1;
};