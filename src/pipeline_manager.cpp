#include "pipeline_manager.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

using json = nlohmann::json;

const std::string CMD_READ = "read";
const std::string CMD_WRITE = "write";

const std::string STATUS_START = "start";
const std::string STATUS_STOP = "stop";

PipelineManager::PipelineManager() {}

PipelineManager::~PipelineManager() {
  for (auto &pair : pipelines) {
    gst_element_set_state(pair.second, GST_STATE_NULL);
    gst_object_unref(pair.second);
  }
}

bool PipelineManager::loadConfig(const std::string &filepath) {
  std::ifstream file(filepath);
  if (!file.is_open())
    return false;

  active_config = json::parse(file);

  for (auto &pipeline_config : active_config["pipelines"]) {
    std::string pipeline_id = pipeline_config["id"];
    GstElement *pipeline = gst_pipeline_new(pipeline_id.c_str());

    GstElement *prev_element = nullptr;

    for (auto &element_config : pipeline_config["elements"]) {
      std::string name = element_config["name"];

      GstElement *element =
          gst_element_factory_make(name.c_str(), name.c_str());
      if (!element) {
        std::cerr << "Failed to create element " << name << std::endl;
        continue;
      }

      if (element_config.contains("properties")) {
        for (auto &[key, value] : element_config["properties"].items()) {
          std::string str_val;
          if (value.is_string())
            str_val = value.get<std::string>();
          else if (value.is_boolean())
            str_val = value.get<bool>() ? "true" : "false";
          else if (value.is_number())
            str_val = std::to_string(value.get<double>());

          gst_util_set_object_arg(G_OBJECT(element), key.c_str(),
                                  str_val.c_str());
        }
      }

      gst_bin_add(GST_BIN(pipeline), element);

      if (prev_element) {
        if (element_config.contains("link_caps")) {
          std::string caps_name = name + "_capsfilter";
          GstElement *capsfilter =
              gst_element_factory_make("capsfilter", caps_name.c_str());
          gst_bin_add(GST_BIN(pipeline), capsfilter);

          std::string caps_string =
              element_config["link_caps"].get<std::string>();
          gst_util_set_object_arg(G_OBJECT(capsfilter), "caps",
                                  caps_string.c_str());

          gst_element_link(prev_element, capsfilter);
          gst_element_link(capsfilter, element);
        } else {
          gst_element_link(prev_element, element);
        }
      }

      prev_element = element;
    }

    pipelines[pipeline_id] = pipeline;
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
  }
  return true;
}

std::string PipelineManager::processCommand(const std::string &command_string) {
  std::istringstream input_stream(command_string);
  std::vector<std::string> arguments;
  std::string token;
  while (input_stream >> token)
    arguments.push_back(token);

  if (arguments.empty())
    return "{\"error\": \"Empty command\"}";

  std::string action = arguments[0];
  if (action == CMD_READ) {
    return handleReadCommand(arguments);
  }

  if (action == CMD_WRITE) {
    return handleWriteCommand(arguments);
  }

  return "{\"error\": \"Unrecognized command\"}";
}

void PipelineManager::syncPipelineStates() {
  for (auto &pipeline_json : active_config["pipelines"]) {
    std::string pipeline_id = pipeline_json["id"];
    auto pipeline_iterator = pipelines.find(pipeline_id);
    if (pipeline_iterator != pipelines.end()) {
      GstState state;
      gst_element_get_state(pipeline_iterator->second, &state, NULL, 0);
      pipeline_json["state"] = gst_element_state_get_name(state);
    }
  }
}

std::vector<std::string> PipelineManager::parsePath(const std::string &target) {
  std::vector<std::string> path;
  std::stringstream ss(target);
  std::string item;
  while (std::getline(ss, item, '/')) {
    path.push_back(item);
  }
  return path;
}

json *PipelineManager::getPipelineConfig(const std::string &pipeline_id) {
  for (auto &pipeline : active_config["pipelines"]) {
    if (pipeline["id"] == pipeline_id) {
      return &pipeline;
    }
  }
  return nullptr;
}

json *PipelineManager::getElementConfig(json *pipeline_config,
                                        const std::string &element_id) {
  if (!pipeline_config || !pipeline_config->contains("elements"))
    return nullptr;
  for (auto &element : (*pipeline_config)["elements"]) {
    if (element["name"] == element_id) {
      return &element;
    }
  }
  return nullptr;
}

