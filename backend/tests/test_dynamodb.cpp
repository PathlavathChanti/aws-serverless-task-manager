#include <aws/core/Aws.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <chrono>

#include "dynamodb_service.hpp"
#include "utils.hpp"
#include "config.hpp"

using json = nlohmann::json;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    std::cout << "[PASS] " << message << '\n';
}

int main() {
    Aws::SDKOptions options;
    Aws::InitAPI(options);

    int exitCode = 0;

    {
        try {
            DynamoDBService db(
                config::get("TASKS_TABLE", "Tasks"),
                config::get("AWS_REGION", "ap-south-1")
            );

            std::string taskId = utils::generateUUID();
            std::string timestamp = utils::currentTimestamp();
            const std::string owner = "integration-" + utils::generateUUID();
            const std::string stranger = "integration-" + utils::generateUUID();

            json task = {
                {"taskId", taskId},
                {"ownerId", owner},
                {"title", "DynamoDB Integration Test"},
                {"description", "Testing C++ AWS SDK"},
                {"priority", "HIGH"},
                {"status", "PENDING"},
                {"createdAt", timestamp},
                {"updatedAt", timestamp}
            };

            std::cout << "Test task ID: " << taskId << '\n';

            try {
                require(
                    db.createTask(task),
                    "Create task"
                );

                require(
                    !db.createTask(task),
                    "Prevent duplicate task"
                );

                auto retrieved = db.getTask(taskId, owner);

                require(
                    retrieved.has_value(),
                    "Retrieve task"
                );

                std::cout << retrieved->dump(4) << '\n';

                require(
                    db.updateTask(taskId, owner, {
                        {"title", "Updated integration test"},
                        {"priority", "MEDIUM"}
                    }).has_value(),
                    "Update task"
                );

                auto updated = db.getTask(taskId, owner);

                require(
                    updated.has_value() &&
                    updated->at("priority") == "MEDIUM",
                    "Verify updated task"
                );

                require(
                    db.completeTask(taskId, owner),
                    "Complete task"
                );

                auto completed = db.getTask(taskId, owner);

                require(
                    completed.has_value() &&
                    completed->at("status") == "COMPLETED",
                    "Verify completed status"
                );

                require(!db.getTask(taskId, stranger), "Cross-owner read denied");
                require(!db.updateTask(taskId, stranger, {{"title", "Forbidden"}}), "Cross-owner update denied");
                require(!db.deleteTask(taskId, stranger), "Cross-owner delete denied");
                require(db.listTasks(stranger)["tasks"].empty(), "Cross-owner list empty");
                bool found = false;
                // GSI visibility is eventually consistent.
                for (int retry = 0; retry < 20 && !found; ++retry) {
                    const auto page = db.listTasks(owner);
                    for (const auto& item : page["tasks"])
                        if (item.value("taskId", "") == taskId) found = true;
                    if (!found) std::this_thread::sleep_for(std::chrono::milliseconds(500));
                }

                require(found, "List tasks");

                require(
                    db.deleteTask(taskId, owner).has_value(),
                    "Delete task"
                );

                require(
                    !db.getTask(taskId, owner).has_value(),
                    "Verify task deletion"
                );

                require(
                    !db.updateTask(taskId, owner, {
                        {"title", "Missing task"}
                    }),
                    "Prevent update of missing task"
                );

                std::cout
                    << "\nAll DynamoDB integration tests passed!\n";

            } catch (...) {
                try {
                    db.deleteTask(taskId, owner);
                } catch (...) {
                    std::cerr
                        << "Cleanup failed for task: "
                        << taskId << '\n';
                }
                throw;
            }

        } catch (const std::exception& error) {
            std::cerr << "[FAIL] " << error.what() << '\n';
            exitCode = 1;
        }
    }

    Aws::ShutdownAPI(options);
    return exitCode;
}
