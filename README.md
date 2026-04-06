# Spring C++

`spring_cpp` is a unified declarative architecture designed to build, manage, and control GStreamer pipelines dynamically on the fly via JSON definitions and ZeroMQ Inter-Process Communication (IPC).

The project is split into two distinct binaries:
1. `spring`: The server daemon that reads a declarative JSON layout, programmatically instantiates the entire GStreamer pipeline (including automatic caps filtration), and manages the lifecycle in the background. 
2. `springctl`: A REST-like command-line client used to inspect the live JSON layout (`read`) and push patch-like modifications deep into the tree seamlessly (`write`).

## Requirements
* **GStreamer:** Used as the core multimedia framework.
* **ZeroMQ:** Handles the lightweight IPC requesting and replying between the `spring` server and the `springctl` client.
* **nlohmann/json:** Parses the configuration files and forms the declarative memory sync-tree.

## Build Instructions

You can build both executables using standard CMake commands:
```bash
mkdir -p build && cd build
cmake ..
make
```

## Configuration Layout (`config.json`)

Unlike standard GStreamer literal string parsers, `spring_cpp` pipelines are strictly generated from arrays of JSON components.

```json
{
  "pipelines": [
    {
      "id": "structured_pipeline",
      "elements": [
        {
          "name": "videotestsrc",
          "properties": {
            "is-live": true,
            "pattern": 1
          },
          "link_caps": "video/x-raw, format=I420, width=640, height=480, framerate=30/1"
        },
        {
          "name": "jpegenc",
          "properties": {
            "quality": 50
          }
        },
        {
          "name": "fakesink",
          "properties": {
            "dump": false,
            "sync": false
          }
        }
      ]
    }
  ]
}
```

> **Note on `link_caps`:** When the server encounters a `link_caps` string inside an element dictionary, it automatically instantiates and interleaves a hidden `capsfilter` before that element, using the literal caps string to enforce media format boundaries and renegotiations.

## Usage

### 1. Starting the Server (`spring`)
The server takes a single argument: the path to your JSON configuration file.
```bash
./build/spring config.json
```
The server will start, assemble the pipelines block-by-block, transition them to the `PLAYING` state, keep the JSON tree live in memory, and listen on `ipc:///tmp/spring_control.ipc`.

### 2. Controlling Pipelines (`springctl`)
The `springctl` client accepts two primary interactions mapping entirely against the internal JSON hierarchy: `read` and `write`.

#### Read Command
The `read` command allows you to inspect the synchronized JSON tree that is actively running on the backend. This returns the exact state of what was dispatched, supplemented with global live parameters like the `state` of the pipeline.

- **Dump everything:**
  ```bash
  ./build/springctl read
  ```
- **Inspect a specific pipeline:**
  ```bash
  ./build/springctl read structured_pipeline
  ```
- **Inspect a specific element within a pipeline:**
  ```bash
  ./build/springctl read structured_pipeline/videotestsrc
  ```
- **Read a deeply nested value natively:**
  ```bash
  ./build/springctl read structured_pipeline/videotestsrc/link_caps
  ```

#### Write Command
The `write` command operates as a path-based patch interface. It navigates across paths delimited by slashes (`/`), modifies the live JSON tree array, and actively forces those changes down into the matching GStreamer core blocks (and automatically-generated `capsfilter`s) on the fly. 

Regardless of whether argument values contain spaces or extra slashes, the `spring_cpp` parser absorbs everything systematically. 

- **Pause or Resume a pipeline (`status` variable):**
  ```bash
  # Pauses execution natively
  ./build/springctl write structured_pipeline/status/stop
  
  # Resumes execution
  ./build/springctl write structured_pipeline/status/start
  ```
- **Modify an element:**
  ```bash
  # Dynamically modifies the videotestsrc pattern
  ./build/springctl write structured_pipeline/videotestsrc/pattern 2
  ```
- **Modify `link_caps` string directly:**
  ```bash
  # Forces the generated videotestsrc_capsfilter to renegotiate its framerate downstream on the fly
  ./build/springctl write structured_pipeline/videotestsrc/link_caps "video/x-raw, format=YUY2, framerate=60/1"
  ```
