#include "dynamodb_service.hpp"
#include "utils.hpp"
#include "logger.hpp"

#include <aws/core/client/ClientConfiguration.h>
#include <aws/dynamodb/model/PutItemRequest.h>
#include <aws/dynamodb/model/GetItemRequest.h>
#include <aws/dynamodb/model/ScanRequest.h>
#include <aws/dynamodb/model/UpdateItemRequest.h>
#include <aws/dynamodb/model/DeleteItemRequest.h>

#include <stdexcept>
#include <set>

using namespace Aws::DynamoDB::Model;
using json = nlohmann::json;

namespace {

Aws::Client::ClientConfiguration makeConfig(
    const std::string& region
) {
    Aws::Client::ClientConfiguration config;
    config.region = region.c_str();
    return config;
}

AttributeValue stringValue(const std::string& value) {
    AttributeValue attribute;
    attribute.SetS(value.c_str());
    return attribute;
}

json itemToJson(
    const Aws::Map<Aws::String, AttributeValue>& item
) {
    json result = json::object();

    for (const auto& entry : item) {
        result[entry.first.c_str()] =
            std::string(entry.second.GetS().c_str());
    }

    return result;
}

template<typename Error>
void throwDatabaseError(const Error& error) {
    std::string message = error.GetMessage().c_str();
    logger::error(message);
    throw std::runtime_error(message);
}

}

DynamoDBService::DynamoDBService(
    const std::string& tableName,
    const std::string& region
)
    : tableName_(tableName),
      client_(makeConfig(region)) {
    logger::info("DynamoDB service initialized");
}

// CREATE TASK
bool DynamoDBService::createTask(const json& task) {
    PutItemRequest request;
    request.SetTableName(tableName_.c_str());

    for (auto it = task.begin(); it != task.end(); ++it) {
        if (!it.value().is_string()) {
            throw std::invalid_argument(
                "Task attributes must be strings"
            );
        }

        request.AddItem(
            it.key().c_str(),
            stringValue(it.value().get<std::string>())
        );
    }

    request.SetConditionExpression(
        "attribute_not_exists(taskId)"
    );

    auto outcome = client_.PutItem(request);

    if (!outcome.IsSuccess()) {
        if (outcome.GetError().GetExceptionName()
            == "ConditionalCheckFailedException") {
            return false;
        }

        throwDatabaseError(outcome.GetError());
    }

    logger::info("Task created successfully");
    return true;
}

// GET TASK
std::optional<json> DynamoDBService::getTask(
    const std::string& taskId
) {
    GetItemRequest request;
    request.SetTableName(tableName_.c_str());
    request.AddKey("taskId", stringValue(taskId));
    request.SetConsistentRead(true);

    auto outcome = client_.GetItem(request);

    if (!outcome.IsSuccess()) {
        throwDatabaseError(outcome.GetError());
    }

    const auto& item = outcome.GetResult().GetItem();

    if (item.empty()) {
        return std::nullopt;
    }

    return itemToJson(item);
}

// LIST TASKS WITH PAGINATION
json DynamoDBService::listTasks() {
    ScanRequest request;
    request.SetTableName(tableName_.c_str());

    json tasks = json::array();

    do {
        auto outcome = client_.Scan(request);

        if (!outcome.IsSuccess()) {
            throwDatabaseError(outcome.GetError());
        }

        const auto& result = outcome.GetResult();

        for (const auto& item : result.GetItems()) {
            tasks.push_back(itemToJson(item));
        }

        request.SetExclusiveStartKey(
            result.GetLastEvaluatedKey()
        );

    } while (!request.GetExclusiveStartKey().empty());

    return tasks;
}

// UPDATE TASK
bool DynamoDBService::updateTask(
    const std::string& taskId,
    const json& updates
) {
    if (!updates.is_object()) {
        throw std::invalid_argument(
            "Updates must be a JSON object"
        );
    }

    const std::set<std::string> allowedFields = {
        "title", "description", "priority", "status"
    };

    UpdateItemRequest request;
    request.SetTableName(tableName_.c_str());
    request.AddKey("taskId", stringValue(taskId));

    std::string expression = "SET ";
    int index = 0;

    for (auto it = updates.begin(); it != updates.end(); ++it) {
        if (!allowedFields.count(it.key())) {
            throw std::invalid_argument(
                "Invalid update field: " + it.key()
            );
        }

        if (!it.value().is_string()) {
            throw std::invalid_argument(
                "Update values must be strings"
            );
        }

        std::string name = "#field" + std::to_string(index);
        std::string value = ":value" + std::to_string(index);

        if (index > 0) {
            expression += ", ";
        }

        expression += name + " = " + value;

        request.AddExpressionAttributeNames(
            name.c_str(),
            it.key().c_str()
        );

        request.AddExpressionAttributeValues(
            value.c_str(),
            stringValue(it.value().get<std::string>())
        );

        index++;
    }

    if (index > 0) {
        expression += ", ";
    }

    expression += "#updatedAt = :updatedAt";

    request.AddExpressionAttributeNames(
        "#updatedAt", "updatedAt"
    );

    request.AddExpressionAttributeValues(
        ":updatedAt",
        stringValue(utils::currentTimestamp())
    );

    request.SetUpdateExpression(expression.c_str());

    request.SetConditionExpression(
        "attribute_exists(taskId)"
    );

    auto outcome = client_.UpdateItem(request);

    if (!outcome.IsSuccess()) {
        if (outcome.GetError().GetExceptionName()
            == "ConditionalCheckFailedException") {
            return false;
        }

        throwDatabaseError(outcome.GetError());
    }

    logger::info("Task updated successfully");
    return true;
}

// DELETE TASK
bool DynamoDBService::deleteTask(
    const std::string& taskId
) {
    DeleteItemRequest request;
    request.SetTableName(tableName_.c_str());
    request.AddKey("taskId", stringValue(taskId));

    request.SetConditionExpression(
        "attribute_exists(taskId)"
    );

    auto outcome = client_.DeleteItem(request);

    if (!outcome.IsSuccess()) {
        if (outcome.GetError().GetExceptionName()
            == "ConditionalCheckFailedException") {
            return false;
        }

        throwDatabaseError(outcome.GetError());
    }

    logger::info("Task deleted successfully");
    return true;
}

// COMPLETE TASK
bool DynamoDBService::completeTask(
    const std::string& taskId
) {
    return updateTask(
        taskId,
        json{{"status", "COMPLETED"}}
    );
}
