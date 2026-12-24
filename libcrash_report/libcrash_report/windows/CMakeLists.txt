# Added conditionally from the package root (LIBCRASH_REPORT_PLATFORM), on
# Windows only: no supported platform builds it (TOOL-2).
# Contributes sources and unit tests to the package target only: the target,
# its file sets and all properties are owned by the package root.
target_sources(libcrash_report PRIVATE platform.cpp)
target_compile_definitions(libcrash_report PRIVATE UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(libcrash_report PRIVATE dbghelp ole32 shell32 uuid)
libcrash_report_add_unit_test(platform.test.cpp)
