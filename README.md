# spring-cpp



## Getting started

To make it easy for you to get started with GitLab, here's a list of recommended next steps.

Already a pro? Just edit this README.md and make it your own. Want to make it easy? [Use the template at the bottom](#editing-this-readme)!

## Add your files

* [Create](https://docs.gitlab.com/user/project/repository/web_editor/#create-a-file) or [upload](https://docs.gitlab.com/user/project/repository/web_editor/#upload-a-file) files
* [Add files using the command line](https://docs.gitlab.com/topics/git/add_files/#add-files-to-a-git-repository) or push an existing Git repository with the following command:

```
cd existing_repo
git remote add origin https://gitlab.com/ulisesumansky/spring-cpp.git
git branch -M main
git push -uf origin main
```

## Integrate with your tools

* [Set up project integrations](https://gitlab.com/ulisesumansky/spring-cpp/-/settings/integrations)

## Collaborate with your team

* [Invite team members and collaborators](https://docs.gitlab.com/user/project/members/)
* [Create a new merge request](https://docs.gitlab.com/user/project/merge_requests/creating_merge_requests/)
* [Automatically close issues from merge requests](https://docs.gitlab.com/user/project/issues/managing_issues/#closing-issues-automatically)
* [Enable merge request approvals](https://docs.gitlab.com/user/project/merge_requests/approvals/)
* [Set auto-merge](https://docs.gitlab.com/user/project/merge_requests/auto_merge/)

## Test and Deploy

Use the built-in continuous integration in GitLab.

* [Get started with GitLab CI/CD](https://docs.gitlab.com/ci/quick_start/)
* [Analyze your code for known vulnerabilities with Static Application Security Testing (SAST)](https://docs.gitlab.com/user/application_security/sast/)
* [Deploy to Kubernetes, Amazon EC2, or Amazon ECS using Auto Deploy](https://docs.gitlab.com/topics/autodevops/requirements/)
* [Use pull-based deployments for improved Kubernetes management](https://docs.gitlab.com/user/clusters/agent/)
* [Set up protected environments](https://docs.gitlab.com/ci/environments/protected_environments/)

***

# Editing this README

When you're ready to make this README your own, just edit this file and use the handy template below (or feel free to structure it however you want - this is just a starting point!). Thanks to [makeareadme.com](https://www.makeareadme.com/) for this template.

## Suggestions for a good README

Every project is different, so consider which of these sections apply to yours. The sections used in the template are suggestions for most open source projects. Also keep in mind that while a README can be too long and detailed, too long is better than too short. If you think your README is too long, consider utilizing another form of documentation rather than cutting out information.

## Name
Choose a self-explaining name for your project.

## Description
Let people know what your project can do specifically. Provide context and add a link to any reference visitors might be unfamiliar with. A list of Features or a Background subsection can also be added here. If there are alternatives to your project, this is a good place to list differentiating factors.

## Badges
On some READMEs, you may see small images that convey metadata, such as whether or not all the tests are passing for the project. You can use Shields to add some to your README. Many services also have instructions for adding a badge.

## Visuals
Depending on what you are making, it can be a good idea to include screenshots or even a video (you'll frequently see GIFs rather than actual videos). Tools like ttygif can help, but check out Asciinema for a more sophisticated method.

## Installation
Within a particular ecosystem, there may be a common way of installing things, such as using Yarn, NuGet, or Homebrew. However, consider the possibility that whoever is reading your README is a novice and would like more guidance. Listing specific steps helps remove ambiguity and gets people to using your project as quickly as possible. If it only runs in a specific context like a particular programming language version or operating system or has dependencies that have to be installed manually, also add a Requirements subsection.

## Usage
Use examples liberally, and show the expected output if you can. It's helpful to have inline the smallest example of usage that you can demonstrate, while providing links to more sophisticated examples if they are too long to reasonably include in the README.

## Support
Tell people where they can go to for help. It can be any combination of an issue tracker, a chat room, an email address, etc.

## Roadmap
If you have ideas for releases in the future, it is a good idea to list them in the README.

## Contributing
State if you are open to contributions and what your requirements are for accepting them.

For people who want to make changes to your project, it's helpful to have some documentation on how to get started. Perhaps there is a script that they should run or some environment variables that they need to set. Make these steps explicit. These instructions could also be useful to your future self.

You can also document commands to lint the code or run tests. These steps help to ensure high code quality and reduce the likelihood that the changes inadvertently break something. Having instructions for running tests is especially helpful if it requires external setup, such as starting a Selenium server for testing in a browser.

## Authors and acknowledgment
Show your appreciation to those who have contributed to the project.

## License
For open source projects, say how it is licensed.

## Project status
If you have run out of energy or time for your project, put a note at the top of the README saying that development has slowed down or stopped completely. Someone may choose to fork your project or volunteer to step in as a maintainer or owner, allowing your project to keep going. You can also make an explicit request for maintainers.
=======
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
