#include "event_service.hpp"
#include "logger.hpp"
#include "utils.hpp"

#include <aws/core/client/ClientConfiguration.h>
#include <aws/eventbridge/model/PutEventsRequest.h>
#include <aws/eventbridge/model/PutEventsRequestEntry.h>

#include <set>
#include <stdexcept>

using namespace Aws::EventBridge::Model;
using json = nlohmann::json;

namespace {

Aws::Client::ClientConfiguration makeConfig(
    const std::string& region
) {
    Aws::Client::ClientConfiguration config;
    config.region = region.c_str();
    return config;
}

}

EventService::EventService(
    const std::string& eventBusName,
    const std::string& region
)
    : eventBusName_(eventBusName),
      client_(makeConfig(region)) {

    logger::info("EventBridge service initialized");
}

bool EventService::publishEvent(
    const std::string& eventType,
    const json& task
) {
    const std::set<std::string> allowedEvents = {
        "TaskCreated",
        "TaskUpdated",
        "TaskCompleted",
        "TaskDeleted"
    };

    if (!allowedEvents.count(eventType)) {
        throw std::invalid_argument(
            "Unsupported event type: " + eventType
        );
    }

    if (!task.is_object() ||
        !task.contains("taskId") ||
        !task["taskId"].is_string()) {

        throw std::invalid_argument(
            "Event must contain a valid taskId"
        );
    }

    json detail = {
        {"eventId", utils::generateUUID()},
        {"eventType", eventType},
        {"timestamp", utils::currentTimestamp()},
        {"taskId", task["taskId"]},
        {"task", task},
        {"version", "1.0"}
    };

    PutEventsRequestEntry entry;

    entry.SetEventBusName(eventBusName_.c_str());
    entry.SetSource("task.manager");
    entry.SetDetailType(eventType.c_str());
    entry.SetDetail(detail.dump().c_str());

    PutEventsRequest request;
    request.AddEntries(entry);

    auto outcome = client_.PutEvents(request);

    if (!outcome.IsSuccess()) {
        logger::error(
            std::string("EventBridge request failed: ") +
            outcome.GetError().GetMessage().c_str()
        );

        return false;
    }

    const auto& result = outcome.GetResult();

    if (result.GetFailedEntryCount() > 0) {

        for (const auto& failedEntry : result.GetEntries()) {
            logger::error(
                std::string(failedEntry.GetErrorCode().c_str()) +
                ": " +
                failedEntry.GetErrorMessage().c_str()
            );
        }

        return false;
    }

    logger::info("Event published: " + eventType);

    return true;
}

bool EventService::taskCreated(const json& task) {
    return publishEvent("TaskCreated", task);
}

bool EventService::taskUpdated(const json& task) {
    return publishEvent("TaskUpdated", task);
}

bool EventService::taskCompleted(const json& task) {
    return publishEvent("TaskCompleted", task);
}

bool EventService::taskDeleted(const json& task) {
    return publishEvent("TaskDeleted", task);
}
