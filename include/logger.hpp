#pragma once

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

namespace sis {

// Writes "<time> [LEVEL] message" to stderr (unless SIS_QUIET is set) and, if LOG_FILE is set,
// also appends it to that file.
inline void log(const std::string& level, const std::string& message) {
    const std::time_t now = std::time(nullptr);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    const std::string line = std::string(buffer) + " [" + level + "] " + message;

    if (std::getenv("SIS_QUIET") == nullptr) std::cerr << line << std::endl;

    const char* path = std::getenv("LOG_FILE");
    if (path != nullptr && *path != '\0') {
        std::ofstream out(path, std::ios::app);
        if (out) out << line << "\n";
    }
}

inline void log_info(const std::string& message) { log("INFO", message); }
inline void log_error(const std::string& message) { log("ERROR", message); }

}  // namespace sis
