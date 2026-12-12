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
            {"Content-Type", "application/json"}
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
