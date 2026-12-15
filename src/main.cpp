#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "cli.hpp"
#include "logger.hpp"
#include "student_repository.hpp"

namespace {

void print_usage() {
    std::cout <<
        "Student Information System\n"
        "\n"
        "Usage:\n"
        "  sis init\n"
        "  sis add    --id N --name NAME --surname SURNAME --dept DEPT --email EMAIL\n"
        "  sis list\n"
        "  sis update --id N [--name NAME] [--surname SURNAME] [--dept DEPT] [--email EMAIL]\n"
        "  sis delete --id N\n"
        "  sis help\n";
}

int usage_error(const std::string& message) {
    sis::log_error(message);
    std::cerr << "Error: " << message << "\nRun 'sis help' for usage.\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) {
        print_usage();
        return 2;
    }

    const std::string command = args[0];
    if (command == "help" || command == "--help" || command == "-h") {
        print_usage();
        return 0;
    }

    sis::Options options;
    std::string error;
    const std::vector<std::string> rest(args.begin() + 1, args.end());
    if (!sis::parse_options(rest, options, error)) return usage_error(error);

    try {
        if (command == "init") {
            sis::StudentRepository repo(sis::make_conninfo_from_env());
            repo.init_schema();
            std::cout << "Database schema is ready.\n";
        } else if (command == "add") {
            sis::Student student;
            if (!sis::validate_new_student(options, student, error)) return usage_error(error);
            sis::StudentRepository repo(sis::make_conninfo_from_env());
            repo.add(student);
            std::cout << "Student " << student.id << " added.\n";
        } else if (command == "list") {
            sis::StudentRepository repo(sis::make_conninfo_from_env());
            const auto students = repo.list();
            if (students.empty()) {
                std::cout << "No students found.\n";
            } else {
                std::cout << std::left << std::setw(10) << "ID" << std::setw(16) << "NAME"
                          << std::setw(16) << "SURNAME" << std::setw(14) << "DEPT"
                          << "EMAIL\n";
                for (const auto& s : students) {
                    std::cout << std::left << std::setw(10) << s.id << std::setw(16) << s.name
                              << std::setw(16) << s.surname << std::setw(14) << s.department
                              << s.email << "\n";
                }
            }
        } else if (command == "update") {
            int id = 0;
            sis::StudentUpdate update;
            if (!sis::validate_update(options, id, update, error)) return usage_error(error);
            sis::StudentRepository repo(sis::make_conninfo_from_env());
            if (!repo.update(id, update)) {
                std::cerr << "Error: student " << id << " not found.\n";
                return 1;
            }
            std::cout << "Student " << id << " updated.\n";
        } else if (command == "delete") {
            int id = 0;
            if (!sis::validate_id_only(options, id, error)) return usage_error(error);
            sis::StudentRepository repo(sis::make_conninfo_from_env());
            if (!repo.remove(id)) {
                std::cerr << "Error: student " << id << " not found.\n";
                return 1;
            }
            std::cout << "Student " << id << " deleted.\n";
        } else {
            return usage_error("unknown command: " + command);
        }
    } catch (const pqxx::broken_connection& e) {
        sis::log_error(std::string("database connection failed: ") + e.what());
        std::cerr << "Error: cannot connect to the database. Is it running? (./scripts/status.sh)\n";
        return 1;
    } catch (const std::exception& e) {
        sis::log_error(e.what());
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
