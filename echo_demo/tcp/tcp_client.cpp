#include "utils/common.h"
#include "utils/fd_guard.h"

#include <sys/socket.h>

#include <array>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <iostream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

namespace {

void connect_check();

}

int main(int argc, char* argv[]) {
  utils::ignore_signals();

  connect_check();

  if(argc < 3) {
    std::println(stderr, "usage: {} <host> <port>", argv[0]);
    return -1;
  }

  auto addr = sockaddr_in{};
  if(!utils::parse_addr(argv[1], argv[2], addr)) {
    return -1;
  }

  auto fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if(fd < 0) {
    std::println(stderr, "socket: {}", std::strerror(errno));
    return -1;
  }

  utils::fd_guard guard(fd);
  if(::connect(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0) {
    std::println(stderr, "connect: {}", std::strerror(errno));
    return -1;
  }

  std::println("[TCP Client] connected to {}:{}", argv[1], argv[2]);
  std::println("type a message and press Enter (Ctrl+D to quit):");

  std::string line;
  while(std::getline(std::cin, line)) {
    if(line.empty()) {
      continue;
    }

    constexpr size_t BufferSize = 4096;
    std::array<char, BufferSize> recv_buffer;

    auto total = static_cast<ssize_t>(line.size());
    auto sent = ssize_t{0};
    auto send_failed = false;
    do {
      auto ret = ::send(fd, line.data() + sent, static_cast<size_t>(total - sent), 0);
      if(ret < 0) {
        std::println(stderr, "send: {}", std::strerror(errno));
        send_failed = true;
        break;
      }
      sent += ret;
    } while(sent < total);
    if(send_failed) {
      break;
    }

    auto n = ::recv(fd, recv_buffer.data(), recv_buffer.size(), 0);
    if(n > 0) {
      std::println("[echo] {}", std::string_view{recv_buffer.data(), static_cast<std::size_t>(n)});
    } else if(n == 0) {
      std::println("[server closed]");
      break;
    } else {
      std::println(stderr, "recv: {}", std::strerror(errno));
      break;
    }
  }

  return 0;
}

namespace {

void connect_check() {
  std::println("[TCP Client] connect_check single socket");
  {
    auto sockfd = ::socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd < 0) {
      std::println(stderr, "socket: {}", std::strerror(errno));
      return;
    }
    utils::fd_guard guard(sockfd);

    sockaddr_in addr;
    if(!utils::parse_addr("127.0.0.1", "8080", addr)) {
      return;
    }

    for(auto i : std::views::iota(0) | std::views::take(10)) {
      auto ret = ::connect(sockfd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
      if(ret < 0) {
        std::println(stderr, "connect: {}", std::strerror(errno));
        std::this_thread::sleep_for(std::chrono::seconds(3));
        continue;
      }
      std::println("[TCP Client] connected to {}:{}", addr.sin_addr.s_addr, addr.sin_port);
      return;
    }
  }

  {
    std::println("[TCP Client] connect_check for each socket");
    for(auto i : std::views::iota(0) | std::views::take(10)) {
      auto sockfd = ::socket(AF_INET, SOCK_STREAM, 0);
      if(sockfd < 0) {
        std::println(stderr, "socket: {}", std::strerror(errno));
        continue;
      }
      utils::fd_guard guard(sockfd);

      sockaddr_in addr;
      if(!utils::parse_addr("127.0.0.1", "8080", addr)) {
        continue;
      }
      auto ret = ::connect(sockfd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
      if(ret < 0) {
        std::println(stderr, "connect: {}", std::strerror(errno));
        std::this_thread::sleep_for(std::chrono::seconds(3));
      }
      std::println("[TCP Client] connected to {}:{}", addr.sin_addr.s_addr, addr.sin_port);
    }
  }
}

} // namespace