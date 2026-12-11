cmake_minimum_required(VERSION 3.16)

project(AWSServerlessTaskManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json REQUIRED)

find_library(UUID_LIBRARY NAMES uuid REQUIRED)

add_executable(
    task-manager
    src/task-api/main.cpp
    src/task-api/task.cpp
    src/task-api/task_manager.cpp
)

target_link_libraries(
    task-manager
    PRIVATE
    nlohmann_json::nlohmann_json
    ${UUID_LIBRARY}
)

target_compile_options(
    task-manager
    PRIVATE
    -Wall
    -Wextra
)