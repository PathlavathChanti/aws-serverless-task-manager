#include "dynamodb_service.hpp"
#include "utils.hpp"
#include "logger.hpp"

#include <aws/core/client/ClientConfiguration.h>
#include <aws/dynamodb/model/PutItemRequest.h>
#include <aws/dynamodb/model/GetItemRequest.h>
#include <aws/dynamodb/model/QueryRequest.h>
#include "task_identity.hpp"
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
    if (task_identity::field(task, "ownerId").empty()) throw std::invalid_argument("Task owner required");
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
    const std::string& taskId, const std::string& ownerId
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

    auto task = itemToJson(item);
    if (!task_identity::owns(task, ownerId)) return std::nullopt;
    return task;
}

// LIST TASKS: query only one owner's partition, with a bounded page.
json DynamoDBService::listTasks(const std::string& ownerId, const std::string& cursor) {
    if (ownerId.empty()) throw std::invalid_argument("Task owner required");
    QueryRequest request;
    request.SetTableName(tableName_.c_str());
    request.SetIndexName("OwnerTasksIndex");
    request.SetKeyConditionExpression("#owner = :owner");
    request.AddExpressionAttributeNames("#owner", "ownerId");
    request.AddExpressionAttributeValues(":owner", stringValue(ownerId));
    request.SetLimit(50);
    if (!cursor.empty()) {
        if (cursor.size() > 128 || cursor.find_first_not_of("0123456789abcdefABCDEF-") != std::string::npos)
            throw std::invalid_argument("Invalid task cursor");
        request.AddExclusiveStartKey("ownerId", stringValue(ownerId));
        request.AddExclusiveStartKey("taskId", stringValue(cursor));
    }
    auto outcome = client_.Query(request);
    if (!outcome.IsSuccess()) throwDatabaseError(outcome.GetError());
    const auto& result = outcome.GetResult();
    json tasks = json::array();
    for (const auto& item : result.GetItems()) {
        const auto task = itemToJson(item);
        if (task_identity::owns(task, ownerId)) tasks.push_back(task);
    }
    json page = {{"tasks", tasks}, {"count", tasks.size()}, {"nextCursor", nullptr}};
    const auto& key = result.GetLastEvaluatedKey();
    const auto it = key.find("taskId");
    if (it != key.end()) page["nextCursor"] = std::string(it->second.GetS().c_str());
    return page;
}

// UPDATE TASK
std::optional<json> DynamoDBService::updateTask(
    const std::string& taskId, const std::string& ownerId,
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

    if (ownerId.empty()) return std::nullopt;
    request.AddExpressionAttributeNames("#owner", "ownerId");
    request.AddExpressionAttributeValues(":owner", stringValue(ownerId));
    request.SetConditionExpression("attribute_exists(taskId) AND #owner = :owner");

    request.SetReturnValues(ReturnValue::ALL_NEW);
    auto outcome = client_.UpdateItem(request);

    if (!outcome.IsSuccess()) {
        if (outcome.GetError().GetExceptionName()
            == "ConditionalCheckFailedException") {
            return std::nullopt;
        }

        throwDatabaseError(outcome.GetError());
    }

    logger::info("Task updated successfully");
    return itemToJson(outcome.GetResult().GetAttributes());
}

// DELETE TASK
std::optional<json> DynamoDBService::deleteTask(
    const std::string& taskId, const std::string& ownerId
) {
    DeleteItemRequest request;
    request.SetTableName(tableName_.c_str());
    request.AddKey("taskId", stringValue(taskId));

    if (ownerId.empty()) return std::nullopt;
    request.AddExpressionAttributeNames("#owner", "ownerId");
    request.AddExpressionAttributeValues(":owner", stringValue(ownerId));
    request.SetConditionExpression("attribute_exists(taskId) AND #owner = :owner");

    request.SetReturnValues(ReturnValue::ALL_OLD);
    auto outcome = client_.DeleteItem(request);

    if (!outcome.IsSuccess()) {
        if (outcome.GetError().GetExceptionName()
            == "ConditionalCheckFailedException") {
            return std::nullopt;
        }

        throwDatabaseError(outcome.GetError());
    }

    logger::info("Task deleted successfully");
    return itemToJson(outcome.GetResult().GetAttributes());
}

// COMPLETE TASK
bool DynamoDBService::completeTask(
    const std::string& taskId, const std::string& ownerId
) {
    return updateTask(
        taskId, ownerId,
        json{{"status", "COMPLETED"}}
    ).has_value();
}
