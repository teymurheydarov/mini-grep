# --help prints the usage with every option to stdout and succeeds.
execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" --help
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error_output
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "Expected exit code 0, got: ${result}\nstderr: ${error_output}")
endif()

if(NOT "${output}" MATCHES "[Uu]sage")
    message(FATAL_ERROR "Missing usage line in output: ${output}")
endif()

foreach(option -i -n -r --include --exclude)
    if(NOT "${output}" MATCHES "(^|[^-a-z])${option}([^a-z]|$)")
        message(FATAL_ERROR "Option ${option} is missing in output: ${output}")
    endif()
endforeach()
