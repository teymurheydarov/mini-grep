execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" -n cat "${TEST_FILE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "Expected exit code 0, got: ${result}")
endif()

string(REPLACE "\r\n" "\n" output "${output}")
string(STRIP "${output}" output)
set(expected_output "mini-grep 0.0.1\n${TEST_FILE}:1:a cat\n${TEST_FILE}:3:another cat")
if(NOT output STREQUAL expected_output)
    message(FATAL_ERROR "Unexpected output: ${output}")
endif()
