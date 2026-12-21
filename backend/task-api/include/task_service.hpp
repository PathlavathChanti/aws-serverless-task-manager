#pragma once

#include "dynamodb_service.hpp"
#include "event_service.hpp"

#include <nlohmann/json.hpp>
#include <string>

class TaskService {
public:
    TaskService(
        DynamoDBService& database,
        EventService& events
    );

    nlohmann::json createTask(
        const nlohmann::json& input, const std::string& ownerId
    );

    nlohmann::json getTask(
        const std::string& taskId, const std::string& ownerId
    );

    nlohmann::json listTasks(const std::string& ownerId, const std::string& cursor = "");

    nlohmann::json updateTask(
        const std::string& taskId,
        const nlohmann::json& input, const std::string& ownerId
    );

    nlohmann::json deleteTask(
        const std::string& taskId, const std::string& ownerId
    );

private:
    DynamoDBService& database_;
    EventService& events_;

    void validatePriority(
        const std::string& priority
    );

    void validateStatus(
        const std::string& status
    );
};
