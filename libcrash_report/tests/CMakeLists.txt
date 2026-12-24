# Functional tests: build in-tree (via add_subdirectory) or standalone against
# an installed libcrash_report:
#   cmake -S libcrash_report/tests -B build/tests -DCMAKE_PREFIX_PATH=<install-prefix>
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(libcrash_report-tests LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
# In-tree the alias already exists; standalone it comes from the package.
if(NOT TARGET crash_report::crash_report)
  find_package(libcrash_report 0.1 CONFIG REQUIRED)
endif()

foreach(test IN ITEMS basics)
  add_executable(libcrash_report-tests.${test} ${test}/driver.cpp)
  target_link_libraries(libcrash_report-tests.${test} PRIVATE crash_report::crash_report)
  add_test(NAME libcrash_report-tests.${test} COMMAND libcrash_report-tests.${test})
endforeach()
