#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <stdexcept>
#include <set>
#include <regex>

namespace audit {

using json = nlohmann::json;

inline json createRecord(const json& event) {

    if (!event.is_object()) {
        throw std::invalid_argument("Invalid event");
    }

    if (event.value("source", "") != "task.manager") {
        throw std::invalid_argument(
            "Invalid event source"
        );
    }

    const std::set<std::string> allowedEvents = {
        "TaskCreated",
        "TaskUpdated",
        "TaskCompleted",
        "TaskDeleted"
    };

    std::string eventType =
        event.value("detail-type", "");

    if (!allowedEvents.count(eventType)) {
        throw std::invalid_argument(
            "Unsupported event type"
        );
    }

    if (!event.contains("detail") ||
        !event["detail"].is_object()) {

        throw std::invalid_argument(
            "Event detail is required"
        );
    }

    const auto& detail = event["detail"];

    std::string eventId =
        detail.value("eventId", "");

    std::string taskId =
        detail.value("taskId", "");

    std::string timestamp =
        detail.value("timestamp", "");

    const std::regex safeId(
        "^[A-Za-z0-9_-]{1,128}$"
    );

    const std::regex timestampPattern(
        "^[0-9]{4}-[0-9]{2}-[0-9]{2}T"
        "[0-9]{2}:[0-9]{2}:[0-9]{2}Z$"
    );

    if (!std::regex_match(eventId, safeId) ||
        !std::regex_match(taskId, safeId)) {

        throw std::invalid_argument(
            "Invalid eventId or taskId"
        );
    }

    if (!std::regex_match(
            timestamp, timestampPattern)) {

        throw std::invalid_argument(
            "Invalid event timestamp"
        );
    }

    if (detail.value("eventType", "") != eventType) {
        throw std::invalid_argument(
            "Event type mismatch"
        );
    }

    if (!detail.contains("task") ||
        !detail["task"].is_object() ||
        detail["task"].value("taskId", "") != taskId) {

        throw std::invalid_argument(
            "Invalid task data"
        );
    }

    return json{
        {"auditVersion", "1.0"},
        {"eventId", eventId},
        {"eventBridgeId", event.value("id", "")},
        {"eventType", eventType},
        {"source", "task.manager"},
        {"taskId", taskId},
        {"timestamp", timestamp},
        {"region", event.value("region", "")},
        {"task", detail["task"]}
    };
}

inline std::string createObjectKey(
    const json& record,
    const std::string& prefix
) {
    std::string timestamp =
        record.at("timestamp").get<std::string>();

    std::string eventType =
        record.at("eventType").get<std::string>();

    std::string eventId =
        record.at("eventId").get<std::string>();

    std::string normalizedPrefix = prefix;

    if (!normalizedPrefix.empty() &&
        normalizedPrefix.back() != '/') {

        normalizedPrefix += "/";
    }

    return normalizedPrefix +
        timestamp.substr(0, 4) + "/" +
        timestamp.substr(5, 2) + "/" +
        timestamp.substr(8, 2) + "/" +
        eventType + "/" +
        eventId + ".json";
}

}
