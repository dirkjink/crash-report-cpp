cmake_minimum_required(VERSION 3.28...4.4)

# In-source builds would drop generated headers (export.hpp, version.hpp)
# right next to the real ones in libcrash_report/libcrash_report/. Checked before project()
# so it fails before compiler detection.
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()

project(libcrash_report VERSION 0.1.0
  DESCRIPTION "Writes a stack trace to a log file when a C++ program crashes"
  LANGUAGES CXX)

# Tests are on by default only when this package is the top-level project.
# A workspace (superbuild) switches them on explicitly; a third-party
# consumer pulling libcrash_report in via add_subdirectory/FetchContent does not.
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBCRASH_REPORT_BUILD_TESTS "Build libcrash_report unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
option(LIBCRASH_REPORT_BUILD_API_DOCS "Add the target libcrash_report_api_docs (requires Doxygen)" OFF)
option(LIBCRASH_REPORT_COVERAGE "Count what runs in a crashed program (GCC with --coverage, posix)" OFF)
option(LIBCRASH_REPORT_FUZZING "Build the fuzz targets as libFuzzer executables (Clang)" OFF)
if(LIBCRASH_REPORT_FUZZING AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "LIBCRASH_REPORT_FUZZING requires Clang (libFuzzer); use the preset fuzz with CXX=clang++")
endif()

include(GenerateExportHeader)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# --- Version compatibility ------------------------------------------------------
# Semantic versioning: a new major version may break the API and ABI, and so
# may every new minor version while the major version is 0. The soname and
# the installed package's compatibility follow that: libcrash_report.so.0.1 and
# SameMinorVersion during 0.x, libcrash_report.so.1 and SameMajorVersion from 1.0 on.
# A consumer built against 0.1 then neither loads nor finds 0.2 (CMK-8,
# CMK-14).
if(PROJECT_VERSION_MAJOR EQUAL 0)
  set(libcrash_report_soversion 0.${PROJECT_VERSION_MINOR})
  set(libcrash_report_compatibility SameMinorVersion)
else()
  set(libcrash_report_soversion ${PROJECT_VERSION_MAJOR})
  set(libcrash_report_compatibility SameMajorVersion)
endif()

# --- Library target -----------------------------------------------------------
# Target name keeps the lib prefix (unique in a workspace), the file name and
# the exported name drop it: libcrash_report.a / libcrash_report.so, imported as crash_report::crash_report.
add_library(libcrash_report)
add_library(crash_report::crash_report ALIAS libcrash_report)
set_target_properties(libcrash_report PROPERTIES
  OUTPUT_NAME               crash_report
  EXPORT_NAME               crash_report
  # Debug and Release installed into one prefix (multi-config) must not
  # overwrite each other: libcrash_reportd.a next to libcrash_report.a.
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libcrash_report_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)

# Generated headers live in the binary tree but keep the <libcrash_report/...> prefix.
generate_export_header(libcrash_report
  BASE_NAME        libcrash_report
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libcrash_report/export.hpp)
configure_file(libcrash_report/version.hpp.in ${PROJECT_BINARY_DIR}/libcrash_report/version.hpp @ONLY)

# All file sets are created here, in the package root, with explicit base dirs.
# A subdirectory that created one first would get its own directory as base
# dir and silently install its headers without the <libcrash_report/...> prefix.
target_sources(libcrash_report
  PRIVATE
    libcrash_report/libcrash_report.cpp
    libcrash_report/private/report.cpp
    libcrash_report/private/signal_text.cpp
    libcrash_report/private/symbols.cpp
    libcrash_report/private/user_dirs.cpp
  # Public API. Base dir is the package root, so the include path is
  # <libcrash_report/...> in the build tree and after installation.
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libcrash_report/libcrash_report.hpp
  # Generated headers need their own file set: base dirs of one file set must
  # not nest, and the binary dir usually sits below the source dir.
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libcrash_report/export.hpp
      ${PROJECT_BINARY_DIR}/libcrash_report/version.hpp
  # Internal headers: usable while building, never installed.
  PRIVATE FILE_SET private TYPE HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libcrash_report/private/platform_config.hpp
      libcrash_report/private/platform.hpp
      libcrash_report/private/report.hpp
      libcrash_report/private/signal_code.hpp
      libcrash_report/private/signal_text.hpp
      libcrash_report/private/source_location.hpp
      libcrash_report/private/stack_trace.hpp
      libcrash_report/private/symbols.hpp
      libcrash_report/private/user_dirs.hpp)

