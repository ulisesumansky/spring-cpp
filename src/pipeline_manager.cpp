#include "pipeline_manager.hpp"
#include "constants.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

using json = nlohmann::json;

PipelineManager::PipelineManager() {}

PipelineManager::~PipelineManager() {
  for (auto &pair : m_pipelines) {
    gst_element_set_state(pair.second, GST_STATE_NULL);
    gst_object_unref(pair.second);
  }
}

bool PipelineManager::load_config(const std::string &filepath) {
  std::ifstream file(filepath);
  if (!file.is_open()) {
    std::cerr << "Could not open the file:  " << filepath << std::endl;
    return false;
  }

  m_active_config = json::parse(file);

  for (auto &pipeline_config : m_active_config[json_keys::PIPELINES]) {
    std::string pipeline_id = pipeline_config[json_keys::ID];
    GstElement *pipeline = gst_pipeline_new(pipeline_id.c_str());

    GstElement *prev_element = nullptr;

    for (auto &element_config : pipeline_config[json_keys::ELEMENTS]) {
      std::string name = element_config[json_keys::NAME];

      GstElement *element =
          gst_element_factory_make(name.c_str(), name.c_str());
      if (!element) {
        std::cerr << "Failed to create element " << name << std::endl;
        continue;
      }

      if (element_config.contains(json_keys::PROPERTIES)) {
        for (auto &[key, value] :
             element_config[json_keys::PROPERTIES].items()) {
          std::string str_val;
          if (value.is_string())
            str_val = value.get<std::string>();
          else if (value.is_boolean())
            str_val =
                value.get<bool>() ? json_keys::TRUE_VAL : json_keys::FALSE_VAL;
          else if (value.is_number())
            str_val = std::to_string(value.get<double>());

          gst_util_set_object_arg(G_OBJECT(element), key.c_str(),
                                  str_val.c_str());
        }
      }

      gst_bin_add(GST_BIN(pipeline), element);

      if (prev_element) {
        if (element_config.contains(json_keys::LINK_CAPS)) {
          std::string caps_name = name + "_" + json_keys::CAPSFILTER;
          GstElement *capsfilter = gst_element_factory_make(
              json_keys::CAPSFILTER.c_str(), caps_name.c_str());
          gst_bin_add(GST_BIN(pipeline), capsfilter);

          std::string caps_string =
              element_config[json_keys::LINK_CAPS].get<std::string>();
          gst_util_set_object_arg(G_OBJECT(capsfilter), json_keys::CAPS.c_str(),
                                  caps_string.c_str());

          gst_element_link(prev_element, capsfilter);
          gst_element_link(capsfilter, element);
        } else {
          gst_element_link(prev_element, element);
        }
      }

      prev_element = element;
    }

    m_pipelines[pipeline_id] = pipeline;
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
  }
  return true;
}

std::string
PipelineManager::process_command(const std::string &command_string) {
  std::istringstream input_stream(command_string);
  std::vector<std::string> arguments;
  std::string token;
  while (input_stream >> token)
    arguments.push_back(token);

  if (arguments.empty())
    return "{\"error\": \"Empty command\"}";

  std::string action = arguments[idx_number::ACTION];
  if (action == commands::READ) {
    return handle_read_command(arguments);
  }

  if (action == commands::WRITE) {
    return handle_write_command(arguments);
  }

  return "{\"error\": \"Unrecognized command\"}";
}

void PipelineManager::sync_pipeline_states() {
  for (auto &pipeline_json : m_active_config[json_keys::PIPELINES]) {
    std::string pipeline_id = pipeline_json[json_keys::ID];
    auto pipeline_iterator = m_pipelines.find(pipeline_id);
    if (pipeline_iterator != m_pipelines.end()) {
      GstState state;
      gst_element_get_state(pipeline_iterator->second, &state, NULL, 0);
      pipeline_json[json_keys::STATE] = gst_element_state_get_name(state);
    }
  }
}

std::vector<std::string>
PipelineManager::parse_path(const std::string &target) {
  std::vector<std::string> path;
  std::stringstream ss(target);
  std::string item;
  while (std::getline(ss, item, '/')) {
    path.push_back(item);
  }
  return path;
}

json *PipelineManager::get_pipeline_config(const std::string &pipeline_id) {
  for (auto &pipeline : m_active_config[json_keys::PIPELINES]) {
    if (pipeline[json_keys::ID] == pipeline_id) {
      return &pipeline;
    }
  }
  return nullptr;
}

json *PipelineManager::get_element_config(json *pipeline_config,
                                          const std::string &element_id) {
  if (!pipeline_config || !pipeline_config->contains(json_keys::ELEMENTS))
    return nullptr;
  for (auto &element : (*pipeline_config)[json_keys::ELEMENTS]) {
    if (element[json_keys::NAME] == element_id) {
      return &element;
    }
  }
  return nullptr;
}

std::string
PipelineManager::execute_write_status(const std::string &pipeline_id,
                                      const std::string &value,
                                      json *target_pipeline) {
  auto pipeline_iterator = m_pipelines.find(pipeline_id);
  if (pipeline_iterator == m_pipelines.end())
    return "{\"error\": \"Pipeline not found\"}";

  if (value == commands::START) {
    gst_element_set_state(pipeline_iterator->second, GST_STATE_PLAYING);
    (*target_pipeline)[json_keys::STATE] = gst_states::PLAYING;
    return "{\"status\": \"OK\", \"message\": \"Pipeline started\"}";
  }

  if (value == commands::STOP) {
    gst_element_set_state(pipeline_iterator->second, GST_STATE_PAUSED);
    (*target_pipeline)[json_keys::STATE] = gst_states::PAUSED;
    return "{\"status\": \"OK\", \"message\": \"Pipeline stopped\"}";
  }

  return "{\"error\": \"Invalid status value\"}";
}

