#pragma once

#include <string>

#include "session.h"

// 客户端视角：一条到服务器的逻辑连接
// 包装 Session，提供更高层的 Send / TryRecv / Tick
class Connection {
public:
  Connection(UdpSocket *socket, const std::string &host, uint16_t port);
  ~Connection() = default;

  Connection(const Connection &) = delete;
  Connection &operator=(const Connection &) = delete;

  bool Send(const std::string &msg);
  std::string TryRecv();
  void OnNetRecv(const char *data, size_t len);
  void Update(IUINT32 nowMs);

  Session *GetSession() { return &m_Session; }

private:
  Session m_Session;
};