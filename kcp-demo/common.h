#pragma once

#include "ikcp.h"

#include <signal.h>

#include <chrono>
#include <system_error>

static auto ignore_sigpipe() {
  struct sigaction sa{};
  sa.sa_handler = SIG_IGN;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;

  auto ret = sigaction(SIGPIPE, &sa, nullptr);
  if (ret == -1) {
    throw std::system_error(errno, std::generic_category(), "sigaction failed");
  }
}

static auto kcp_now_ms() -> IUINT32 {
  using std::chrono::duration;
  using std::chrono::duration_cast;
  using std::chrono::milliseconds;
  using std::chrono::steady_clock;

  auto now = duration_cast<milliseconds>(steady_clock::now().time_since_epoch());
  return static_cast<IUINT32>(now.count());
}