#include "connection.h"

#include <arpa/inet.h>
#include <print>

Connection::Connection(UdpSocket *socket, const std::string &host, uint16_t port)
    : m_Session(
          socket,
          [&] {
            struct sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
              std::println(stderr, "bad host: {}", host);
              std::exit(1);
            }
            return addr;
          }(),
          /*conv=*/0x1234) {}

bool Connection::Send(const std::string &msg) {
  int r = m_Session.Send(msg.data(), msg.size());
  return r >= 0;
}

std::string Connection::TryRecv() {
  char buf[2048];
  int n = m_Session.Recv(buf, sizeof(buf) - 1);
  if (n <= 0)
    return {};
  buf[n] = '\0';
  return std::string(buf, n);
}

void Connection::OnNetRecv(const char *data, size_t len) { m_Session.Input(data, len); }

void Connection::Update(IUINT32 nowMs) { m_Session.Update(nowMs); }