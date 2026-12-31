# Like grep, a search without matches exits with 1. It is not an error, so stderr stays empty.
function(expect_no_match)
    execute_process(
        COMMAND "${MINI_GREP_EXECUTABLE}" ${ARGN}
        RESULT_VARIABLE result
        ERROR_VARIABLE error_output
        OUTPUT_QUIET
    )

    if(NOT "${result}" STREQUAL "1")
        message(FATAL_ERROR "Expected exit code 1 for '${ARGN}', got: ${result}")
    endif()

    if(NOT "${error_output}" STREQUAL "")
        message(FATAL_ERROR "Unexpected error output for '${ARGN}': ${error_output}")
    endif()
endfunction()

expect_no_match(zebra "${TEST_FILE}")
expect_no_match(-r zebra "${TEST_DIRECTORY}")
