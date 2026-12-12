#pragma once

#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <uuid/uuid.h>

namespace utils {

inline std::string generateUUID() {
    uuid_t uuid;
    char result[37];

    uuid_generate_random(uuid);
    uuid_unparse_lower(uuid, result);

    return std::string(result);
}

inline std::string currentTimestamp() {
    auto now = std::chrono::system_clock::now();

    std::time_t time =
        std::chrono::system_clock::to_time_t(now);

    std::tm utcTime{};
    gmtime_r(&time, &utcTime);

    std::ostringstream stream;

    stream << std::put_time(
        &utcTime,
        "%Y-%m-%dT%H:%M:%SZ"
    );

    return stream.str();
}

}
