#pragma once
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace task_identity {
inline std::string field(const nlohmann::json& value, const char* key) {
    if (!value.is_object() || !value.contains(key) || !value[key].is_string()) return "";
    return value[key].get<std::string>();
}

// Only trust the API Gateway-generated context of an IAM-authorized request.
// Direct Lambda invocation must remain restricted to trusted administrators.
inline std::optional<std::string> owner(
    const nlohmann::json& event, const std::string& expectedPool
) {
    if (expectedPool.empty() || !event.is_object() ||
        !event.contains("requestContext") || !event["requestContext"].is_object()) return std::nullopt;
    const auto& context = event["requestContext"];
    if (!context.contains("identity")) return std::nullopt;
    const auto& identity = context["identity"];
    const auto id = field(identity, "cognitoIdentityId");
    if (field(identity, "cognitoIdentityPoolId") != expectedPool ||
        field(identity, "cognitoAuthenticationType") != "authenticated" ||
        id.empty() || id.size() > 128) return std::nullopt;
    return id;
}

inline bool owns(const nlohmann::json& task, const std::string& ownerId) {
    return !ownerId.empty() && field(task, "ownerId") == ownerId;
}
}
