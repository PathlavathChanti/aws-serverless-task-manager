#ifndef TASK_MANAGER_HPP
#define TASK_MANAGER_HPP

#include "task.hpp"
#include <vector>
#include <string>

class TaskManager {

private:

    std::vector<Task> tasks;
    std::string filePath;

    void loadTasks();
    void saveTasks() const;

    std::string generateId() const;
    std::string getTimestamp() const;

public:

    explicit TaskManager(const std::string& path);

    void createTask(
        const std::string& title,
        const std::string& description,
        const std::string& priority
    );

    void viewTasks() const;

    void searchTask(
        const std::string& taskId
    ) const;

    void updateTask(
        const std::string& taskId,
        const std::string& title,
        const std::string& description,
        const std::string& priority
    );

    void deleteTask(
        const std::string& taskId
    );

    void completeTask(
        const std::string& taskId
    );
};

#endif