#ifndef TASK_HPP
#define TASK_HPP

#include <string>
#include <nlohmann/json.hpp>

struct Task {

    std::string taskId;
    std::string title;
    std::string description;
    std::string priority;
    std::string status;
    std::string createdAt;
    std::string updatedAt;
};

void to_json(nlohmann::json& j, const Task& task);

void from_json(const nlohmann::json& j, Task& task);

#endif