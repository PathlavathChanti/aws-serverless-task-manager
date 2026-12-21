#pragma once
#include <string>
#include <nlohmann/json.hpp>

namespace response {

inline nlohmann::json make(
    int statusCode,
    const nlohmann::json& body
) {
    return {
        {"statusCode", statusCode},
        {"headers", {
            {"Content-Type", "application/json"},
            {"Cache-Control", "no-store"},
            {"Access-Control-Allow-Origin", "https://aws-serverless-task-manager.vercel.app"},
            {"Access-Control-Allow-Headers", "Content-Type,Authorization,X-Amz-Date,X-Amz-Security-Token,X-Amz-Content-Sha256,X-Api-Key"},
            {"Access-Control-Allow-Methods", "GET,POST,PUT,DELETE,OPTIONS"}
        }},
        {"isBase64Encoded", false},
        {"body", body.dump()}
    };
}

inline nlohmann::json error(
    int statusCode,
    const std::string& message
) {
    return make(statusCode, {
        {"success", false},
        {"message", message}
    });
}

}
