cmake_minimum_required(VERSION 3.16)

project(AWSTaskManagerBackend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(AWSSDK REQUIRED COMPONENTS
    dynamodb
    eventbridge
)

find_library(UUID_LIBRARY NAMES uuid REQUIRED)

add_library(dynamodb_service STATIC
    task-api/src/dynamodb_service.cpp
)

add_library(event_service STATIC
    task-api/src/event_service.cpp
)

foreach(target dynamodb_service event_service)

    target_include_directories(${target} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/task-api/include
        ${CMAKE_CURRENT_SOURCE_DIR}/common/include
        /opt/aws/include
    )

    target_link_libraries(${target} PUBLIC
        ${AWSSDK_LINK_LIBRARIES}
        ${UUID_LIBRARY}
    )

    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
    )

endforeach()

add_executable(test_dynamodb
    tests/test_dynamodb.cpp
)

target_link_libraries(test_dynamodb PRIVATE
    dynamodb_service
)

add_executable(test_event_service
    tests/test_event_service.cpp
)

target_link_libraries(test_event_service PRIVATE
    event_service
)

enable_testing()

add_test(
    NAME EventServiceValidation
    COMMAND test_event_service
)
