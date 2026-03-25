#include <iostream>

#include "client.hpp"

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: springctl <read|write> [args...]" << std::endl;
    return -1;
  }

  Client client;
  client.run(argc, argv);

  return 0;
}
