# Added conditionally from the package root (LIBCRASH_REPORT_PLATFORM).
# Contributes sources and unit tests to the package target only: the target,
# its file sets and all properties are owned by the package root.
target_sources(libcrash_report PRIVATE platform.cpp)
libcrash_report_add_unit_test(platform.test.cpp)
