cmake_minimum_required(VERSION 3.21)
project(mini-grep LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mini-grep src/main.cpp src/cli.cpp)
add_executable(mini-grep-benchmark benchmarks/benchmark-matcher.cpp)
add_library(warnings INTERFACE)

if(MSVC)
    target_compile_options(warnings INTERFACE /W4 /WX)
else()
    target_compile_options(warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(mini-grep PRIVATE warnings)
target_link_libraries(mini-grep-benchmark PRIVATE warnings)

find_package(Catch2 3 CONFIG REQUIRED)
add_executable(mini-grep-tests
    tests/test-smoke.cpp
    tests/test-matcher.cpp
    tests/test-cli.cpp
    tests/test-thread-queue.cpp
    src/cli.cpp
)
target_link_libraries(mini-grep-tests PRIVATE Catch2::Catch2WithMain warnings)

enable_testing()
add_test(
    NAME cli_line_numbers
    COMMAND mini-grep -n cat "${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
)
add_test(
    NAME cli_no_line_number
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_FILE=${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-no-line-number.cmake"
)
add_test(
    NAME call_without_path
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-missing-path.cmake"
)
add_test(
    NAME call_recursive
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-recursive-directory.cmake"
)
add_test(
    NAME cli_line_insensitive
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_FILE=${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-line-insensitive.cmake"
)
add_test(
    NAME cli_line_number
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_FILE=${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-line-number.cmake"
)
add_test(
    NAME cli_recursive_directory
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_DIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}/filedata"
            "-DTEST_TEXT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-recursive-directory-success.cmake"
)
add_test(
    NAME cli_unreadable_file
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_WORK_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/cli-test-data"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-unreadable-file.cmake"
)
add_test(
    NAME cli_non_latin_file_name
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_WORK_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/cli-test-data"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-non-latin-file-name.cmake"
)
add_test(
    NAME cli_no_match
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            "-DTEST_FILE=${CMAKE_CURRENT_SOURCE_DIR}/filedata/textFile.txt"
            "-DTEST_DIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}/filedata"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-no-match.cmake"
)
add_test(
    NAME cli_help
    COMMAND "${CMAKE_COMMAND}" "-DMINI_GREP_EXECUTABLE=$<TARGET_FILE:mini-grep>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test-cli-help.cmake"
)
include(Catch)
catch_discover_tests(mini-grep-tests)