#include <aws/core/Aws.h>
#include <iostream>
#include <stdexcept>
#include <nlohmann/json.hpp>

#include "event_service.hpp"

using json = nlohmann::json;

int main() {
    Aws::SDKOptions options;
    Aws::InitAPI(options);

    int exitCode = 0;

    {
        try {
            EventService service(
                "task-manager-event-bus",
                "ap-south-1"
            );

            bool invalidEventRejected = false;
            bool invalidTaskRejected = false;

            try {
                service.publishEvent(
                    "InvalidEvent",
                    json{{"taskId", "TEST-001"}}
                );
            } catch (const std::invalid_argument&) {
                invalidEventRejected = true;
            }

            if (!invalidEventRejected) {
                throw std::runtime_error(
                    "Invalid event type was accepted"
                );
            }

            std::cout
                << "[PASS] Invalid event type rejected\n";

            try {
                service.publishEvent(
                    "TaskCreated",
                    json{{"title", "Missing task ID"}}
                );
            } catch (const std::invalid_argument&) {
                invalidTaskRejected = true;
            }

            if (!invalidTaskRejected) {
                throw std::runtime_error(
                    "Invalid task was accepted"
                );
            }

            std::cout
                << "[PASS] Missing taskId rejected\n";

            std::cout
                << "All offline EventBridge tests passed!\n";

        } catch (const std::exception& error) {
            std::cerr
                << "[FAIL] " << error.what() << '\n';

            exitCode = 1;
        }
    }

    Aws::ShutdownAPI(options);
    return exitCode;
}
