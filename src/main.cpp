#include <pqxx/pqxx>

#include <cstdlib>
#include <iostream>
#include <string>

static std::string env(const char* key, const char* fallback) {
    const char* value = std::getenv(key);
    return value ? value : fallback;
}

int main() {
    try {
        const std::string conninfo =
            "host=" + env("DB_HOST", "sis-postgres") +
            " port=" + env("POSTGRES_PORT", "5432") +
            " dbname=" + env("POSTGRES_DB", "sis_db") +
            " user=" + env("POSTGRES_USER", "sis_user") +
            " password=" + env("POSTGRES_PASSWORD", "");

        pqxx::connection conn(conninfo);
        pqxx::work tx(conn);
        const pqxx::row row = tx.exec1("SELECT version()");
        std::cout << "Student Information System: connected to PostgreSQL\n"
                  << row[0].c_str() << std::endl;
        tx.commit();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
