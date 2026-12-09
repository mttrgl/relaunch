#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>

#include <charconv>
#include <csignal>
#include <print>
#include <string_view>

namespace utils {

inline void ignore_signals() {
  struct sigaction sa{};
  sa.sa_handler = SIG_IGN;
  ::sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  ::sigaction(SIGPIPE, &sa, nullptr);
}

inline bool parse_addr(std::string_view host, std::string_view port, struct sockaddr_in& addr) {
  auto val{0};
  auto ret = std::from_chars(port.data(), port.data() + port.size(), val);
  if(ret.ec != std::errc{} || ret.ptr != port.data() + port.size()) {
    std::println(stderr, "from_chars: {}", static_cast<int>(ret.ec));
    return false;
  }

  addr.sin_family = AF_INET;
  addr.sin_port = htons(val);
  if(::inet_pton(AF_INET, host.data(), &addr.sin_addr) <= 0) {
    std::println(stderr, "inet_pton: invalid address '{}'", host);
    return false;
  }
  return true;
}

} // namespace utils