target_compile_features(libcrash_report PUBLIC cxx_std_20)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libcrash_report PUBLIC LIBCRASH_REPORT_STATIC_DEFINE)
endif()

# --- Unit tests -------------------------------------------------------------------
# Unit tests (*.test.cpp next to the code) exercise internals. With hidden
# visibility those symbols are not exported from a shared library, so unit
# tests run in static configurations only; functional tests run in both.
get_target_property(libcrash_report_type libcrash_report TYPE)
if(BUILD_TESTING AND LIBCRASH_REPORT_BUILD_TESTS AND libcrash_report_type STREQUAL "STATIC_LIBRARY")
  set(libcrash_report_unit_tests ON)
else()
  set(libcrash_report_unit_tests OFF)
endif()

# libcrash_report_add_unit_test(<source>): <source> is relative to the calling
# directory, so subdirectories can register their own tests.
# libcrash_report/private/report.test.cpp -> target libcrash_report.private.report.test
function(libcrash_report_add_unit_test source)
  if(NOT libcrash_report_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libcrash_report)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

libcrash_report_add_unit_test(libcrash_report/private/report.test.cpp)
libcrash_report_add_unit_test(libcrash_report/private/signal_text.test.cpp)
libcrash_report_add_unit_test(libcrash_report/private/symbols.test.cpp)
libcrash_report_add_unit_test(libcrash_report/private/user_dirs.test.cpp)

# --- Fuzz targets -------------------------------------------------------------------
# A fuzz target (*.fuzz.cpp next to the code, like a unit test) defines
# libFuzzer's entry point LLVMFuzzerTestOneInput and checks the invariants
# of the code under test (docs/spec/testing.md, TEST-8). It is built one of two
# ways:
# - regression, in every test run and with any compiler: linked with
#   fuzz/regression_main.cpp, it replays the empty input and its corpus
#   fuzz/corpus/<target>/ (static configurations only, as unit tests);
# - with LIBCRASH_REPORT_FUZZING (Clang, preset "fuzz"): a libFuzzer executable,
#   run by the nightly Fuzz workflow.
# libcrash_report/private/symbols.fuzz.cpp -> target libcrash_report.private.symbols.fuzz
function(libcrash_report_add_fuzz_target source)
  file(RELATIVE_PATH name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" name "${name}")
  string(REPLACE "/" "." name "${name}")
  if(LIBCRASH_REPORT_FUZZING)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE libcrash_report)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer)
  elseif(libcrash_report_unit_tests)
    add_executable(${name} ${source} ${PROJECT_SOURCE_DIR}/fuzz/regression_main.cpp)
    target_link_libraries(${name} PRIVATE libcrash_report)
    add_test(NAME ${name} COMMAND ${name} ${PROJECT_SOURCE_DIR}/fuzz/corpus/${name})
  endif()
endfunction()

libcrash_report_add_fuzz_target(libcrash_report/private/symbols.fuzz.cpp)
libcrash_report_add_fuzz_target(libcrash_report/private/user_dirs.fuzz.cpp)

# --- Platform-specific implementation ---------------------------------------------
# The one place where a subdirectory gets its own CMakeLists.txt: it is added
# conditionally. It only contributes sources and unit tests to libcrash_report; target,
# file sets and properties stay here.
# The values are those the target can build: windows/ needs the Windows API,
# posix/ a POSIX system. So on Linux, CI builds and tests every value offered
# (PLAT-2), and windows/ is built on Windows only, untested at present
# (TOOL-2, docs/decisions/0006-crash-report-platforms.md).
set(LIBCRASH_REPORT_PLATFORM "auto" CACHE STRING "Platform implementation: auto, posix or windows (the target's) or generic")
if(WIN32)
  set(libcrash_report_native windows)
