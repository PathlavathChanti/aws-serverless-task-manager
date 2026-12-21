#include "task_identity.hpp"
#include <iostream>
#include <stdexcept>
using json = nlohmann::json;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main() {
    const std::string pool = "ap-south-1:expected";
    const std::string owner = "ap-south-1:alice";
    json event = {{"requestContext", {{"identity", {
        {"cognitoIdentityId", owner},
        {"cognitoIdentityPoolId", pool},
        {"cognitoAuthenticationType", "authenticated"}
    }}}}, {"body", {{"ownerId", "forged"}}}};
    check(task_identity::owner(event, pool) == owner, "Trusted identity expected");
    check(!task_identity::owner(event, "other-pool"), "Wrong pool must fail");
    check(!task_identity::owner(event, ""), "Missing pool config must fail");
    check(!task_identity::owner(json{{"ownerId", owner}}, pool), "Body is not identity");
    event["requestContext"]["identity"]["cognitoAuthenticationType"] = "unauthenticated";
    check(!task_identity::owner(event, pool), "Guest credentials must fail");
    event["requestContext"]["identity"] = nullptr;
    check(!task_identity::owner(event, pool), "Null context must fail");
    check(task_identity::owns(json{{"ownerId", owner}}, owner), "Owner can access own task");
    check(!task_identity::owns(json{{"ownerId", "other"}}, owner), "Other owner denied");
    check(!task_identity::owns(json{{"taskId", "legacy"}}, owner), "Legacy task is private");
    std::cout << "Task identity validation passed\n";
}
