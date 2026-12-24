# Functional tests of the program: in-tree against the built target, or
# standalone against an installed binary:
#   cmake -S crash_report/tests -B build/crash_report-tests -DCMAKE_PROGRAM_PATH=<install-prefix>/bin
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(crash_report-tests LANGUAGES NONE)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
if(TARGET crash_report)
  set(crash_report_exe $<TARGET_FILE:crash_report>)
else()
  # Only the given CMAKE_PROGRAM_PATH, never the PATH, and looked up anew
  # on every configure: a stale or system-wide crash_report would test the wrong
  # binary.
  find_program(crash_report_exe crash_report REQUIRED NO_CACHE NO_DEFAULT_PATH
    PATHS ${CMAKE_PROGRAM_PATH})
endif()

# Each test runs the program through expect-crash.cmake, which checks the
# exit code and the log file.
set(logs ${CMAKE_CURRENT_BINARY_DIR}/logs)
set(expect ${CMAKE_COMMAND} -DPROGRAM=${crash_report_exe})
set(expect_script -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-crash.cmake)

# What is tested: the log after a write to an address the program may not
#   use.
# Success criteria: the program exits with 1 and leaves exactly one log file,
#   which names the program, SIGSEGV and at least one stack frame.
# Why it matters: it is the most common crash of a C++ program, run here as a
#   user meets it, with the built or the installed binary.
add_test(NAME crash_report-tests.access-violation
  COMMAND ${expect} -DKIND=access-violation -DLOGS=${logs}/access-violation
    "-DREASON=Caught SIGSEGV: Segmentation Fault" ${expect_script})

# What is tested: the log after a write far behind the end of a vector.
# Success criteria: as for access-violation.
# Why it matters: the invalid address lies outside the range of valid
#   addresses, which the processor reports in another way than a page
#   without access.
add_test(NAME crash_report-tests.out-of-bounds
  COMMAND ${expect} -DKIND=out-of-bounds -DLOGS=${logs}/out-of-bounds
    "-DREASON=Caught SIGSEGV: Segmentation Fault" ${expect_script})

# What is tested: the log after an exception that nothing catches.
# Success criteria: the program exits with 1 and leaves exactly one log file,
#   which names the program, SIGABRT and at least one stack frame.
# Why it matters: std::terminate() ends in abort(), not in a fault of the
#   processor; a handler for faults alone would miss it.
add_test(NAME crash_report-tests.uncaught-exception
  COMMAND ${expect} -DKIND=uncaught-exception -DLOGS=${logs}/uncaught-exception
    "-DREASON=Caught SIGABRT: usually caused by an abort() or assert()" ${expect_script})

# What is tested: the log after std::abort().
# Success criteria: as for uncaught-exception.
# Why it matters: a failed assert() ends this way.
add_test(NAME crash_report-tests.abort
  COMMAND ${expect} -DKIND=abort -DLOGS=${logs}/abort
    "-DREASON=Caught SIGABRT: usually caused by an abort() or assert()" ${expect_script})

# What is tested: a kind of crash that does not exist.
# Success criteria: the program exits with 2 and writes no log file.
# Why it matters: a mistyped argument is no crash, and must not look like one
#   to a script that reads the exit code.
add_test(NAME crash_report-tests.unknown-kind
  COMMAND ${expect} -DEXIT_CODE=2 -DKIND=no-such-kind -DLOGS=${logs}/unknown-kind ${expect_script})

# What is tested: a crash whose log cannot be written, because a file is in
#   the place of the directory.
# Success criteria: the program exits with 1 and says on standard error that
#   it could not write the log.
# Why it matters: a full or missing disk must not make the handler fail
#   silently or crash again; the user has to learn that there is no log.
add_test(NAME crash_report-tests.unwritable-directory
  COMMAND ${expect} -DKIND=abort -DLOGS=${logs}/unwritable-directory -DDIRECTORY=file
    "-DMESSAGE=could not write a log file" ${expect_script})

# What is tested: the log of a program that names no directory.
# Success criteria: the program exits with 1 and leaves exactly one log file
#   in "<HOME>/Desktop/crash_report Crash Logs".
# Why it matters: it is what the README promises, and the only place where
#   the user of such a program looks.
add_test(NAME crash_report-tests.default-directory
  COMMAND ${expect} -DKIND=abort -DLOGS=${logs}/default-directory -DDIRECTORY=default
    "-DREASON=Caught SIGABRT: usually caused by an abort() or assert()" ${expect_script})

# What is tested: neither a directory nor HOME.
# Success criteria: the program exits with 3 and names HOME on standard
#   error, before it crashes.
# Why it matters: the error has to appear when the handler is installed, not
#   as a missing log after a crash.
add_test(NAME crash_report-tests.no-home
  COMMAND ${expect} -DEXIT_CODE=3 -DKIND=abort -DLOGS=${logs}/no-home -DDIRECTORY=no-home
    "-DMESSAGE=HOME is not set" ${expect_script})

# UndefinedBehaviorSanitizer (preset asan) stops the division before the
# signal, and other processors than x86 do not trap on it.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|i[3-6]86)$" AND NOT "${CMAKE_CXX_FLAGS}" MATCHES "-fsanitize=")
  # What is tested: the log after an integer division by zero.
  # Success criteria: the program exits with 1 and leaves exactly one log
  #   file, which names the program, SIGFPE and at least one stack frame.
  # Why it matters: it is what the program does without arguments, so the
  #   first log that a new user sees.
  add_test(NAME crash_report-tests.divide-by-zero
    COMMAND ${expect} -DKIND=divide-by-zero -DLOGS=${logs}/divide-by-zero
      "-DREASON=Caught SIGFPE: " ${expect_script})
endif()

# The handler needs a stack of its own, which neither the platform "generic"
# nor macOS gives it (docs/known-limits.md).
if(NOT APPLE AND NOT "${LIBCRASH_REPORT_PLATFORM}" STREQUAL "generic")
  # What is tested: the log after a recursion without end.
  # Success criteria: as for access-violation.
  # Why it matters: the handler cannot run on the stack that is used up; this
  #   shows with the real program that it has another one, and that a stack
  #   deeper than the log is cut off instead of failing.
  add_test(NAME crash_report-tests.stack-overflow
    COMMAND ${expect} -DKIND=stack-overflow -DLOGS=${logs}/stack-overflow
      "-DREASON=Caught SIGSEGV: Segmentation Fault" ${expect_script})
endif()
