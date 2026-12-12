#include <aws/core/Aws.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>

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

            json task = {
                {"taskId", taskId},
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

                auto retrieved = db.getTask(taskId);

                require(
                    retrieved.has_value(),
                    "Retrieve task"
                );

                std::cout << retrieved->dump(4) << '\n';

                require(
                    db.updateTask(taskId, {
                        {"title", "Updated integration test"},
                        {"priority", "MEDIUM"}
                    }),
                    "Update task"
                );

                auto updated = db.getTask(taskId);

                require(
                    updated.has_value() &&
                    updated->at("priority") == "MEDIUM",
                    "Verify updated task"
                );

                require(
                    db.completeTask(taskId),
                    "Complete task"
                );

                auto completed = db.getTask(taskId);

                require(
                    completed.has_value() &&
                    completed->at("status") == "COMPLETED",
                    "Verify completed status"
                );

                auto tasks = db.listTasks();
                bool found = false;

                for (const auto& item : tasks) {
                    if (item.value("taskId", "") == taskId) {
                        found = true;
                        break;
                    }
                }

                require(found, "List tasks");

                require(
                    db.deleteTask(taskId),
                    "Delete task"
                );

                require(
                    !db.getTask(taskId).has_value(),
                    "Verify task deletion"
                );

                require(
                    !db.updateTask(taskId, {
                        {"title", "Missing task"}
                    }),
                    "Prevent update of missing task"
                );

                std::cout
                    << "\nAll DynamoDB integration tests passed!\n";

            } catch (...) {
                try {
                    db.deleteTask(taskId);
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
