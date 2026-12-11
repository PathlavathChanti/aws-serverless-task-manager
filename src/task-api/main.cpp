#include <iostream>
#include <string>
#include <stdexcept>
#include "task_manager.hpp"

std::string readInput(const std::string& message) {

    std::cout << message;

    std::string input;

    if (!std::getline(std::cin, input)) {
        throw std::runtime_error("Input closed.");
    }

    return input;
}

int main() {

    try {

        TaskManager manager("data/tasks.json");

        while (true) {

            std::cout
                << "\n====================================\n"
                << "    AWS SERVERLESS TASK MANAGER\n"
                << "====================================\n"
                << "1. Create Task\n"
                << "2. View All Tasks\n"
                << "3. Search Task\n"
                << "4. Update Task\n"
                << "5. Delete Task\n"
                << "6. Complete Task\n"
                << "7. Exit\n";

            std::string choice =
                readInput("Enter your choice: ");

            try {

                if (choice == "1") {

                    std::string title =
                        readInput("Title: ");

                    std::string description =
                        readInput("Description: ");

                    std::string priority =
                        readInput("Priority (LOW/MEDIUM/HIGH): ");

                    manager.createTask(
                        title, description, priority
                    );

                } else if (choice == "2") {

                    manager.viewTasks();

                } else if (choice == "3") {

                    manager.searchTask(
                        readInput("Task ID: ")
                    );

                } else if (choice == "4") {

                    std::string id =
                        readInput("Task ID: ");

                    std::string title =
                        readInput("New title: ");

                    std::string description =
                        readInput("New description: ");

                    std::string priority =
                        readInput("New priority: ");

                    manager.updateTask(
                        id, title, description, priority
                    );

                } else if (choice == "5") {

                    manager.deleteTask(
                        readInput("Task ID: ")
                    );

                } else if (choice == "6") {

                    manager.completeTask(
                        readInput("Task ID: ")
                    );

                } else if (choice == "7") {

                    std::cout << "\nApplication closed.\n";

                    break;

                } else {

                    std::cout << "\nInvalid choice.\n";
                }

            } catch (const std::invalid_argument& error) {

                std::cerr << "\nError: "
                          << error.what() << "\n";
            }
        }

    } catch (const std::exception& error) {

        std::cerr << "Application error: "
                  << error.what() << "\n";

        return 1;
    }

    return 0;
}