execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" cat
    RESULT_VARIABLE result
    ERROR_VARIABLE error_output
)

if(NOT "${result}" STREQUAL "1")
    message(FATAL_ERROR "Expected exit code 1, got: ${result}")
endif()

string(STRIP "${error_output}" error_output)
if(NOT error_output STREQUAL "Error: Pattern and path are required")
    message(FATAL_ERROR "Unexpected error output: ${error_output}")
endif()
