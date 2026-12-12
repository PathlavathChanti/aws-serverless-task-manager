#include "task_service.hpp"
#include "response.hpp"
#include "utils.hpp"
#include "logger.hpp"

#include <stdexcept>
#include <set>

using json = nlohmann::json;

TaskService::TaskService(
    DynamoDBService& database,
    EventService& events
)
    : database_(database),
      events_(events) {}

void TaskService::validatePriority(
    const std::string& priority
) {
    if (priority != "LOW" &&
        priority != "MEDIUM" &&
        priority != "HIGH") {

        throw std::invalid_argument(
            "Priority must be LOW, MEDIUM or HIGH"
        );
    }
}

void TaskService::validateStatus(
    const std::string& status
) {
    if (status != "PENDING" &&
        status != "IN_PROGRESS" &&
        status != "COMPLETED") {

        throw std::invalid_argument(
            "Invalid task status"
        );
    }
}

// CREATE TASK
json TaskService::createTask(const json& input) {

    if (!input.is_object() ||
        !input.contains("title") ||
        !input["title"].is_string()) {

        throw std::invalid_argument(
            "A valid title is required"
        );
    }

    const std::set<std::string> allowed = {
        "title", "description", "priority"
    };

    for (auto it = input.begin();
         it != input.end(); ++it) {

        if (!allowed.count(it.key()) ||
            !it.value().is_string()) {
            throw std::invalid_argument(
                "Invalid task attribute: " + it.key()
            );
        }
    }

    std::string title =
        input["title"].get<std::string>();

    if (title.empty() || title.size() > 200 ||
        title.find_first_not_of(" \t\r\n")
            == std::string::npos) {
        throw std::invalid_argument(
            "Title must contain 1 to 200 characters"
        );
    }

    std::string description =
        input.value("description", "");

    if (description.size() > 5000) {
        throw std::invalid_argument(
            "Description is too long"
        );
    }

    std::string priority =
        input.value("priority", "MEDIUM");

    validatePriority(priority);

    std::string timestamp =
        utils::currentTimestamp();

    json task = {
        {"taskId", utils::generateUUID()},
        {"title", title},
        {"description", description},
        {"priority", priority},
        {"status", "PENDING"},
        {"createdAt", timestamp},
        {"updatedAt", timestamp}
    };

    if (!database_.createTask(task)) {
        return response::error(
            409, "Task already exists"
        );
    }

    bool eventPublished =
        events_.taskCreated(task);

    return response::make(201, {
        {"success", true},
        {"message", "Task created successfully"},
        {"eventPublished", eventPublished},
        {"task", task}
    });
}

// GET TASK
json TaskService::getTask(
    const std::string& taskId
) {
    auto task = database_.getTask(taskId);

    if (!task.has_value()) {
        return response::error(
            404, "Task not found"
        );
    }

    return response::make(200, {
        {"success", true},
        {"task", task.value()}
    });
}

// LIST TASKS
json TaskService::listTasks() {

    auto tasks = database_.listTasks();

    return response::make(200, {
        {"success", true},
        {"count", tasks.size()},
        {"tasks", tasks}
    });
}

// UPDATE TASK
json TaskService::updateTask(
    const std::string& taskId,
    const json& input
) {
    if (!input.is_object() || input.empty()) {
        throw std::invalid_argument(
            "Update data is required"
        );
    }

    const std::set<std::string> allowed = {
        "title", "description", "priority", "status"
    };

    for (auto it = input.begin();
         it != input.end(); ++it) {

        if (!allowed.count(it.key()) ||
            !it.value().is_string()) {
            throw std::invalid_argument(
                "Invalid update attribute: " + it.key()
            );
        }
    }

    if (input.contains("title")) {
        std::string title =
            input["title"].get<std::string>();

        if (title.empty() || title.size() > 200 ||
            title.find_first_not_of(" \t\r\n")
                == std::string::npos) {
            throw std::invalid_argument(
                "Invalid title"
            );
        }
    }

    if (input.contains("description") &&
        input["description"].get<std::string>().size()
            > 5000) {
        throw std::invalid_argument(
            "Description is too long"
        );
    }

    if (input.contains("priority")) {
        validatePriority(
            input["priority"].get<std::string>()
        );
    }

    if (input.contains("status")) {
        validateStatus(
            input["status"].get<std::string>()
        );
    }

    auto previous = database_.getTask(taskId);

    if (!previous.has_value()) {
        return response::error(
            404, "Task not found"
        );
    }

    if (!database_.updateTask(taskId, input)) {
        return response::error(
            404, "Task not found"
        );
    }

    auto updated = database_.getTask(taskId);

    if (!updated.has_value()) {
        return response::error(
            409, "Task changed concurrently"
        );
    }

    bool completed =
        input.value("status", "") == "COMPLETED" &&
        previous->value("status", "") != "COMPLETED";

    bool eventPublished;

    if (completed) {
        eventPublished =
            events_.taskCompleted(updated.value());
    } else {
        eventPublished =
            events_.taskUpdated(updated.value());
    }

    return response::make(200, {
        {"success", true},
        {"message", "Task updated successfully"},
        {"eventPublished", eventPublished},
        {"task", updated.value()}
    });
}

// DELETE TASK
json TaskService::deleteTask(
    const std::string& taskId
) {
    auto task = database_.getTask(taskId);

    if (!task.has_value()) {
        return response::error(
            404, "Task not found"
        );
    }

    if (!database_.deleteTask(taskId)) {
        return response::error(
            404, "Task not found"
        );
    }

    bool eventPublished =
        events_.taskDeleted(task.value());

    return response::make(200, {
        {"success", true},
        {"message", "Task deleted successfully"},
        {"eventPublished", eventPublished},
        {"taskId", taskId}
    });
}
