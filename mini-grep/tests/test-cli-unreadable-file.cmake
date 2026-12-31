# One unreadable file must not hide the matches found in the other files.
set(test_root "${TEST_WORK_DIRECTORY}/unreadable-file")
set(locked_file "${test_root}/locked.txt")

file(REMOVE_RECURSE "${test_root}")
file(WRITE "${test_root}/good.txt" "a cat\n")
file(WRITE "${locked_file}" "a hidden cat\n")

# Take away the right to read the file's content (S-1-1-0 is "Everyone").
# file(CHMOD) cannot undo this on Linux: it reports an unreadable file as missing.
if(CMAKE_HOST_WIN32)
    execute_process(COMMAND icacls "${locked_file}" /deny "*S-1-1-0:(RD)" OUTPUT_QUIET)
else()
    execute_process(COMMAND chmod a-r "${locked_file}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E cat "${locked_file}"
    OUTPUT_VARIABLE locked_content
    ERROR_QUIET
)
execute_process(
    COMMAND "${MINI_GREP_EXECUTABLE}" -r cat "${test_root}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error_output
)

# Give the right back before checking anything, so a failure leaves no locked file behind.
if(CMAKE_HOST_WIN32)
    execute_process(COMMAND icacls "${locked_file}" /remove:d "*S-1-1-0" OUTPUT_QUIET)
else()
    execute_process(COMMAND chmod u+r "${locked_file}")
endif()

if(NOT "${locked_content}" STREQUAL "")
    message(FATAL_ERROR "Test setup failed: ${locked_file} is still readable")
endif()

string(FIND "${output}" "good.txt:a cat" good_match)
if(good_match EQUAL -1)
    message(FATAL_ERROR "The match in good.txt was lost.\nstdout: ${output}\nstderr: ${error_output}")
endif()

if("${error_output}" STREQUAL "")
    message(FATAL_ERROR "The unreadable file was not reported on stderr")
endif()

if("${result}" STREQUAL "0")
    message(FATAL_ERROR "Expected a non-zero exit code for an unreadable file")
endif()
