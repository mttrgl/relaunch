#pragma once

#include <string>

#include "common.h"
#include "connection.h"

// KCP echo 客户端：每隔 1s 发一条字符串，收到 echo 就打印
class EchoClient {
public:
  explicit EchoClient(const std::string &serverAddr);
  ~EchoClient() = default;

  EchoClient(const EchoClient &) = delete;
  EchoClient &operator=(const EchoClient &) = delete;

  void Run();

private:
  UdpSocket m_Socket;
  Connection m_Connection;

  IUINT32 m_LastSendMs = 0;
  IUINT32 m_LastUpdateMs = 0;
  int m_SeqNum = 0;

  char m_NetBuf[2048]{};
};