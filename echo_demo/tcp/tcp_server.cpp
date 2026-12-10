#include "utils/common.h"
#include "utils/fd_guard.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <print>
#include <string_view>
#include <utility>

namespace {

int setup_listen(std::string_view host, std::string_view port) {
  struct sockaddr_in addr{};
  if(!utils::parse_addr(host, port, addr)) {
    return -1;
  }

  auto fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if(fd < 0) {
    std::println(stderr, "socket: {}", std::strerror(errno));
    return -1;
  }
  utils::fd_guard guard(fd);

  int opt = 1;
  if(::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    std::println(stderr, "setsockopt: {}", std::strerror(errno));
    return -1;
  }
  if(::setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt)) < 0) {
    std::println(stderr, "setsockopt: {}", std::strerror(errno));
    return -1;
  }
  if(::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt)) < 0) {
    std::println(stderr, "setsockopt: {}", std::strerror(errno));
    return -1;
  }

  if(::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    std::println(stderr, "bind: {}", std::strerror(errno));
    return -1;
  }
  if(::listen(fd, 128) < 0) {
    std::println(stderr, "listen: {}", std::strerror(errno));
    return -1;
  }

  guard.release();
  return fd;
}

} // namespace

int main(int argc, char* argv[]) {
  if(argc < 3) {
    std::println(stderr, "usage: {} host port", argv[0]);
    return -1;
  }
  utils::ignore_signals();

  auto ln = setup_listen(argv[1], argv[2]);
  if(ln < 0) {
    return -1;
  }
  utils::fd_guard guard_ln(ln);

  std::println("[TCP Echo] listening on {}:{}", argv[1], argv[2]);
  std::println("[TCP Echo] accept connections...");

  auto addr = sockaddr_in{};
  auto addr_len = static_cast<socklen_t>(sizeof(addr));
  auto new_fd = ::accept(ln, reinterpret_cast<sockaddr*>(&addr), &addr_len);
  if(new_fd < 0) {
    std::println(stderr, "accept: {}", std::strerror(errno));
    return -1;
  }
  utils::fd_guard guard_new_fd(new_fd);

  char ip[INET_ADDRSTRLEN];
  if(::inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip)) != nullptr) {
    std::println("[accept] {}:{}", ip, ::ntohs(addr.sin_port));
  }

  for(;;) {
    constexpr size_t BufferSize = 4096;
    std::array<char, BufferSize> buffer;

    auto n = ::recv(new_fd, buffer.data(), buffer.size(), 0);
    if(n > 0) {
      auto sent = ssize_t{0};
      auto send_failed = false;
      do {
        auto ret = ::send(new_fd, buffer.data() + sent, static_cast<size_t>(n - sent), 0);
        if(ret < 0) {
          std::println(stderr, "send: {}", std::strerror(errno));
          send_failed = true;
          break;
        }
        sent += ret;
      } while(sent < n);
      if(send_failed) {
        break;
      }
    } else if(n == 0) {
      std::println("[client closed]");
      break;
    } else {
      std::println(stderr, "recv: {}", std::strerror(errno));
      break;
    }
  }

  std::println("[TCP Echo] server closed");
  return 0;
}