// Minimal test runner (no external framework).
//   sis_tests unit         - tests without a database
//   sis_tests integration  - tests against PostgreSQL (uses DB_HOST, POSTGRES_* variables)
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "cli.hpp"
#include "student_repository.hpp"
#include "validation.hpp"

namespace {

int g_checks = 0;
int g_failed = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failed;                                                          \
            std::cerr << "  CHECK FAILED line " << __LINE__ << ": " #cond "\n";  \
        }                                                                        \
    } while (0)

using TestFn = std::function<void()>;

int run_all(const std::vector<std::pair<std::string, TestFn>>& tests) {
    int failed_tests = 0;
    for (const auto& test : tests) {
        const int before = g_failed;
        try {
            test.second();
        } catch (const std::exception& e) {
            ++g_failed;
            std::cerr << "  EXCEPTION: " << e.what() << "\n";
        }
        if (g_failed == before) {
            std::cout << "[PASS] " << test.first << "\n";
        } else {
            ++failed_tests;
            std::cout << "[FAIL] " << test.first << "\n";
        }
    }
    std::cout << tests.size() - failed_tests << "/" << tests.size() << " tests passed ("
              << g_checks << " checks)\n";
    return failed_tests == 0 ? 0 : 1;
}

// ---------- unit tests ----------

void test_parse_id() {
    int id = 0;
    CHECK(sis::parse_id("1001", id) && id == 1001);
    CHECK(sis::parse_id("  42 ", id) && id == 42);
    CHECK(!sis::parse_id("", id));
    CHECK(!sis::parse_id("0", id));
    CHECK(!sis::parse_id("-5", id));
    CHECK(!sis::parse_id("12a", id));
    CHECK(!sis::parse_id("1234567890", id));
}

void test_name_validation() {
    CHECK(sis::is_valid_name("Ali"));
    CHECK(sis::is_valid_name("Ay\xC5\x9F" "e"));  // Turkish s-cedilla (UTF-8)
    CHECK(sis::is_valid_name("Mary-Jane O'Neil"));
    CHECK(!sis::is_valid_name(""));
    CHECK(!sis::is_valid_name("   "));
    CHECK(!sis::is_valid_name("Ali123"));
    CHECK(!sis::is_valid_name("Robert'); DROP TABLE students;--"));
    CHECK(!sis::is_valid_name(std::string(51, 'a')));
}

void test_department_validation() {
    CHECK(sis::is_valid_department("CSE"));
    CHECK(sis::is_valid_department("Electrical & Electronics"));
    CHECK(!sis::is_valid_department(""));
    CHECK(!sis::is_valid_department("CSE;"));
}

void test_email_validation() {
    CHECK(sis::is_valid_email("ali@school.edu"));
    CHECK(sis::is_valid_email("ali.yilmaz@stu.fbu.edu.tr"));
    CHECK(!sis::is_valid_email(""));
    CHECK(!sis::is_valid_email("ali"));
    CHECK(!sis::is_valid_email("@school.edu"));
    CHECK(!sis::is_valid_email("ali@school"));
    CHECK(!sis::is_valid_email("ali@@school.edu"));
    CHECK(!sis::is_valid_email("a li@school.edu"));
    CHECK(!sis::is_valid_email("ali@school."));
}

void test_parse_options() {
    sis::Options options;
    std::string error;
    CHECK(sis::parse_options({"--id", "1", "--name", "Ali"}, options, error));
    CHECK(options.at("id") == "1" && options.at("name") == "Ali");

    sis::Options o2;
    CHECK(!sis::parse_options({"--id"}, o2, error));          // missing value
    CHECK(!sis::parse_options({"--foo", "x"}, o2, error));    // unknown option
    CHECK(!sis::parse_options({"stray"}, o2, error));         // not an option
}

void test_validate_new_student() {
    sis::Options options = {{"id", "1001"}, {"name", "Ali"}, {"surname", "Yilmaz"},
                            {"dept", "CSE"}, {"email", "ali@school.edu"}};
    sis::Student student;
    std::string error;
    CHECK(sis::validate_new_student(options, student, error));
    CHECK(student.id == 1001 && student.name == "Ali" && student.email == "ali@school.edu");

    sis::Options missing = options;
    missing.erase("email");
    CHECK(!sis::validate_new_student(missing, student, error));

    sis::Options bad_email = options;
    bad_email["email"] = "not-an-email";
    CHECK(!sis::validate_new_student(bad_email, student, error));
}

void test_validate_update() {
    int id = 0;
    sis::StudentUpdate update;
    std::string error;
    CHECK(sis::validate_update({{"id", "7"}, {"email", "new@school.edu"}}, id, update, error));
    CHECK(id == 7 && update.email && *update.email == "new@school.edu" && !update.name);

    sis::StudentUpdate empty;
    CHECK(!sis::validate_update({{"id", "7"}}, id, empty, error));  // nothing to update
    CHECK(!sis::validate_update({{"email", "a@b.cc"}}, id, empty, error));  // missing id
}

