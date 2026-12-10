#include "utils/common.h"
#include "utils/fd_guard.h"

#include <sys/socket.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <print>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
  utils::ignore_signals();

  if(argc < 3) {
    std::println(stderr, "usage: {} <host> <port>", argv[0]);
    return -1;
  }

  sockaddr_in remote{};
  if(!utils::parse_addr(argv[1], argv[2], remote)) {
    return -1;
  }

  auto fd = ::socket(AF_INET, SOCK_DGRAM, 0);
  if(fd < 0) {
    std::println(stderr, "socket: {}", std::strerror(errno));
    return -1;
  }
  utils::fd_guard guard(fd);

  std::println("[UDP Client] target {}:{}", argv[1], argv[2]);
  std::println("type a message and press Enter (Ctrl+D to quit):");

  std::string line;
  while(std::getline(std::cin, line)) {
    if(line.empty()) {
      continue;
    }

    auto remote_len = static_cast<socklen_t>(sizeof(remote));
    auto ret = ::sendto(fd, line.data(), line.size(), 0, reinterpret_cast<const sockaddr*>(&remote), remote_len);
    if(ret < 0) {
      std::println(stderr, "sendto: {}", std::strerror(errno));
      break;
    }

    constexpr size_t BufferSize = 2048;
    std::array<char, BufferSize> recv_buffer;

    auto addr = sockaddr_in{};
    auto addr_len = static_cast<socklen_t>(sizeof(addr));
    auto n = ::recvfrom(fd, recv_buffer.data(), recv_buffer.size(), 0, reinterpret_cast<sockaddr*>(&addr), &addr_len);
    if(n > 0) {
      char ip[INET_ADDRSTRLEN];
      std::println("[echo] {}", std::string_view{recv_buffer.data(), static_cast<std::size_t>(n)});
    } else if(n == 0) {
      std::println("[server sent empty datagram]");
    } else {
      std::println(stderr, "recvfrom: {}", std::strerror(errno));
      break;
    }
  }

  return 0;
}