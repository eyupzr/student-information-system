cmake_minimum_required(VERSION 3.16)
project(sis CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED libpqxx)

add_library(sislib src/student_repository.cpp)
target_include_directories(sislib PUBLIC include ${PQXX_INCLUDE_DIRS})
target_link_libraries(sislib PUBLIC ${PQXX_LIBRARIES})

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sislib)

enable_testing()
add_executable(sis_tests tests/test_main.cpp)
target_link_libraries(sis_tests PRIVATE sislib)
add_test(NAME unit COMMAND sis_tests unit)
add_test(NAME integration COMMAND sis_tests integration)
