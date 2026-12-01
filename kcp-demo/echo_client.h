#pragma once

#include "endpoint.h"
#include "session.h"

#include <string>

class EchoClient {
public:
  explicit EchoClient(const Endpoint& remote);
  ~EchoClient() = default;

  EchoClient(const EchoClient&) = delete;
  EchoClient& operator=(const EchoClient&) = delete;

  auto Init() -> bool;
  auto Start() -> bool;
  auto Stop() -> void;

private:
  auto Run() -> void;

  Session m_Session;
};