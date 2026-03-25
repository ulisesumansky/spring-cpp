#pragma once
#include <gst/gst.h>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

class PipelineManager {
private:
  std::unordered_map<std::string, GstElement *> pipelines;
  nlohmann::json active_config;

  std::string handleReadCommand(const std::vector<std::string> &arguments);
  std::string handleWriteCommand(const std::vector<std::string> &arguments);

  void syncPipelineStates();
  std::vector<std::string> parsePath(const std::string &target);
  nlohmann::json *getPipelineConfig(const std::string &pipeline_id);
  nlohmann::json *getElementConfig(nlohmann::json *pipeline_config,
                                   const std::string &element_id);
  std::string executeWriteStatus(const std::string &pipeline_id,
                                 const std::string &value,
                                 nlohmann::json *target_pipeline);
  void executeWriteProperty(const std::string &pipeline_id,
                            const std::string &gst_element_id,
                            const std::string &property_key,
                            const std::string &value);
  std::string executeWrite(const std::vector<std::string> &path,
                           const std::string &value);

public:
  PipelineManager();
  ~PipelineManager();

  bool loadConfig(const std::string &filepath);
  std::string processCommand(const std::string &command_string);
};
