#include <libcrash_report/private/platform_config.hpp>

// The flags expected, LIBCRASH_REPORT_TEST_EXPECTED_OS,
// LIBCRASH_REPORT_TEST_EXPECTED_COMPILER and
// LIBCRASH_REPORT_TEST_EXPECTED_ARCH, come from libcrash_report/CMakeLists.txt,
// from CMake's own view of the toolchain.
// cmake/libcrash_report-check-targets.cmake compiles this file for other
// targets as well, syntax only, with LIBCRASH_REPORT_TEST_SYNTAX_ONLY: then the
// checks are a static_assert, since nothing runs. The file includes nothing
// else, so it compiles for a target without its system headers. Read in #if, as
// code reads them; the same file with a flag name that does not exist must not
// compile (the tests libcrash_report.private.platform_config.*).
namespace {
#if LIBCRASH_REPORT_IS(LIBCRASH_REPORT_TEST_EXPECTED_OS)
constexpr bool expected_os_is_set = true;
#else
constexpr bool expected_os_is_set = false;
#endif

#if LIBCRASH_REPORT_IS(LIBCRASH_REPORT_TEST_EXPECTED_COMPILER)
constexpr bool expected_compiler_is_set = true;
#else
constexpr bool expected_compiler_is_set = false;
#endif

#if LIBCRASH_REPORT_IS(LIBCRASH_REPORT_TEST_EXPECTED_ARCH)
constexpr bool expected_arch_is_set = true;
#else
constexpr bool expected_arch_is_set = false;
#endif

#if LIBCRASH_REPORT_IS(ARCH_X86_64) + LIBCRASH_REPORT_IS(ARCH_X86) + \
        LIBCRASH_REPORT_IS(ARCH_OTHER) ==                            \
    1
constexpr bool one_arch = true;
#else
constexpr bool one_arch = false;
#endif

// In #if, true and false count as 1 and 0.
#if LIBCRASH_REPORT_IS(OS_LINUX) + LIBCRASH_REPORT_IS(OS_MACOS) + \
        LIBCRASH_REPORT_IS(OS_WINDOWS) ==                         \
    1
constexpr bool one_os = true;
#else
constexpr bool one_os = false;
#endif

#if LIBCRASH_REPORT_IS(COMPILER_CLANG) + LIBCRASH_REPORT_IS(COMPILER_GCC) + \
        LIBCRASH_REPORT_IS(COMPILER_MSVC) ==                                \
    1
constexpr bool one_compiler = true;
#else
constexpr bool one_compiler = false;
#endif

constexpr int as_count(bool flag) { return flag ? 1 : 0; }

constexpr bool one_os_constant =
    as_count(crash_report::details::os_linux) +
        as_count(crash_report::details::os_macos) +
        as_count(crash_report::details::os_windows) ==
    1;
constexpr bool one_compiler_constant =
    as_count(crash_report::details::compiler_clang) +
        as_count(crash_report::details::compiler_gcc) +
        as_count(crash_report::details::compiler_msvc) ==
    1;

// The scheme of version_number(), at GCC's and at MSVC's shape of version.
constexpr bool version_scheme_holds =
    crash_report::details::version_number(13, 3, 0) == 130'300'000 &&
    crash_report::details::version_number(19, 40, 33'811) == 194'033'811;

// CMake's CMAKE_CXX_COMPILER_VERSION in that scheme, when it is given; for
// the other targets, only that the version was read.
#if defined(LIBCRASH_REPORT_TEST_EXPECTED_COMPILER_VERSION)
constexpr bool version_matches = crash_report::details::compiler_version ==
                                 LIBCRASH_REPORT_TEST_EXPECTED_COMPILER_VERSION;
#else
constexpr bool version_matches = crash_report::details::compiler_version > 0;
#endif

constexpr bool passed =
    expected_arch_is_set && one_arch && expected_os_is_set &&
    expected_compiler_is_set && one_os && one_compiler && one_os_constant &&
    one_compiler_constant && version_scheme_holds && version_matches;

}  // namespace

#if defined(LIBCRASH_REPORT_TEST_SYNTAX_ONLY)
static_assert(passed, "the flags do not name the expected target");
#endif

int main() {
  // What is tested: the platform configuration header reports the operating
  //   system, the compiler and the architecture that CMake found for this
  //   build.
  // Success criteria: the flags of CMake's operating system, compiler and
  //   architecture are true in #if, exactly one flag of each group is true, and
  //   so is exactly one constant of each group in crash_report::details;
  //   compiler_version is CMake's CMAKE_CXX_COMPILER_VERSION as major *
  //   10'000'000 + minor * 100'000 + patch.
  // Why it matters: Clang defines __GNUC__ as well. A header that tested
  //   __GNUC__ first would report GCC in the Clang jobs, and code behind
  //   LIBCRASH_REPORT_IS(COMPILER_GCC) would compile there without a message;
  //   Clang also reports GCC 4.2.1 there, which a version check would take for
  //   GCC's.
  return passed ? 0 : 1;
}
