#include "audit_record.hpp"

#include <iostream>
#include <stdexcept>

using json = nlohmann::json;

void require(
    bool condition,
    const std::string& message
) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    std::cout << "[PASS] " << message << '\n';
}

int main() {
    try {

        json event = {
            {"id", "eventbridge-test-001"},
            {"source", "task.manager"},
            {"detail-type", "TaskCreated"},
            {"region", "ap-south-1"},
            {"detail", {
                {"eventId", "EVENT-001"},
                {"eventType", "TaskCreated"},
                {"taskId", "TASK-001"},
                {"timestamp",
                    "2026-12-12T10:00:00Z"},
                {"task", {
                    {"taskId", "TASK-001"},
                    {"title", "Learn AWS S3"},
                    {"priority", "HIGH"},
                    {"status", "PENDING"}
                }}
            }}
        };

        auto record = audit::createRecord(event);

        require(
            record.at("eventType") == "TaskCreated",
            "Event type validated"
        );

        require(
            record.at("taskId") == "TASK-001",
            "Task ID extracted"
        );

        std::string key =
            audit::createObjectKey(
                record,
                "audit-logs/"
            );

        require(
            key ==
            "audit-logs/2026/12/12/"
            "TaskCreated/EVENT-001.json",
            "S3 object key generated"
        );

        auto duplicateRecord =
            audit::createRecord(event);

        require(
            audit::createObjectKey(
                duplicateRecord,
                "audit-logs/"
            ) == key,
            "Duplicate event uses same object key"
        );

        require(
            duplicateRecord == record,
            "Duplicate event produces same record"
        );

        bool invalidRejected = false;

        try {
            auto invalid = event;
            invalid["source"] = "unknown.source";
            audit::createRecord(invalid);
        } catch (const std::invalid_argument&) {
            invalidRejected = true;
        }

        require(
            invalidRejected,
            "Invalid event source rejected"
        );

        invalidRejected = false;

        try {
            auto invalid = event;
            invalid["detail"].erase("eventId");
            audit::createRecord(invalid);
        } catch (const std::invalid_argument&) {
            invalidRejected = true;
        }

        require(
            invalidRejected,
            "Missing event ID rejected"
        );

        std::cout << "\nGenerated audit record:\n";
        std::cout << record.dump(4) << '\n';

        std::cout << "\nS3 object key:\n";
        std::cout << key << '\n';

        std::cout
            << "\nAll audit record tests passed!\n";

        return 0;

    } catch (const std::exception& error) {

        std::cerr
            << "[FAIL] " << error.what() << '\n';

        return 1;
    }
}
