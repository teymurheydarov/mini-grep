cmake_minimum_required(VERSION 3.21)
project(mini-grep LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mini-grep src/main.cpp src/cli.cpp)
add_library(warnings INTERFACE)

if(MSVC)
    target_compile_options(warnings INTERFACE /W4 /WX)
else()
    target_compile_options(warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(mini-grep PRIVATE warnings)

find_package(Catch2 3 CONFIG REQUIRED)
add_executable(mini-grep-tests tests/test-smoke.cpp tests/test-matcher.cpp tests/test-cli.cpp src/cli.cpp)
target_link_libraries(mini-grep-tests PRIVATE Catch2::Catch2WithMain warnings)

enable_testing()
add_test(
    NAME cli_line_numbers
    COMMAND mini-grep -n cat "${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
)
set_tests_properties(cli_line_numbers PROPERTIES
    PASS_REGULAR_EXPRESSION ":[0-9]+:"
)
add_test(
    NAME cli_case_insensitive
    COMMAND mini-grep -i CAT "${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
)
set_tests_properties(cli_case_insensitive PROPERTIES
    PASS_REGULAR_EXPRESSION "a cat"
)
include(Catch)
catch_discover_tests(mini-grep-tests)