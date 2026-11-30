#include "echo_client.h"

int main(int argc, char **argv) {
  IgnoreSigpipe();
  std::string addr = "127.0.0.1:9000";
  if (argc > 1) {
    addr = argv[1];
  }

  EchoClient client(addr);
  client.Run();
  return 0;
}