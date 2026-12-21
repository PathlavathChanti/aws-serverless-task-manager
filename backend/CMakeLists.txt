cmake_minimum_required(VERSION 3.16)

project(AWSTaskManagerBackend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(AWSSDK REQUIRED COMPONENTS
    dynamodb
    eventbridge
    s3
)

find_package(aws-lambda-runtime REQUIRED)

find_library(UUID_LIBRARY NAMES uuid REQUIRED)

# DynamoDB service

add_library(dynamodb_service STATIC
    task-api/src/dynamodb_service.cpp
)

# EventBridge service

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

# Task business logic

add_library(task_service STATIC
    task-api/src/task_service.cpp
)

target_link_libraries(task_service PUBLIC
    dynamodb_service
    event_service
)

# Lambda 1: Task API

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

# S3 audit service

add_library(audit_service STATIC
    event-processor/src/audit_service.cpp
)

target_include_directories(audit_service PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/event-processor/include
    ${CMAKE_CURRENT_SOURCE_DIR}/common/include
    /opt/aws/include
)

target_link_libraries(audit_service PUBLIC
    ${AWSSDK_LINK_LIBRARIES}
)

target_compile_options(audit_service PRIVATE
    -Wall
    -Wextra
)

# Lambda 2: Event Processor

add_executable(event-processor
    event-processor/src/main.cpp
)

target_link_libraries(event-processor PRIVATE
    audit_service
    AWS::aws-lambda-runtime
)

target_compile_options(event-processor PRIVATE
    -Wall
    -Wextra
)

aws_lambda_package_target(event-processor)

# DynamoDB integration test

add_executable(test_dynamodb
    tests/test_dynamodb.cpp
)

target_link_libraries(test_dynamodb PRIVATE
    dynamodb_service
)

# EventBridge validation test

add_executable(test_event_service
    tests/test_event_service.cpp
)

target_link_libraries(test_event_service PRIVATE
    event_service
)

# Audit record validation test

add_executable(test_audit_record
    tests/test_audit_record.cpp
)

target_include_directories(test_audit_record PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/event-processor/include
    /opt/aws/include
)

enable_testing()

add_test(
    NAME EventServiceValidation
    COMMAND test_event_service
)

add_test(
    NAME AuditRecordValidation
    COMMAND test_audit_record
)

# Offline, fail-closed authentication context validation
add_executable(test_task_identity tests/test_task_identity.cpp)
target_include_directories(test_task_identity PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/task-api/include
    /opt/aws/include
)
add_test(NAME TaskIdentityValidation COMMAND test_task_identity)
