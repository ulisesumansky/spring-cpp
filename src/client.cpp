#include "client.hpp"
#include "constants.hpp"
#include <iostream>
#include <string>
#include <zmq.hpp>

static constexpr int TIMEOUT_MS = 3000;

void Client::run(int argc, char *argv[]) {
  std::string command = "";
  for (int i = 1; i < argc; ++i) {
    command += argv[i];
    if (i < argc - 1)
      command += " ";
  }

  zmq::context_t context(1);
  zmq::socket_t socket(context, zmq::socket_type::req);
  socket.set(zmq::sockopt::rcvtimeo, TIMEOUT_MS);

  try {
    socket.connect(IPC_ENDPOINT);

    zmq::message_t request(command.size());
    memcpy(request.data(), command.c_str(), command.size());
    socket.send(request, zmq::send_flags::none);

    zmq::message_t reply;
    auto res = socket.recv(reply, zmq::recv_flags::none);
    if (!res) {
      std::cerr << "Error: Timed out waiting for response (daemon not running?)"
                << std::endl;
      return;
    }

    std::cout << reply.to_string() << std::endl;
  } catch (const zmq::error_t &e) {
    if (e.num() == EAGAIN) {
      std::cerr << "Error: Timed out after " << TIMEOUT_MS
                << "ms. Is the daemon running?" << std::endl;
    } else {
      std::cerr << "IPC connection error. Is the daemon running? Details: "
                << e.what() << std::endl;
    }
  }
}
