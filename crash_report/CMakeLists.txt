cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
project(crash_report VERSION 0.1.0 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(CRASH_REPORT_BUILD_TESTS "Build crash_report unit and functional tests" ${PROJECT_IS_TOP_LEVEL})

include(GNUInstallDirs)

# In a workspace build the target comes from the sibling package; standalone
# it is found as an installed package. Same name in both cases.
if(NOT TARGET crash_report::crash_report)
  find_package(libcrash_report 0.1 CONFIG REQUIRED)
endif()

# Everything except main() goes into an object library, so unit tests can link
# the program's internals without a second compilation.
add_library(crash_report_objects OBJECT)
target_sources(crash_report_objects
  PRIVATE
    crash_report/arguments.cpp
    crash_report/crash.cpp
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      crash_report/arguments.hpp
      crash_report/crash.hpp)
target_compile_features(crash_report_objects PUBLIC cxx_std_20)
target_link_libraries(crash_report_objects PUBLIC crash_report::crash_report)

add_executable(crash_report crash_report/crash_report.cpp)
target_link_libraries(crash_report PRIVATE crash_report_objects)

# CMake strips the build RPATH on install. A relative install RPATH keeps a
# shared libcrash_report in the same prefix loadable and the install relocatable
# ($ORIGIN, on macOS @loader_path).
if(APPLE)
  set(crash_report_origin @loader_path)
else()
  set(crash_report_origin $ORIGIN)
endif()
file(RELATIVE_PATH crash_report_bin_to_lib
  ${CMAKE_INSTALL_FULL_BINDIR} ${CMAKE_INSTALL_FULL_LIBDIR})
set_target_properties(crash_report PROPERTIES
  INSTALL_RPATH ${crash_report_origin}/${crash_report_bin_to_lib})

if(MINGW)
  # addr2line finds an address only if the program is loaded where it was
  # linked to be (README, "Windows").
  target_link_options(crash_report PRIVATE -Wl,--disable-dynamicbase)
endif()

install(TARGETS crash_report)

if(BUILD_TESTING AND CRASH_REPORT_BUILD_TESTS)
  add_executable(crash_report.arguments.test crash_report/arguments.test.cpp)
  target_link_libraries(crash_report.arguments.test PRIVATE crash_report_objects)
  add_test(NAME crash_report.arguments.test COMMAND crash_report.arguments.test)

  add_subdirectory(tests)
endif()
