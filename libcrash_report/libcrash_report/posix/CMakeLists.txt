# Added conditionally from the package root (LIBCRASH_REPORT_PLATFORM).
# Contributes sources and unit tests to the package target only: the target,
# its file sets and all properties are owned by the package root.
target_sources(libcrash_report PRIVATE
  platform.cpp
  signal_code.cpp
  stack_trace.cpp)
if(APPLE)
  target_sources(libcrash_report PRIVATE source_location_macos.cpp)
else()
  target_sources(libcrash_report PRIVATE source_location_linux.cpp)
endif()
if(LIBCRASH_REPORT_COVERAGE)
  # For every program that links the library: the calls are in the library and
  # in the tests.
  target_sources(libcrash_report PRIVATE coverage_exit.cpp)
  target_link_options(libcrash_report INTERFACE LINKER:--wrap=_exit)
endif()
# dladdr(): in libdl before glibc 2.34, nothing to link since.
target_link_libraries(libcrash_report PRIVATE ${CMAKE_DL_LIBS})
libcrash_report_add_unit_test(platform.test.cpp)
if(TARGET libcrash_report.posix.platform.test)
  find_package(Threads REQUIRED)
  target_link_libraries(libcrash_report.posix.platform.test PRIVATE Threads::Threads)
endif()
libcrash_report_add_unit_test(signal_code.test.cpp)
libcrash_report_add_unit_test(stack_trace.test.cpp)
libcrash_report_add_unit_test(write_log.test.cpp)
if(NOT APPLE)
  # macOS has no user-dirs.dirs.
  libcrash_report_add_unit_test(desktop_directory.test.cpp)
  libcrash_report_add_unit_test(source_location_linux.test.cpp)
  if(TARGET libcrash_report.posix.source_location_linux.test)
    # The test expects a file and a line, in every configuration.
    target_compile_options(libcrash_report.posix.source_location_linux.test PRIVATE -g)
  endif()
endif()
