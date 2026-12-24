# Workspace (superbuild): composes independent packages. Each package below
# also builds on its own; nothing here is required by them.
cmake_minimum_required(VERSION 3.28...4.4)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then use a preset: cmake --preset dev")
endif()
# The workspace version is the release version: the tag vX.Y.Z and
# "version-semver" in vcpkg.json must match it (.github/workflows/release.yml,
# rule REL-2). The packages keep their
# own versions in their project() calls.
project(crash_report-workspace VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

# Packages enable their tests by default only when top-level; in the
# workspace we want all of them.
set(LIBCRASH_REPORT_BUILD_TESTS ON)
set(CRASH_REPORT_BUILD_TESTS ON)

# Order matters only for if(NOT TARGET ...) lookups: producers first.
# Nested workspaces come before the root's own packages: their packages
# may be producers of the root's, never consumers (docs/spec/layout.md,
# LAY-11). Each sets its own packages' test switches.
add_subdirectory(libcrash_report)
add_subdirectory(crash_report)
