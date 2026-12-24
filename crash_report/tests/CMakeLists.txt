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
# exit code and the log file. Two kinds of crash have no test here:
# divide-by-zero is stopped by UndefinedBehaviorSanitizer in the preset asan
# before the signal and does not trap on ARM; stack-overflow leaves no log
# with the platform "generic". The unit tests in libcrash_report/posix/ cover
# both reasons.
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
  COMMAND ${expect} -DKIND=no-such-kind -DLOGS=${logs}/unknown-kind ${expect_script})