elseif(UNIX)
  set(libcrash_report_native posix)
else()
  set(libcrash_report_native generic)
endif()
set(libcrash_report_platforms ${libcrash_report_native} generic)
list(REMOVE_DUPLICATES libcrash_report_platforms)
set_property(CACHE LIBCRASH_REPORT_PLATFORM PROPERTY STRINGS auto ${libcrash_report_platforms})
if(LIBCRASH_REPORT_PLATFORM STREQUAL "auto")
  set(libcrash_report_platform ${libcrash_report_native})
elseif(LIBCRASH_REPORT_PLATFORM IN_LIST libcrash_report_platforms)
  set(libcrash_report_platform ${LIBCRASH_REPORT_PLATFORM})
else()
  list(JOIN libcrash_report_platforms ", " libcrash_report_platforms)
  message(FATAL_ERROR "LIBCRASH_REPORT_PLATFORM must be auto or one of "
                      "${libcrash_report_platforms} for this target, not '${LIBCRASH_REPORT_PLATFORM}'")
endif()
add_subdirectory(libcrash_report/${libcrash_report_platform})

# --- Dependencies -----------------------------------------------------------------
# On Linux, libbacktrace reads the debug information. It is linked here, not
# in posix/, because find_package() defines its target for this directory only.
# The name is vcpkg's: libbacktrace itself has no CMake package.
set(libcrash_report_dependencies "")
if(libcrash_report_platform STREQUAL "posix" AND NOT APPLE)
  if(NOT TARGET unofficial::libbacktrace::libbacktrace)
    find_package(unofficial-libbacktrace CONFIG REQUIRED)
  endif()
  target_link_libraries(libcrash_report PRIVATE unofficial::libbacktrace::libbacktrace)
  if(libcrash_report_type STREQUAL "STATIC_LIBRARY")
    # Private, but whoever links the static library links it too.
    set(libcrash_report_dependencies "find_dependency(unofficial-libbacktrace CONFIG)")
  else()
    # Not part of our ABI: a program may link a libbacktrace of its own.
    target_link_options(libcrash_report PRIVATE LINKER:--exclude-libs,libbacktrace.a)
  endif()
endif()