std::string PipelineManager::executeWriteStatus(const std::string &pipeline_id,
                                                const std::string &value,
                                                json *target_pipeline) {
  auto pipeline_iterator = pipelines.find(pipeline_id);
  if (pipeline_iterator == pipelines.end())
    return "{\"error\": \"Pipeline not found\"}";

  if (value == STATUS_START) {
    gst_element_set_state(pipeline_iterator->second, GST_STATE_PLAYING);
    (*target_pipeline)["state"] = "PLAYING";
    return "{\"status\": \"OK\", \"message\": \"Pipeline started\"}";
  }

  if (value == STATUS_STOP) {
    gst_element_set_state(pipeline_iterator->second, GST_STATE_PAUSED);
    (*target_pipeline)["state"] = "PAUSED";
    return "{\"status\": \"OK\", \"message\": \"Pipeline stopped\"}";
  }

  return "{\"error\": \"Invalid status value\"}";
}

void PipelineManager::executeWriteProperty(const std::string &pipeline_id,
                                           const std::string &gst_element_id,
                                           const std::string &property_key,
                                           const std::string &value) {
  GstElement *element = gst_bin_get_by_name(GST_BIN(pipelines[pipeline_id]),
                                            gst_element_id.c_str());
  if (element) {
    gst_util_set_object_arg(G_OBJECT(element), property_key.c_str(),
                            value.c_str());
    gst_object_unref(element);
  }
}

std::string PipelineManager::executeWrite(const std::vector<std::string> &path,
                                          const std::string &value) {
  std::vector<std::string> full_path = path;
  std::string pipeline_id = full_path[0];

  json *target_pipeline = getPipelineConfig(pipeline_id);
  if (!target_pipeline)
    return "{\"error\": \"Pipeline not found\"}";

  if (full_path.size() == 2 && full_path[1] == "status") {
    return executeWriteStatus(pipeline_id, value, target_pipeline);
  }

  std::string element_id = full_path[1];
  json *target_element = getElementConfig(target_pipeline, element_id);
  if (!target_element)
    return "{\"error\": \"Element not found\"}";

  if (full_path.size() > 2 && full_path[2] != "properties" &&
      full_path[2] != "link_caps") {
    full_path.insert(full_path.begin() + 2, "properties");
  }

  json *current_node = target_element;
  for (size_t i = 2; i < full_path.size() - 1; ++i) {
    if (current_node->contains(full_path[i])) {
      current_node = &(*current_node)[full_path[i]];
    } else {
      (*current_node)[full_path[i]] = json::object();
      current_node = &(*current_node)[full_path[i]];
    }
  }

  std::string property_key = full_path.back();
  (*current_node)[property_key] = value;

  if (full_path[2] == "properties") {
    executeWriteProperty(pipeline_id, element_id, property_key, value);
  } else if (full_path[2] == "link_caps") {
    executeWriteProperty(pipeline_id, element_id + "_capsfilter", "caps",
                         value);
  }

  return "{\"status\": \"OK\", \"message\": \"Property modified\"}";
}

std::string
PipelineManager::handleReadCommand(const std::vector<std::string> &arguments) {
  syncPipelineStates();

  if (arguments.size() == 1)
    return active_config.dump(2);
  if (arguments.size() != 2)
    return "{\"error\": \"Invalid read format\"}";

  std::vector<std::string> path = parsePath(arguments[1]);
  if (path.empty())
    return "{\"error\": \"Invalid read format\"}";

  json *current_node = getPipelineConfig(path[0]);
  if (!current_node)
    return "{\"error\": \"Pipeline not found\"}";
  if (path.size() == 1)
    return current_node->dump(2);

  if (current_node->contains(path[1]) && path[1] != "elements") {
    current_node = &(*current_node)[path[1]];
    for (size_t i = 2; i < path.size(); ++i) {
      if (current_node->contains(path[i]))
        current_node = &(*current_node)[path[i]];
      else
        return "{\"error\": \"Path not found\"}";
    }
  } else {
    current_node = getElementConfig(current_node, path[1]);
    if (!current_node)
      return "{\"error\": \"Element not found\"}";

    if (path.size() > 2 && path[2] != "properties" && path[2] != "link_caps" &&
        path[2] != "name") {
      path.insert(path.begin() + 2, "properties");
    }

    for (size_t i = 2; i < path.size(); ++i) {
      if (current_node->contains(path[i])) {
        current_node = &(*current_node)[path[i]];
      } else {
        return "{\"error\": \"Path not found\"}";
      }
    }
  }

  if (current_node->is_string())
    return current_node->get<std::string>();
  return current_node->dump(2);
}

std::string
PipelineManager::handleWriteCommand(const std::vector<std::string> &arguments) {
  if (arguments.size() < 3)
    return "{\"error\": \"Invalid write format\"}";

  std::vector<std::string> path = parsePath(arguments[1]);
  if (path.size() < 2)
    return "{\"error\": \"Invalid path format\"}";

  std::string value = arguments[2];
  for (size_t i = 3; i < arguments.size(); ++i) {
    value += " " + arguments[i];
  }

  return executeWrite(path, value);
}
