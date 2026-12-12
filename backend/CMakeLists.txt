cmake_minimum_required(VERSION 3.16)

project(AWSTaskManagerBackend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(AWSSDK REQUIRED COMPONENTS dynamodb)

find_library(UUID_LIBRARY NAMES uuid REQUIRED)

add_library(dynamodb_service STATIC
    task-api/src/dynamodb_service.cpp
)

target_include_directories(dynamodb_service PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/task-api/include
    ${CMAKE_CURRENT_SOURCE_DIR}/common/include
    /opt/aws/include
)

target_link_libraries(dynamodb_service PUBLIC
    ${AWSSDK_LINK_LIBRARIES}
    ${UUID_LIBRARY}
)

target_compile_options(dynamodb_service PRIVATE
    -Wall
    -Wextra
)

add_executable(test_dynamodb
    tests/test_dynamodb.cpp
)

target_link_libraries(test_dynamodb PRIVATE
    dynamodb_service
)