# --- Platform configuration ---------------------------------------------------------
# libcrash_report/private/platform_config.hpp is the one file that tests the
# compiler's and the platform's macros (PLAT-4); code reads its flags with
# LIBCRASH_REPORT_IS(<flag>) (PLAT-5). Its unit test compares the flags with what
# CMake found; the tests below it show that a mistake does not compile and,
# with Clang, that the header names every target it knows (PLAT-6). They call
# the compiler directly with GCC's and Clang's options, so not with MSVC's
# (TOOL-5).
if(libcrash_report_unit_tests)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(libcrash_report_expected_os OS_LINUX)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(libcrash_report_expected_os OS_MACOS)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(libcrash_report_expected_os OS_WINDOWS)
  else()
    set(libcrash_report_expected_os UNSUPPORTED_OS)
  endif()
  if(CMAKE_CXX_COMPILER_ID MATCHES "^(Clang|AppleClang|IntelLLVM)$")
    set(libcrash_report_expected_compiler COMPILER_CLANG)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(libcrash_report_expected_compiler COMPILER_GCC)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(libcrash_report_expected_compiler COMPILER_MSVC)
  else()
    set(libcrash_report_expected_compiler UNSUPPORTED_COMPILER)
  endif()
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "^([xX]86_64|[aA][mM][dD]64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(libcrash_report_expected_arch ARCH_X86_64)
  elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^([xX]86_64|[aA][mM][dD]64|i[3-6]86|[xX]86)$" AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(libcrash_report_expected_arch ARCH_X86)
  else()
    set(libcrash_report_expected_arch ARCH_OTHER)
  endif()
  # CMAKE_CXX_COMPILER_VERSION as crash_report::details::compiler_version counts:
  # major * 10'000'000 + minor * 100'000 + patch (13.3.0, 19.40.33811.0).
  string(REGEX MATCH "^([0-9]+)(\\.([0-9]+))?(\\.([0-9]+))?" unused "${CMAKE_CXX_COMPILER_VERSION}")
  set(libcrash_report_version_parts "${CMAKE_MATCH_1}" "${CMAKE_MATCH_3}" "${CMAKE_MATCH_5}")
  list(TRANSFORM libcrash_report_version_parts REPLACE "^$" "0")
  list(GET libcrash_report_version_parts 0 libcrash_report_major)
  list(GET libcrash_report_version_parts 1 libcrash_report_minor)
  list(GET libcrash_report_version_parts 2 libcrash_report_patch)
  math(EXPR libcrash_report_expected_compiler_version
    "${libcrash_report_major} * 10000000 + ${libcrash_report_minor} * 100000 + ${libcrash_report_patch}")
  libcrash_report_add_unit_test(libcrash_report/private/platform_config.test.cpp)
  target_compile_definitions(libcrash_report.private.platform_config.test PRIVATE
    LIBCRASH_REPORT_TEST_EXPECTED_OS=${libcrash_report_expected_os}
    LIBCRASH_REPORT_TEST_EXPECTED_COMPILER=${libcrash_report_expected_compiler}
    LIBCRASH_REPORT_TEST_EXPECTED_ARCH=${libcrash_report_expected_arch}
    LIBCRASH_REPORT_TEST_EXPECTED_COMPILER_VERSION=${libcrash_report_expected_compiler_version})
endif()
if(libcrash_report_unit_tests AND NOT MSVC)
  set(libcrash_report_compile_check ${CMAKE_COMMAND}
    -DCOMPILER=${CMAKE_CXX_COMPILER} -DINCLUDE_DIR=${PROJECT_SOURCE_DIR})
  set(libcrash_report_compile_check_script -P ${PROJECT_SOURCE_DIR}/cmake/libcrash_report-expect-compile-error.cmake)

  # What is tested: a flag name that does not exist, read in #if.
  # Success criteria: platform_config.test.cpp with the flag OS_LINUXX does
  #   not compile, and the diagnostic is the preprocessor's (GCC: "missing
  #   binary operator", Clang: the undefined LIBCRASH_REPORT_FLAG_OS_LINUXX).
  # Why it matters: with #ifdef or a flag defined as 0 or 1, a mistyped name
  #   is false and the code silently takes the other branch (PLAT-5).
  add_test(NAME libcrash_report.private.platform_config.unknown-flag
    COMMAND ${libcrash_report_compile_check}
      "-DOPTIONS=-DLIBCRASH_REPORT_TEST_EXPECTED_OS=OS_LINUXX -DLIBCRASH_REPORT_TEST_EXPECTED_COMPILER=${libcrash_report_expected_compiler} -DLIBCRASH_REPORT_TEST_EXPECTED_ARCH=${libcrash_report_expected_arch}"
      -DSOURCE=${PROJECT_SOURCE_DIR}/libcrash_report/private/platform_config.test.cpp
      "-DEXPECTED=missing binary operator|LIBCRASH_REPORT_FLAG_OS_LINUXX"
      ${libcrash_report_compile_check_script})

  # What is tested: a file that reads a flag without including the header.
  # Success criteria: platform_config_not_included.cpp does not compile, and
  #   the diagnostic is the preprocessor's (GCC: "missing binary operator",
  #   Clang: the undefined LIBCRASH_REPORT_IS).
  # Why it matters: a forgotten include would otherwise make every flag false
  #   in that file, the mistake -Wundef catches only where whoever builds
  #   switches it on (PLAT-5).
  add_test(NAME libcrash_report.private.platform_config.not-included
    COMMAND ${libcrash_report_compile_check}
      -DSOURCE=${PROJECT_SOURCE_DIR}/libcrash_report/private/platform_config_not_included.cpp
      "-DEXPECTED=missing binary operator|LIBCRASH_REPORT_IS"
      ${libcrash_report_compile_check_script})

  # What is tested: the header on a target it does not know, simulated by
  #   removing the macros it recognizes an operating system by (__linux__,
  #   __APPLE__, _WIN32), so that the test holds on each of them.
  # Success criteria: platform_config.test.cpp does not compile, with the
  #   header's own message "unsupported operating system".
  # Why it matters: a target the header does not know must stop the build,
  #   not leave every operating system flag undefined or false (PLAT-4).
  add_test(NAME libcrash_report.private.platform_config.unsupported-os
    COMMAND ${libcrash_report_compile_check}
      "-DOPTIONS=-U__linux__ -U__APPLE__ -U_WIN32 -DLIBCRASH_REPORT_TEST_EXPECTED_OS=${libcrash_report_expected_os} -DLIBCRASH_REPORT_TEST_EXPECTED_COMPILER=${libcrash_report_expected_compiler} -DLIBCRASH_REPORT_TEST_EXPECTED_ARCH=${libcrash_report_expected_arch}"
      -DSOURCE=${PROJECT_SOURCE_DIR}/libcrash_report/private/platform_config.test.cpp
      "-DEXPECTED=unsupported operating system"
      ${libcrash_report_compile_check_script})
