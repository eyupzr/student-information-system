#include "student_repository.hpp"

#include <cstdlib>
#include <stdexcept>

#include "logger.hpp"

namespace sis {

namespace {
std::string env(const char* key, const char* fallback) {
    const char* value = std::getenv(key);
    return value != nullptr ? value : fallback;
}
}  // namespace

std::string make_conninfo_from_env() {
    return "host=" + env("DB_HOST", "sis-postgres") +
           " port=" + env("POSTGRES_PORT", "5432") +
           " dbname=" + env("POSTGRES_DB", "sis_db") +
           " user=" + env("POSTGRES_USER", "sis_user") +
           " password=" + env("POSTGRES_PASSWORD", "");
}

StudentRepository::StudentRepository(const std::string& conninfo) : conn_(conninfo) {}

void StudentRepository::init_schema() {
    pqxx::work tx(conn_);
    tx.exec(
        "CREATE TABLE IF NOT EXISTS students ("
        " id INTEGER PRIMARY KEY,"
        " name TEXT NOT NULL,"
        " surname TEXT NOT NULL,"
        " department TEXT NOT NULL,"
        " email TEXT NOT NULL UNIQUE)");
    tx.commit();
    log_info("schema is ready");
}

void StudentRepository::add(const Student& s) {
    try {
        pqxx::work tx(conn_);
        tx.exec_params(
            "INSERT INTO students (id, name, surname, department, email) "
            "VALUES ($1, $2, $3, $4, $5)",
            s.id, s.name, s.surname, s.department, s.email);
        tx.commit();
        log_info("added student id=" + std::to_string(s.id));
    } catch (const pqxx::unique_violation&) {
        // The transaction is rolled back automatically when it goes out of scope.
        log_error("add failed (duplicate) id=" + std::to_string(s.id));
        throw std::runtime_error("a student with this id or email already exists");
    }
}

std::vector<Student> StudentRepository::list() {
    pqxx::work tx(conn_);
    const pqxx::result rows = tx.exec(
        "SELECT id, name, surname, department, email FROM students ORDER BY id");
    std::vector<Student> students;
    for (const auto& row : rows) {
        Student s;
        s.id = row["id"].as<int>();
        s.name = row["name"].as<std::string>();
        s.surname = row["surname"].as<std::string>();
        s.department = row["department"].as<std::string>();
        s.email = row["email"].as<std::string>();
        students.push_back(s);
    }
    tx.commit();
    log_info("listed " + std::to_string(students.size()) + " students");
    return students;
}

bool StudentRepository::update(int id, const StudentUpdate& u) {
    try {
        pqxx::work tx(conn_);
        const pqxx::result current = tx.exec_params(
            "SELECT name, surname, department, email FROM students WHERE id = $1 FOR UPDATE", id);
        if (current.empty()) {
            log_error("update failed (not found) id=" + std::to_string(id));
            return false;  // nothing changed, transaction is rolled back
        }
        const std::string name = u.name ? *u.name : current[0]["name"].as<std::string>();
        const std::string surname =
            u.surname ? *u.surname : current[0]["surname"].as<std::string>();
        const std::string department =
            u.department ? *u.department : current[0]["department"].as<std::string>();
        const std::string email = u.email ? *u.email : current[0]["email"].as<std::string>();

        tx.exec_params(
            "UPDATE students SET name = $1, surname = $2, department = $3, email = $4 "
            "WHERE id = $5",
            name, surname, department, email, id);
        tx.commit();
        log_info("updated student id=" + std::to_string(id));
        return true;
    } catch (const pqxx::unique_violation&) {
        log_error("update failed (duplicate email) id=" + std::to_string(id));
        throw std::runtime_error("another student already uses this email");
    }
}

bool StudentRepository::remove(int id) {
    pqxx::work tx(conn_);
    const pqxx::result result = tx.exec_params("DELETE FROM students WHERE id = $1", id);
    tx.commit();
    const bool deleted = result.affected_rows() > 0;
    if (deleted) {
        log_info("deleted student id=" + std::to_string(id));
    } else {
        log_error("delete failed (not found) id=" + std::to_string(id));
    }
    return deleted;
}

}  // namespace sis
