#include "server.hpp"
#include "constants.hpp"
#include <cstring>
#include <iostream>
#include <thread>
#include <zmq.hpp>

void Server::listen_commands() {
  zmq::context_t context(ipc::ZMQ_THREADS);
  zmq::socket_t socket(context, zmq::socket_type::rep);
  socket.bind(ipc::ENDPOINT);

  std::cout << "Listening for commands on " << ipc::ENDPOINT << std::endl;

  while (true) {
    zmq::message_t request;
    static_cast<void>(socket.recv(request, zmq::recv_flags::none));

    std::string cmd = request.to_string();
    std::string response = m_manager.process_command(cmd);

    zmq::message_t reply(response.size());
    memcpy(reply.data(), response.c_str(), response.size());
    socket.send(reply, zmq::send_flags::none);
  }
}

void Server::run(const std::string &config_path) {
  if (!m_manager.load_config(config_path)) {
    std::cerr << "Failed to load config." << std::endl;
    return;
  }

  m_loop = g_main_loop_new(NULL, FALSE);

  std::thread ipc_thread(&Server::listen_commands, this);
  ipc_thread.detach();

  g_main_loop_run(m_loop);

  g_main_loop_unref(m_loop);
}