endif()
if(libcrash_report_unit_tests AND NOT MSVC AND CMAKE_CXX_COMPILER_ID MATCHES "^(Clang|AppleClang)$")
  # What is tested: the header compiled for Linux, macOS, Windows with
  #   clang-cl and with MinGW, MSVC and GCC simulated there, and for Android
  #   and iOS, with Clang's --target (cmake/libcrash_report-check-targets.cmake).
  # Success criteria: each known target compiles with the flags of its
  #   operating system and compiler, checked by a static_assert, and Android
  #   and iOS stop with "unsupported operating system".
  # Why it matters: the required CI jobs build on Linux only (TOOL-2), and
  #   none builds on Windows; this is the one check in them that the macOS
  #   and Windows branches name their targets, from the macros Clang
  #   predefines for them (PLAT-6).
  add_test(NAME libcrash_report.private.platform_config.targets
    COMMAND ${CMAKE_COMMAND}
      -DCOMPILER=${CMAKE_CXX_COMPILER} -DINCLUDE_DIR=${PROJECT_SOURCE_DIR}
      -DSOURCE=${PROJECT_SOURCE_DIR}/libcrash_report/private/platform_config.test.cpp
      -P ${PROJECT_SOURCE_DIR}/cmake/libcrash_report-check-targets.cmake)
endif()

# --- API reference ----------------------------------------------------------------
if(LIBCRASH_REPORT_BUILD_API_DOCS)
  include(cmake/libcrash_report-api-docs.cmake)
endif()

# --- Installation and package export -------------------------------------------
install(TARGETS libcrash_report EXPORT libcrash_report-targets
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libcrash_report-targets
  NAMESPACE   crash_report::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcrash_report)
configure_package_config_file(cmake/libcrash_report-config.cmake.in
  ${PROJECT_BINARY_DIR}/libcrash_report-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcrash_report)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libcrash_report-config-version.cmake
  COMPATIBILITY ${libcrash_report_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libcrash_report-config.cmake
    ${PROJECT_BINARY_DIR}/libcrash_report-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcrash_report)

# --- Functional tests -------------------------------------------------------------
if(BUILD_TESTING AND LIBCRASH_REPORT_BUILD_TESTS)
  if(NOT libcrash_report_unit_tests)
    message(STATUS "libcrash_report: shared build, unit tests skipped (functional tests still run)")
  endif()
  add_subdirectory(tests)
endif()