void PipelineManager::execute_write_property(const std::string &pipeline_id,
                                             const std::string &gst_element_id,
                                             const std::string &property_key,
                                             const std::string &value) {
  GstElement *element = gst_bin_get_by_name(GST_BIN(m_pipelines[pipeline_id]),
                                            gst_element_id.c_str());
  if (element) {
    gst_util_set_object_arg(G_OBJECT(element), property_key.c_str(),
                            value.c_str());
    gst_object_unref(element);
  }
}

std::string PipelineManager::execute_write(const std::vector<std::string> &path,
                                           const std::string &value) {
  std::vector<std::string> full_path = path;
  std::string pipeline_id = full_path[idx_number::PIPELINE];

  json *target_pipeline = get_pipeline_config(pipeline_id);
  if (!target_pipeline)
    return "{\"error\": \"Pipeline not found\"}";

  if (full_path.size() == arguments::PATH_SIZE_STATUS &&
      full_path[idx_number::ELEMENT] == "status") {
    return execute_write_status(pipeline_id, value, target_pipeline);
  }

  std::string element_id = full_path[idx_number::ELEMENT];
  json *target_element = get_element_config(target_pipeline, element_id);
  if (!target_element)
    return "{\"error\": \"Element not found\"}";

  if (full_path.size() > arguments::PATH_SIZE_STATUS &&
      full_path[idx_number::PROPERTIES] != json_keys::PROPERTIES &&
      full_path[idx_number::PROPERTIES] != json_keys::LINK_CAPS) {
    full_path.insert(full_path.begin() + idx_number::PROPERTIES,
                     json_keys::PROPERTIES);
  }

  json *current_node = target_element;
  for (size_t i = idx_number::PROPERTIES; i < full_path.size() - 1; ++i) {
    if (current_node->contains(full_path[i])) {
      current_node = &(*current_node)[full_path[i]];
    } else {
      (*current_node)[full_path[i]] = json::object();
      current_node = &(*current_node)[full_path[i]];
    }
  }

  std::string property_key = full_path.back();
  (*current_node)[property_key] = value;

  if (full_path[idx_number::PROPERTIES] == json_keys::PROPERTIES) {
    execute_write_property(pipeline_id, element_id, property_key, value);
  } else if (full_path[idx_number::PROPERTIES] == json_keys::LINK_CAPS) {
    execute_write_property(pipeline_id,
                           element_id + "_" + json_keys::CAPSFILTER,
                           json_keys::CAPS, value);
  }

  return "{\"status\": \"OK\", \"message\": \"Property modified\"}";
}

std::string PipelineManager::handle_read_command(
    const std::vector<std::string> &arguments) {
  sync_pipeline_states();

  if (arguments.size() == arguments::MIN_READ_ARGS)
    return m_active_config.dump(formatting::JSON_INDENT);
  if (arguments.size() != arguments::MAX_READ_ARGS)
    return "{\"error\": \"Invalid read format\"}";

  std::vector<std::string> path = parse_path(arguments[idx_number::PATH]);
  if (path.empty())
    return "{\"error\": \"Invalid read format\"}";

  json *current_node = get_pipeline_config(path[idx_number::PIPELINE]);
  if (!current_node)
    return "{\"error\": \"Pipeline not found\"}";
  if (path.size() == arguments::MIN_READ_ARGS)
    return current_node->dump(formatting::JSON_INDENT);

  if (current_node->contains(path[idx_number::ELEMENT]) &&
      path[idx_number::ELEMENT] != json_keys::ELEMENTS) {
    current_node = &(*current_node)[path[idx_number::ELEMENT]];
    for (size_t i = idx_number::PROPERTIES; i < path.size(); ++i) {
      if (current_node->contains(path[i]))
        current_node = &(*current_node)[path[i]];
      else
        return "{\"error\": \"Path not found\"}";
    }
  } else {
    current_node = get_element_config(current_node, path[idx_number::ELEMENT]);
    if (!current_node)
      return "{\"error\": \"Element not found\"}";

    if (path.size() > arguments::PATH_SIZE_STATUS &&
        path[idx_number::PROPERTIES] != json_keys::PROPERTIES &&
        path[idx_number::PROPERTIES] != json_keys::LINK_CAPS &&
        path[idx_number::PROPERTIES] != json_keys::NAME) {
      path.insert(path.begin() + idx_number::PROPERTIES, json_keys::PROPERTIES);
    }

    for (size_t i = idx_number::PROPERTIES; i < path.size(); ++i) {
      if (current_node->contains(path[i])) {
        current_node = &(*current_node)[path[i]];
      } else {
        return "{\"error\": \"Path not found\"}";
      }
    }
  }

  if (current_node->is_string())
    return current_node->get<std::string>();
  return current_node->dump(formatting::JSON_INDENT);
}

std::string PipelineManager::handle_write_command(
    const std::vector<std::string> &arguments) {
  if (arguments.size() < arguments::MIN_WRITE_ARGS)
    return "{\"error\": \"Invalid write format\"}";

  std::vector<std::string> path = parse_path(arguments[idx_number::PATH]);
  if (path.size() < arguments::MIN_PATH_VARS)
    return "{\"error\": \"Invalid path format\"}";

  std::string value = arguments[idx_number::VALUE];
  for (size_t i = idx_number::EXTRA_VALS; i < arguments.size(); ++i) {
    value += " " + arguments[i];
  }

  std::string result = execute_write(path, value);
  sync_pipeline_states();
  return result;
}
