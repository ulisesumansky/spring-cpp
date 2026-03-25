#include "server.hpp"
#include <iostream>

void Server::listenCommands() {
  zmq::context_t context(1);
  zmq::socket_t socket(context, zmq::socket_type::rep);
  socket.bind(IPC_ENDPOINT);

  std::cout << "Listening for commands on " << IPC_ENDPOINT << std::endl;

  while (true) {
    zmq::message_t request;
    socket.recv(request, zmq::recv_flags::none);

    std::string cmd = request.to_string();
    std::string response = manager.processCommand(cmd);

    zmq::message_t reply(response.size());
    memcpy(reply.data(), response.c_str(), response.size());
    socket.send(reply, zmq::send_flags::none);
  }
}

void Server::run(const std::string &config_path) {
  if (!manager.loadConfig(config_path)) {
    std::cerr << "Failed to load config." << std::endl;
    return;
  }

  loop = g_main_loop_new(NULL, FALSE);

  std::thread ipc_thread(&Server::listenCommands, this);
  ipc_thread.detach();

  g_main_loop_run(loop);

  g_main_loop_unref(loop);
}
