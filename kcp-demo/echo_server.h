#pragma once

#include <array>
#include <unordered_map>

#include "common.h"
#include "session.h"

// key = ip:port 拼接成一个 64bit 整数（ip<<32 | port），作为哈希表 key
struct RemoteKey {
  uint32_t ip;
  uint16_t port;

  static RemoteKey From(const struct sockaddr_in &addr) { return {addr.sin_addr.s_addr, addr.sin_port}; }

  bool operator==(const RemoteKey &o) const { return ip == o.ip && port == o.port; }
};

struct RemoteKeyHash {
  size_t operator()(const RemoteKey &k) const noexcept {
    return std::hash<uint64_t>{}((uint64_t(k.ip) << 16) | k.port);
  }
};

// KCP echo 服务器
// select 等待 UDP 可读 + 定时 tick（100ms 更新所有 session）
// 使用 recvmmsg 批量收包、unordered_map O(1) 查 session，单端口支撑 5000+ 并发
class EchoServer {
public:
  explicit EchoServer(uint16_t port);
  ~EchoServer() = default;

  EchoServer(const EchoServer &) = delete;
  EchoServer &operator=(const EchoServer &) = delete;

  void Run();

private:
  void OnUdpRead();
  void OnTimerTick();
  void CleanupTimeout();

  Session *FindOrCreateSession(const struct sockaddr_in &remote);

  UdpSocket m_Socket;
  std::unordered_map<RemoteKey, std::unique_ptr<Session>, RemoteKeyHash> m_Sessions;

  IUINT32 m_CurrentMs = 0;
  IUINT32 m_LastTickMs = 0;

  static constexpr int MaxBatch = 32;
  std::array<char, 2048> m_BatchData[MaxBatch]{};
  struct iovec m_Iovecs[MaxBatch]{};
  struct mmsghdr m_Msgs[MaxBatch]{};
  struct sockaddr_in m_Remotes[MaxBatch]{};
};