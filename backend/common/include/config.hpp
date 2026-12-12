#pragma once

#include <cstdlib>
#include <string>
#include <stdexcept>

namespace config {

inline std::string get(
    const std::string& key,
    const std::string& fallback = ""
) {
    const char* value = std::getenv(key.c_str());
    return value ? std::string(value) : fallback;
}

inline std::string required(const std::string& key) {
    std::string value = get(key);

    if (value.empty()) {
        throw std::runtime_error(
            "Missing environment variable: " + key
        );
    }

    return value;
}

}
