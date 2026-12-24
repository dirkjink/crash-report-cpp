# Runs crash_report with one kind of crash and checks the exit code and the
# log file, for the functional tests in CMakeLists.txt next to this file.
#
#   cmake -DPROGRAM=<path> -DKIND=<kind> -DLOGS=<directory>
#         [-DEXIT_CODE=<code>] ["-DREASON=<line>"] ["-DMESSAGE=<text>"]
#         [-DDIRECTORY=argument|default|no-home|file] -P expect-crash.cmake
#
# Passes if the program exits with <code>, 1 if not given, and writes <text>
# to its standard error. With REASON, it must also leave exactly one log file
# that starts with the program's name and holds a line that starts with
# <line>, and a stack frame ("[0] ") or the note of the platform "generic"; without, no log file.
#
# DIRECTORY says how the program gets its directory:
#   argument  <directory> on the command line (if not given)
#   default   not at all, with <directory> as HOME
#   no-home   not at all, and without HOME
#   file      on the command line, but a file is in its place
if(NOT DEFINED EXIT_CODE)
  set(EXIT_CODE 1)
endif()
if(NOT DEFINED DIRECTORY)
  set(DIRECTORY argument)
endif()

file(REMOVE_RECURSE "${LOGS}")
set(arguments "${KIND}")
set(environment --unset=XDG_CONFIG_HOME)
set(log_directory "${LOGS}")
if(DIRECTORY STREQUAL "argument")
  list(APPEND arguments "${LOGS}")
elseif(DIRECTORY STREQUAL "default")
  list(APPEND environment "HOME=${LOGS}")
  set(log_directory "${LOGS}/Desktop/crash_report Crash Logs")
elseif(DIRECTORY STREQUAL "no-home")
  list(APPEND environment --unset=HOME)
elseif(DIRECTORY STREQUAL "file")
  file(WRITE "${LOGS}" "")
  list(APPEND arguments "${LOGS}")
else()
  message(FATAL_ERROR "unknown DIRECTORY '${DIRECTORY}'")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env ${environment} "${PROGRAM}" ${arguments}
  RESULT_VARIABLE result
  ERROR_VARIABLE errors)
file(GLOB files "${log_directory}/*")
list(LENGTH files count)

if(NOT result STREQUAL EXIT_CODE)
  message(FATAL_ERROR "${PROGRAM} exited with '${result}', expected ${EXIT_CODE}:\n${errors}")
endif()
if(DEFINED MESSAGE)
  string(FIND "${errors}" "${MESSAGE}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "${PROGRAM} did not write '${MESSAGE}' to standard error:\n${errors}")
  endif()
endif()
if(NOT DEFINED REASON)
  if(NOT count EQUAL 0)
    message(FATAL_ERROR "${PROGRAM} left ${count} files in ${log_directory}, expected none:\n${errors}")
  endif()
  return()
endif()

if(NOT count EQUAL 1)
  message(FATAL_ERROR "${PROGRAM} left ${count} files in ${log_directory}, expected one log:\n${errors}")
endif()
file(READ "${files}" log)
string(FIND "${log}" "crash_report v" header)
string(FIND "${log}" "\n${REASON}" reason)
string(REGEX MATCH "\n(\\[0\\] |No stack trace: )" trace "${log}")
if(NOT header EQUAL 0 OR reason EQUAL -1 OR trace STREQUAL "")
  message(FATAL_ERROR "the log does not hold name, reason '${REASON}' and stack trace:\n${log}")
endif()
