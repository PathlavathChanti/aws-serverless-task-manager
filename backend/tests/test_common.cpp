#include <iostream>
#include <cassert>
#include <nlohmann/json.hpp>

#include "config.hpp"
#include "logger.hpp"
#include "utils.hpp"
#include "response.hpp"

int main() {

    logger::info("Starting shared component tests");

    std::string taskId = utils::generateUUID();
    std::string timestamp = utils::currentTimestamp();

    assert(taskId.size() == 36);
    assert(timestamp.size() == 20);

    nlohmann::json task = {
        {"taskId", taskId},
        {"title", "Learn AWS Lambda"},
        {"description", "Deploy C++ application"},
        {"priority", "HIGH"},
        {"status", "PENDING"},
        {"createdAt", timestamp},
        {"updatedAt", timestamp}
    };

    auto result = response::make(201, {
        {"success", true},
        {"task", task}
    });

    assert(result["statusCode"] == 201);

    auto body = nlohmann::json::parse(
        result["body"].get<std::string>()
    );

    assert(body["success"] == true);
    assert(body["task"]["taskId"] == taskId);

    auto errorResult =
        response::error(404, "Task not found");

    assert(errorResult["statusCode"] == 404);

    std::cout << "\nGenerated Task:\n";
    std::cout << task.dump(4) << std::endl;

    std::cout << "\nAPI Gateway Response:\n";
    std::cout << result.dump(4) << std::endl;

    std::cout << "\nAWS Region: "
              << config::get("AWS_REGION", "ap-south-1")
              << std::endl;

    logger::warning("Testing warning logs");

    logger::info("All shared component tests passed");

    return 0;
}
