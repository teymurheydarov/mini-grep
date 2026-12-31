# A file name outside the Windows code page must not abort the search.
# Only the matched text is checked, not how the name itself is encoded in the output.
set(test_root "${TEST_WORK_DIRECTORY}/non-latin-file-name")

file(REMOVE_RECURSE "${test_root}")
file(WRITE "${test_root}/plain.txt" "plain cat\n")
file(WRITE "${test_root}/日本.txt" "japanese cat\n")

execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" -r cat "${test_root}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error_output
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "Expected exit code 0, got: ${result}\nstderr: ${error_output}")
endif()

foreach(expected_match "plain.txt:plain cat" ".txt:japanese cat")
    string(FIND "${output}" "${expected_match}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Missing '${expected_match}' in output: ${output}")
    endif()
endforeach()
