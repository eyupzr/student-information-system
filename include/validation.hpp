#pragma once

#include <cctype>
#include <optional>
#include <string>

namespace sis {

struct Student {
    int id = 0;
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

struct StudentUpdate {
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;
};

inline std::string trim(const std::string& s) {
    std::size_t begin = 0;
    std::size_t end = s.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(s[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(begin, end - begin);
}

// Student ID: digits only, 1..999999999.
inline bool parse_id(const std::string& text, int& id) {
    const std::string s = trim(text);
    if (s.empty() || s.size() > 9) return false;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    const int value = std::stoi(s);
    if (value <= 0) return false;
    id = value;
    return true;
}

// Names: letters (including UTF-8 letters such as Turkish ones), space, '-' and '\''.
inline bool is_valid_name(const std::string& text) {
    const std::string s = trim(text);
    if (s.empty() || s.size() > 50) return false;
    for (char c : s) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u >= 0x80) continue;
        if (!std::isalpha(u) && c != ' ' && c != '-' && c != '\'') return false;
    }
    return true;
}

inline bool is_valid_department(const std::string& text) {
    const std::string s = trim(text);
    if (s.empty() || s.size() > 50) return false;
    for (char c : s) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u >= 0x80) continue;
        if (!std::isalnum(u) && c != ' ' && c != '-' && c != '&') return false;
    }
    return true;
}

inline bool is_valid_email(const std::string& text) {
    const std::string s = trim(text);
    if (s.empty() || s.size() > 100) return false;
    for (char c : s) {
        if (std::isspace(static_cast<unsigned char>(c))) return false;
    }
    const std::size_t at = s.find('@');
    if (at == std::string::npos || at == 0 || at != s.rfind('@')) return false;
    const std::string domain = s.substr(at + 1);
    const std::size_t dot = domain.find('.');
    if (dot == std::string::npos || dot == 0) return false;
    if (domain.back() == '.') return false;
    return true;
}

}  // namespace sis
