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
            {"Access-Control-Allow-Origin", "http://localhost:5173"},
            {"Access-Control-Allow-Headers", "Content-Type,Authorization,X-Amz-Date,X-Amz-Security-Token,X-Amz-Content-Sha256"},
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
