execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" -r cat some-file.txt
    RESULT_VARIABLE result
    ERROR_VARIABLE error_output
)

if(NOT "${result}" STREQUAL "2")
    message(FATAL_ERROR "Expected exit code 2, got: ${result}")
endif()

string(STRIP "${error_output}" error_output)
if(NOT error_output STREQUAL "Recursive directory search is not supported yet")
    message(FATAL_ERROR "Unexpected error output: ${error_output}")
endif()