// ---------- integration tests (need PostgreSQL) ----------

constexpr int kTestId = 900001;
constexpr int kTestId2 = 900002;

sis::Student make_student(int id) {
    sis::Student s;
    s.id = id;
    s.name = "Test";
    s.surname = "User";
    s.department = "CSE";
    s.email = "test" + std::to_string(id) + "@example.com";
    return s;
}

void cleanup(sis::StudentRepository& repo) {
    repo.remove(kTestId);
    repo.remove(kTestId2);
}

int count_test_rows(sis::StudentRepository& repo) {
    int count = 0;
    for (const auto& s : repo.list()) {
        if (s.id == kTestId || s.id == kTestId2) ++count;
    }
    return count;
}

void test_db_add_and_list() {
    sis::StudentRepository repo(sis::make_conninfo_from_env());
    repo.init_schema();
    cleanup(repo);
    repo.add(make_student(kTestId));
    bool found = false;
    for (const auto& s : repo.list()) {
        if (s.id == kTestId) {
            found = true;
            CHECK(s.name == "Test" && s.email == "test900001@example.com");
        }
    }
    CHECK(found);
    cleanup(repo);
}

void test_db_duplicate_rejected_and_rolled_back() {
    sis::StudentRepository repo(sis::make_conninfo_from_env());
    repo.init_schema();
    cleanup(repo);
    repo.add(make_student(kTestId));
    bool threw = false;
    try {
        repo.add(make_student(kTestId));  // same id -> must fail
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(count_test_rows(repo) == 1);  // the failed insert left no extra row
    cleanup(repo);
}

void test_db_duplicate_email_rejected() {
    sis::StudentRepository repo(sis::make_conninfo_from_env());
    repo.init_schema();
    cleanup(repo);
    repo.add(make_student(kTestId));
    sis::Student other = make_student(kTestId2);
    other.email = make_student(kTestId).email;  // same email, different id
    bool threw = false;
    try {
        repo.add(other);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(count_test_rows(repo) == 1);
    cleanup(repo);
}

void test_db_update_existing() {
    sis::StudentRepository repo(sis::make_conninfo_from_env());
    repo.init_schema();
    cleanup(repo);
    repo.add(make_student(kTestId));
    sis::StudentUpdate update;
    update.email = "changed900001@example.com";
    update.department = "EEE";
    CHECK(repo.update(kTestId, update));
    for (const auto& s : repo.list()) {
        if (s.id == kTestId) {
            CHECK(s.email == "changed900001@example.com");
            CHECK(s.department == "EEE");
            CHECK(s.name == "Test");  // untouched field keeps its value
        }
    }
    cleanup(repo);
}

void test_db_update_missing() {
    sis::StudentRepository repo(sis::make_conninfo_from_env());
    repo.init_schema();
    cleanup(repo);
    sis::StudentUpdate update;
    update.name = "Nobody";
    CHECK(!repo.update(kTestId, update));
}

void test_db_delete() {
    sis::StudentRepository repo(sis::make_conninfo_from_env());
    repo.init_schema();
    cleanup(repo);
    repo.add(make_student(kTestId));
    CHECK(repo.remove(kTestId));
    CHECK(!repo.remove(kTestId));  // already gone
    CHECK(count_test_rows(repo) == 0);
}

}  // namespace

int main(int argc, char** argv) {
    setenv("SIS_QUIET", "1", 1);  // keep test output readable
    const std::string mode = argc > 1 ? argv[1] : "unit";
    if (mode == "unit") {
        return run_all({
            {"parse_id", test_parse_id},
            {"name_validation", test_name_validation},
            {"department_validation", test_department_validation},
            {"email_validation", test_email_validation},
            {"parse_options", test_parse_options},
            {"validate_new_student", test_validate_new_student},
            {"validate_update", test_validate_update},
        });
    }
    if (mode == "integration") {
        if (std::getenv("SKIP_DB_TESTS") != nullptr) {
            std::cout << "SKIP_DB_TESTS is set: skipping integration tests\n";
            return 0;
        }
        return run_all({
            {"db_add_and_list", test_db_add_and_list},
            {"db_duplicate_rejected_and_rolled_back", test_db_duplicate_rejected_and_rolled_back},
            {"db_duplicate_email_rejected", test_db_duplicate_email_rejected},
            {"db_update_existing", test_db_update_existing},
            {"db_update_missing", test_db_update_missing},
            {"db_delete", test_db_delete},
        });
    }
    std::cerr << "usage: sis_tests unit|integration\n";
    return 2;
}
