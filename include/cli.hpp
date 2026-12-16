#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "validation.hpp"

namespace sis {

using Options = std::map<std::string, std::string>;

// Parses "--key value" pairs. Allowed keys: id, name, surname, dept, email.
inline bool parse_options(const std::vector<std::string>& args, Options& options,
                          std::string& error) {
    static const std::set<std::string> allowed = {"id", "name", "surname", "dept", "email"};
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg.rfind("--", 0) != 0) {
            error = "unexpected argument: " + arg;
            return false;
        }
        const std::string key = arg.substr(2);
        if (allowed.count(key) == 0) {
            error = "unknown option: " + arg;
            return false;
        }
        if (i + 1 >= args.size()) {
            error = "missing value for " + arg;
            return false;
        }
        options[key] = args[++i];
    }
    return true;
}

// "add" needs all five fields.
inline bool validate_new_student(const Options& options, Student& student, std::string& error) {
    for (const char* key : {"id", "name", "surname", "dept", "email"}) {
        if (options.count(key) == 0) {
            error = std::string("missing required option --") + key;
            return false;
        }
    }
    if (!parse_id(options.at("id"), student.id)) {
        error = "invalid id (use a positive whole number, at most 9 digits)";
        return false;
    }
    if (!is_valid_name(options.at("name"))) {
        error = "invalid name (letters, spaces, '-' and apostrophe; max 50 characters)";
        return false;
    }
    if (!is_valid_name(options.at("surname"))) {
        error = "invalid surname (letters, spaces, '-' and apostrophe; max 50 characters)";
        return false;
    }
    if (!is_valid_department(options.at("dept"))) {
        error = "invalid department (letters, digits, spaces, '-' and '&'; max 50 characters)";
        return false;
    }
    if (!is_valid_email(options.at("email"))) {
        error = "invalid email address";
        return false;
    }
    student.name = trim(options.at("name"));
    student.surname = trim(options.at("surname"));
    student.department = trim(options.at("dept"));
    student.email = trim(options.at("email"));
    return true;
}

// "update" needs an id and at least one field to change.
inline bool validate_update(const Options& options, int& id, StudentUpdate& update,
                            std::string& error) {
    if (options.count("id") == 0) {
        error = "missing required option --id";
        return false;
    }
    if (!parse_id(options.at("id"), id)) {
        error = "invalid id (use a positive whole number, at most 9 digits)";
        return false;
    }
    bool any = false;
    if (options.count("name") != 0) {
        if (!is_valid_name(options.at("name"))) { error = "invalid name"; return false; }
        update.name = trim(options.at("name"));
        any = true;
    }
    if (options.count("surname") != 0) {
        if (!is_valid_name(options.at("surname"))) { error = "invalid surname"; return false; }
        update.surname = trim(options.at("surname"));
        any = true;
    }
    if (options.count("dept") != 0) {
        if (!is_valid_department(options.at("dept"))) { error = "invalid department"; return false; }
        update.department = trim(options.at("dept"));
        any = true;
    }
    if (options.count("email") != 0) {
        if (!is_valid_email(options.at("email"))) { error = "invalid email address"; return false; }
        update.email = trim(options.at("email"));
        any = true;
    }
    if (!any) {
        error = "nothing to update: give at least one of --name, --surname, --dept, --email";
        return false;
    }
    return true;
}

// "delete" needs only an id.
inline bool validate_id_only(const Options& options, int& id, std::string& error) {
    if (options.count("id") == 0) {
        error = "missing required option --id";
        return false;
    }
    if (!parse_id(options.at("id"), id)) {
        error = "invalid id (use a positive whole number, at most 9 digits)";
        return false;
    }
    return true;
}

}  // namespace sis
