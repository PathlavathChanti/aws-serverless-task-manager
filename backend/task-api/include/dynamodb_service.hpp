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
        const std::string& taskId
    );

    nlohmann::json listTasks();

    bool updateTask(
        const std::string& taskId,
        const nlohmann::json& updates
    );

    bool deleteTask(const std::string& taskId);

    bool completeTask(const std::string& taskId);

private:
    std::string tableName_;
    Aws::DynamoDB::DynamoDBClient client_;
};
