#include "task.hpp"

void to_json(nlohmann::json& j, const Task& task) {

    j = nlohmann::json{
        {"taskId", task.taskId},
        {"title", task.title},
        {"description", task.description},
        {"priority", task.priority},
        {"status", task.status},
        {"createdAt", task.createdAt},
        {"updatedAt", task.updatedAt}
    };
}

void from_json(const nlohmann::json& j, Task& task) {

    j.at("taskId").get_to(task.taskId);
    j.at("title").get_to(task.title);
    j.at("description").get_to(task.description);
    j.at("priority").get_to(task.priority);
    j.at("status").get_to(task.status);
    j.at("createdAt").get_to(task.createdAt);
    j.at("updatedAt").get_to(task.updatedAt);
}