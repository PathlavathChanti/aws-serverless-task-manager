#include "task_manager.hpp"

#include <iostream>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <filesystem>
#include <uuid/uuid.h>

using json = nlohmann::json;

TaskManager::TaskManager(const std::string& path)
    : filePath(path) {

    loadTasks();
}

std::string TaskManager::generateId() const {

    uuid_t id;
    char result[37];

    uuid_generate_random(id);
    uuid_unparse_lower(id, result);

    return std::string(result);
}

std::string TaskManager::getTimestamp() const {

    auto now = std::chrono::system_clock::now();

    std::time_t time =
        std::chrono::system_clock::to_time_t(now);

    std::ostringstream output;

    output << std::put_time(
        std::gmtime(&time),
        "%Y-%m-%dT%H:%M:%SZ"
    );

    return output.str();
}

void TaskManager::loadTasks() {

    if (!std::filesystem::exists(filePath)) {
        return;
    }

    std::ifstream file(filePath);

    if (!file) {
        throw std::runtime_error(
            "Unable to open task storage."
        );
    }

    json data;
    file >> data;

    tasks = data.get<std::vector<Task>>();
}

void TaskManager::saveTasks() const {

    json data = tasks;

    std::ofstream file(filePath);

    if (!file) {
        throw std::runtime_error(
            "Unable to save tasks."
        );
    }

    file << data.dump(4);
    file.close();

    if (!file) {
        throw std::runtime_error(
            "Task storage write failed."
        );
    }
}

void TaskManager::createTask(
    const std::string& title,
    const std::string& description,
    const std::string& priority
) {

    if (title.find_first_not_of(" \t\r\n")
        == std::string::npos) {

        throw std::invalid_argument(
            "Title cannot be empty."
        );
    }

    if (priority != "LOW" &&
        priority != "MEDIUM" &&
        priority != "HIGH") {

        throw std::invalid_argument(
            "Invalid priority."
        );
    }

    Task task;

    task.taskId = generateId();
    task.title = title;
    task.description = description;
    task.priority = priority;
    task.status = "PENDING";
    task.createdAt = getTimestamp();
    task.updatedAt = task.createdAt;

    tasks.push_back(task);

    saveTasks();

    std::cout << "\nTask created successfully!\n";
    std::cout << "Task ID: " << task.taskId << "\n";
}

void TaskManager::viewTasks() const {

    if (tasks.empty()) {

        std::cout << "\nNo tasks available.\n";
        return;
    }

    for (const auto& task : tasks) {

        json data = task;

        std::cout << data.dump(4) << "\n";
    }
}

void TaskManager::searchTask(
    const std::string& taskId
) const {

    for (const auto& task : tasks) {

        if (task.taskId == taskId) {

            json data = task;

            std::cout << data.dump(4) << "\n";

            return;
        }
    }

    std::cout << "\nTask not found.\n";
}

void TaskManager::updateTask(
    const std::string& taskId,
    const std::string& title,
    const std::string& description,
    const std::string& priority
) {

    if (title.find_first_not_of(" \t\r\n")
        == std::string::npos) {

        throw std::invalid_argument(
            "Title cannot be empty."
        );
    }

    if (priority != "LOW" &&
        priority != "MEDIUM" &&
        priority != "HIGH") {

        throw std::invalid_argument(
            "Invalid priority."
        );
    }

    for (auto& task : tasks) {

        if (task.taskId == taskId) {

            task.title = title;
            task.description = description;
            task.priority = priority;
            task.updatedAt = getTimestamp();

            saveTasks();

            std::cout << "\nTask updated successfully!\n";

            return;
        }
    }

    std::cout << "\nTask not found.\n";
}

void TaskManager::deleteTask(
    const std::string& taskId
) {

    auto it = std::find_if(
        tasks.begin(),
        tasks.end(),

        [&](const Task& task) {

            return task.taskId == taskId;
        }
    );

    if (it == tasks.end()) {

        std::cout << "\nTask not found.\n";
        return;
    }

    tasks.erase(it);

    saveTasks();

    std::cout << "\nTask deleted successfully!\n";
}

void TaskManager::completeTask(
    const std::string& taskId
) {

    for (auto& task : tasks) {

        if (task.taskId == taskId) {

            task.status = "COMPLETED";
            task.updatedAt = getTimestamp();

            saveTasks();

            std::cout << "\nTask completed successfully!\n";

            return;
        }
    }

    std::cout << "\nTask not found.\n";
}