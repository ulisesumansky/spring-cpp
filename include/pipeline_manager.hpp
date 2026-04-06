#pragma once
#include <gst/gst.h>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

class PipelineManager {
private:
  std::unordered_map<std::string, GstElement *> m_pipelines;
  nlohmann::json m_active_config;

  // Handles 'read' IPC commands
  std::string handle_read_command(const std::vector<std::string> &arguments);

  // Handles 'write' IPC commands
  std::string handle_write_command(const std::vector<std::string> &arguments);

  // Syncs internal JSON with actual GStreamer states
  void sync_pipeline_states();

  // Splits a '/' delimited path into tokens
  std::vector<std::string> parse_path(const std::string &target);

  // Finds pipeline config in the JSON
  nlohmann::json *get_pipeline_config(const std::string &pipeline_id);

  // Finds element config in a pipeline JSON
  nlohmann::json *get_element_config(nlohmann::json *pipeline_config,
                                     const std::string &element_id);

  // Starts or stops pipelines
  std::string execute_write_status(const std::string &pipeline_id,
                                   const std::string &value,
                                   nlohmann::json *target_pipeline);

  // Updates properties on GStreamer elements
  void execute_write_property(const std::string &pipeline_id,
                              const std::string &gst_element_id,
                              const std::string &property_key,
                              const std::string &value);

  // Core write logic using path tokens
  std::string execute_write(const std::vector<std::string> &path,
                            const std::string &value);

public:
  PipelineManager();
  ~PipelineManager();

  // Loads pipelines from a JSON file
  bool load_config(const std::string &filepath);

  // Processes incoming IPC command strings
  std::string process_command(const std::string &command_string);
};
