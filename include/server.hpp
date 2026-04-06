#pragma once

#include <gst/gst.h>
#include <thread>
#include <zmq.hpp>

#include "constants.hpp"
#include "pipeline_manager.hpp"

class Server {
public:
  void run(const std::string &config_path);

private:
  void listen_commands();
  PipelineManager m_manager;
  GMainLoop *m_loop = nullptr;
};
