#pragma once

#include <aws/dynamodb/DynamoDBClient.h>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

class DynamoDBService {
public:
    explicit DynamoDBService(
        const std::string& tableName,
        const std::string& region
    );

    bool createTask(const nlohmann::json& task);

    std::optional<nlohmann::json> getTask(
        const std::string& taskId, const std::string& ownerId
    );

    nlohmann::json listTasks(const std::string& ownerId, const std::string& cursor = "");

    std::optional<nlohmann::json> updateTask(
        const std::string& taskId, const std::string& ownerId,
        const nlohmann::json& updates
    );

    std::optional<nlohmann::json> deleteTask(const std::string& taskId, const std::string& ownerId);

    bool completeTask(const std::string& taskId, const std::string& ownerId);

private:
    std::string tableName_;
    Aws::DynamoDB::DynamoDBClient client_;
};
