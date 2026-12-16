#pragma once

#include <pqxx/pqxx>

#include <string>
#include <vector>

#include "validation.hpp"

namespace sis {

// Builds a libpq connection string from DB_HOST, POSTGRES_PORT, POSTGRES_DB,
// POSTGRES_USER and POSTGRES_PASSWORD.
std::string make_conninfo_from_env();

class StudentRepository {
public:
    explicit StudentRepository(const std::string& conninfo);

    void init_schema();
    // Throws std::runtime_error if the id or email already exists.
    void add(const Student& student);
    std::vector<Student> list();
    // Returns false if no student has this id.
    bool update(int id, const StudentUpdate& update);
    // Returns false if no student has this id.
    bool remove(int id);

private:
    pqxx::connection conn_;
};

}  // namespace sis
