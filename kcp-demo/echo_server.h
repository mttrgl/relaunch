#pragma once

#include <flat_map>
#include <memory>
#include <thread>

#include "endpoint.h"
#include "session.h"

class EchoServer {
public:
  using PeerKey = uint64_t;

  explicit EchoServer(const Endpoint& endpoint);
  ~EchoServer();

  EchoServer(const EchoServer&) = delete;
  EchoServer& operator=(const EchoServer&) = delete;

  auto Init() -> bool;
  auto Start() -> bool;
  auto Stop() -> void;

  auto Echo() -> void;

private:
  auto Loop() -> void;
  auto GetSession(int socketFd, const sockaddr_in& peer) -> std::shared_ptr<Session>;
  auto UpdateSessions(IUINT32 nowMs) -> void;
  auto CleanupTimeout(IUINT32 nowMs) -> void;

private:
  int m_Fd{-1};
  Endpoint m_Endpoint;

  std::atomic_flag m_Running{false};
  std::jthread m_NetThread;
  std::flat_map<PeerKey, std::shared_ptr<Session>> m_Sessions;
};