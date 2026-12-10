#include "utils/common.h"
#include "utils/fd_guard.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <print>
#include <string_view>

int main(int argc, char* argv[]) {
  if(argc < 3) {
    std::println(stderr, "usage: {} host port", argv[0]);
    return -1;
  }
  utils::ignore_signals();

  sockaddr_in addr{};
  if(!utils::parse_addr(argv[1], argv[2], addr)) {
    return -1;
  }

  int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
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

  if(::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    std::println(stderr, "bind: {}", std::strerror(errno));
    return -1;
  }

  std::println("[UDP Echo] listening on {}:{}", argv[1], argv[2]);
  std::println("[UDP Echo] server started");

  for(;;) {
    constexpr size_t BufferSize = 2048;
    std::array<char, BufferSize> buffer;

    auto remote = sockaddr_in{};
    auto remote_len = static_cast<socklen_t>(sizeof(remote));
    auto n = ::recvfrom(fd, buffer.data(), buffer.size(), 0, reinterpret_cast<sockaddr*>(&remote), &remote_len);
    if(n < 0) {
      std::println(stderr, "recvfrom: {}", std::strerror(errno));
      break;
    }

    char ip[INET_ADDRSTRLEN];
    if(::inet_ntop(AF_INET, &remote.sin_addr, ip, sizeof(ip)) != nullptr) {
      std::println("[recv] {}:{} {}", ip, ::ntohs(remote.sin_port), std::string_view{buffer.data(), static_cast<std::size_t>(n)});
    }

    auto ret = ::sendto(fd, buffer.data(), static_cast<size_t>(n), 0, reinterpret_cast<const sockaddr*>(&remote), remote_len);
    if(ret < 0) {
      std::println(stderr, "sendto: {}", std::strerror(errno));
      break;
    }
  }

  std::println("[UDP Echo] server closed");
  return 0;
}