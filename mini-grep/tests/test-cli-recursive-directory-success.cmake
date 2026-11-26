execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" -r -n cat "${TEST_DIRECTORY}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "Expected exit code 0, got: ${result}")
endif()

string(REPLACE "\r\n" "\n" output "${output}")
string(REPLACE "\\" "/" output "${output}")
string(REPLACE "\\" "/" TEST_TEXT_FILE "${TEST_TEXT_FILE}")
string(STRIP "${output}" output)

string(FIND "${output}" "${TEST_TEXT_FILE}:1:a cat" first_match)
if(first_match EQUAL -1)
    message(FATAL_ERROR "Missing first recursive match in output: ${output}")
endif()

string(FIND "${output}" "${TEST_TEXT_FILE}:3:another cat" second_match)
if(second_match EQUAL -1)
    message(FATAL_ERROR "Missing second recursive match in output: ${output}")
endif()
