#pragma once
#include <cstddef>
#include <string>

namespace ipc {
const std::string ENDPOINT = "ipc:///tmp/spring_control.ipc";
const int TIMEOUT_MS = 3000;
const int ZMQ_THREADS = 1;
} // namespace ipc

namespace json_keys {
const std::string PIPELINES = "pipelines";
const std::string ELEMENTS = "elements";
const std::string PROPERTIES = "properties";
const std::string LINK_CAPS = "link_caps";
const std::string ID = "id";
const std::string NAME = "name";
const std::string STATE = "state";
const std::string CAPS = "caps";
const std::string CAPSFILTER = "capsfilter";
const std::string TRUE_VAL = "true";
const std::string FALSE_VAL = "false";
} // namespace json_keys

namespace idx_number {
enum JsonPathIndex : size_t { PIPELINE = 0, ELEMENT = 1, PROPERTIES = 2 };
const size_t ACTION = 0;
const size_t PATH = 1;
const size_t VALUE = 2;
const size_t EXTRA_VALS = 3;
} // namespace idx_number

namespace commands {
const std::string READ = "read";
const std::string WRITE = "write";
const std::string START = "start";
const std::string STOP = "stop";
} // namespace commands

namespace gst_states {
const std::string PLAYING = "PLAYING";
const std::string PAUSED = "PAUSED";
} // namespace gst_states

namespace arguments {
const size_t MIN_READ_ARGS = 1;
const size_t MAX_READ_ARGS = 2;
const size_t MIN_WRITE_ARGS = 3;
const size_t MIN_PATH_VARS = 2;
const size_t PATH_SIZE_STATUS = 2;
} // namespace arguments

namespace formatting {
const int JSON_INDENT = 2;
} // namespace formatting
