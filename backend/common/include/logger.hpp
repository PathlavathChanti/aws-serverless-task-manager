#pragma once

#include <iostream>
#include <string>
#include <nlohmann/json.hpp>

namespace logger {

inline void info(const std::string& message) {
    nlohmann::json log = {
        {"level", "INFO"},
        {"message", message}
    };

    std::cout << log.dump() << std::endl;
}

inline void error(const std::string& message) {
    nlohmann::json log = {
        {"level", "ERROR"},
        {"message", message}
    };

    std::cerr << log.dump() << std::endl;
}

inline void warning(const std::string& message) {
    nlohmann::json log = {
        {"level", "WARNING"},
        {"message", message}
    };

    std::cout << log.dump() << std::endl;
}

}
