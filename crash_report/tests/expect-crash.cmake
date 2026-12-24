# Runs crash_report with one kind of crash and checks the exit code and the
# log file, for the functional tests in CMakeLists.txt next to this file.
#
#   cmake -DPROGRAM=<path> -DKIND=<kind> -DLOGS=<directory>
#         ["-DREASON=<line>"] -P expect-crash.cmake
#
# With REASON, passes if the program exits with 1 and leaves exactly one log
# file in <directory> that starts with the program's name and holds the line
# <line> and a stack frame ("[0] ") or the note of the platform "generic".
# Without it, passes if the program exits with 2 and leaves no log file.
file(REMOVE_RECURSE "${LOGS}")
execute_process(
  COMMAND "${PROGRAM}" "${KIND}" "${LOGS}"
  RESULT_VARIABLE result
  ERROR_VARIABLE errors)
file(GLOB files "${LOGS}/*")
list(LENGTH files count)

if(NOT DEFINED REASON)
  if(NOT result STREQUAL "2" OR NOT count EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} exited with '${result}' and left ${count} files, expected 2 and none:\n${errors}")
  endif()
  return()
endif()

if(NOT result STREQUAL "1")
  message(FATAL_ERROR "${PROGRAM} exited with '${result}', expected 1:\n${errors}")
endif()
if(NOT count EQUAL 1)
  message(FATAL_ERROR "${PROGRAM} left ${count} files in ${LOGS}, expected one log:\n${errors}")
endif()
file(READ "${files}" log)
string(FIND "${log}" "crash_report v" header)
string(FIND "${log}" "\n${REASON}\n" reason)
string(REGEX MATCH "\n(\\[0\\] |No stack trace: )" trace "${log}")
if(NOT header EQUAL 0 OR reason EQUAL -1 OR trace STREQUAL "")
  message(FATAL_ERROR "the log does not hold name, reason '${REASON}' and stack trace:\n${log}")
endif()
