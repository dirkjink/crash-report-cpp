# Added conditionally from the package root (LIBCRASH_REPORT_PLATFORM).
# Contributes sources and unit tests to the package target only: the target,
# its file sets and all properties are owned by the package root.
target_sources(libcrash_report PRIVATE
  platform.cpp
  signal_code.cpp
  stack_trace.cpp)
# dladdr() and dladdr1(): in libdl before glibc 2.34, nothing to link since.
target_link_libraries(libcrash_report PRIVATE ${CMAKE_DL_LIBS})
libcrash_report_add_unit_test(platform.test.cpp)
libcrash_report_add_unit_test(signal_code.test.cpp)
