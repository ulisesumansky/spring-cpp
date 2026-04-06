cmake_minimum_required(VERSION 3.10)
project(spring VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)

# IMPORTED_TARGET forces CMake to extract header paths (-I) from the Conda environment
pkg_check_modules(GST REQUIRED IMPORTED_TARGET gstreamer-1.0 gobject-2.0 glib-2.0)
pkg_check_modules(ZMQ REQUIRED IMPORTED_TARGET libzmq)
pkg_check_modules(GTEST IMPORTED_TARGET gtest gtest_main)

# JSON uses its native CMake target provided by conda-forge
find_package(nlohmann_json REQUIRED)

# Define executable with source files inside src/
add_executable(spring
    src/spring.cpp
    src/pipeline_manager.cpp
    src/server.cpp
)

add_executable(springctl
    src/springctl.cpp
    src/client.cpp
)

# Tell CMake where your local .hpp files are located
target_include_directories(spring PRIVATE include)
target_include_directories(springctl PRIVATE include)

# Link official targets. This automatically injects headers and libraries.
target_link_libraries(spring PRIVATE
    PkgConfig::GST
    PkgConfig::ZMQ
    nlohmann_json::nlohmann_json
    Threads::Threads
)

target_link_libraries(springctl PRIVATE
    PkgConfig::ZMQ
)

if(GTEST_FOUND)
add_executable(run_tests
    tests/test_pipeline_manager.cpp
    src/pipeline_manager.cpp
)
target_include_directories(run_tests PRIVATE include)

target_link_libraries(run_tests PRIVATE
    PkgConfig::GST
    PkgConfig::GTEST
    nlohmann_json::nlohmann_json
)
endif()
