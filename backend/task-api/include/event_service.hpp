#pragma once

#include <aws/eventbridge/EventBridgeClient.h>
#include <nlohmann/json.hpp>
#include <string>

class EventService {
public:
    explicit EventService(
        const std::string& eventBusName,
        const std::string& region
    );

    bool publishEvent(
        const std::string& eventType,
        const nlohmann::json& task
    );

    bool taskCreated(const nlohmann::json& task);

    bool taskUpdated(const nlohmann::json& task);

    bool taskCompleted(const nlohmann::json& task);

    bool taskDeleted(const nlohmann::json& task);

private:
    std::string eventBusName_;
    Aws::EventBridge::EventBridgeClient client_;
};
