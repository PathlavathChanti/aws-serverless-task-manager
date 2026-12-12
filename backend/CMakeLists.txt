cmake_minimum_required(VERSION 3.16)

project(AWSTaskManagerBackend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(AWSSDK REQUIRED COMPONENTS
    dynamodb
    eventbridge
)

find_package(aws-lambda-runtime REQUIRED)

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

add_library(task_service STATIC
    task-api/src/task_service.cpp
)

target_link_libraries(task_service PUBLIC
    dynamodb_service
    event_service
)

add_executable(task-api
    task-api/src/main.cpp
)

target_link_libraries(task-api PRIVATE
    task_service
    AWS::aws-lambda-runtime
)

target_compile_options(task-api PRIVATE
    -Wall
    -Wextra
)

aws_lambda_package_target(task-api)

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
