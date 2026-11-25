execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" -r cat some-file.txt
    RESULT_VARIABLE result
    ERROR_VARIABLE error_output
)

if(NOT "${result}" STREQUAL "1")
    message(FATAL_ERROR "Expected exit code 1, got: ${result}")
endif()

string(STRIP "${error_output}" error_output)
if(NOT error_output STREQUAL "Failed to traverse or read directory: some-file.txt")
    message(FATAL_ERROR "Unexpected error output: ${error_output}")
endif()
