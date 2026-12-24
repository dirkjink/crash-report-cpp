#pragma once

// Internal: the one file of libcrash_report that tests the macros the compiler
// and the platform predefine (_WIN32, __linux__, __clang__, __GNUC__, ...),
// rule PLAT-4. Everything else reads its flags through LIBCRASH_REPORT_IS()
// (rule PLAT-5):
//
//   #if LIBCRASH_REPORT_IS(OS_LINUX)
//
// A flag name that does not exist, or a file that uses LIBCRASH_REPORT_IS()
// without including this header, does not compile. An #ifdef or a macro defined
// as 0 or 1 would compile and silently take the wrong branch
// (docs/guide/platform.md). The flags describe the target of the build, not
// the directory LIBCRASH_REPORT_PLATFORM chose (PLAT-2). Never installed.
//
// The flag name is macro-expanded before it is pasted: a name that is a macro
// itself, such as `linux` with GNU extensions, gives a hard error, not a
// silent one.

// The flags must be macros: only the preprocessor can steer an #include or a
// declaration that does not compile on every target, which constexpr cannot.
// They expand to true or false, which #if evaluates as 1 and 0 in C++ and the
// constants below take without a conversion.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define LIBCRASH_REPORT_CAT_(a, b) a##b
#define LIBCRASH_REPORT_CAT(a, b) LIBCRASH_REPORT_CAT_(a, b)
#define LIBCRASH_REPORT_IS(flag) \
  (LIBCRASH_REPORT_CAT(LIBCRASH_REPORT_FLAG_, flag)())

// Operating system: exactly one flag is true. Linux is the preferred
// platform and the only one supported at present (rule TOOL-2); macOS and
// Windows are recognized so that a project that adds them finds their flags
// here, tested by compiling for them (PLAT-6).
// - Windows: _WIN32, for 32 and 64 bits, MSVC, clang-cl and MinGW alike.
// - macOS: __APPLE__ and __MACH__ also hold for iOS, tvOS and watchOS; the
//   deployment target macro of GCC and Clang is set for macOS only, so no SDK
//   header (<TargetConditionals.h>) is needed.
// - Linux: Android defines __linux__ as well and is no supported platform.
#if defined(_WIN32)
#  define LIBCRASH_REPORT_FLAG_OS_LINUX() false
#  define LIBCRASH_REPORT_FLAG_OS_MACOS() false
#  define LIBCRASH_REPORT_FLAG_OS_WINDOWS() true
#elif defined(__APPLE__) && defined(__MACH__) && \
    defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__)
#  define LIBCRASH_REPORT_FLAG_OS_LINUX() false
#  define LIBCRASH_REPORT_FLAG_OS_MACOS() true
#  define LIBCRASH_REPORT_FLAG_OS_WINDOWS() false
#elif defined(__linux__) && !defined(__ANDROID__)
#  define LIBCRASH_REPORT_FLAG_OS_LINUX() true
#  define LIBCRASH_REPORT_FLAG_OS_MACOS() false
#  define LIBCRASH_REPORT_FLAG_OS_WINDOWS() false
#else
#  error "libcrash_report: unsupported operating system (Linux, macOS, Windows)"
#endif

// Compiler: exactly one flag is true. Clang defines __GNUC__ as well, and as
// clang-cl _MSC_VER, so it is tested first. GCC and Clang are the supported
// compilers (rule TOOL-5); MSVC is recognized like macOS and Windows. Whether
// clang-cl speaks MSVC's dialect is no property of the compiler: OS_WINDOWS
// answers what the Windows ABI needs.
#if defined(__clang__)
#  define LIBCRASH_REPORT_FLAG_COMPILER_CLANG() true
#  define LIBCRASH_REPORT_FLAG_COMPILER_GCC() false
#  define LIBCRASH_REPORT_FLAG_COMPILER_MSVC() false
#elif defined(_MSC_VER)
#  define LIBCRASH_REPORT_FLAG_COMPILER_CLANG() false
#  define LIBCRASH_REPORT_FLAG_COMPILER_GCC() false
#  define LIBCRASH_REPORT_FLAG_COMPILER_MSVC() true
#elif defined(__GNUC__)
#  define LIBCRASH_REPORT_FLAG_COMPILER_CLANG() false
#  define LIBCRASH_REPORT_FLAG_COMPILER_GCC() true
#  define LIBCRASH_REPORT_FLAG_COMPILER_MSVC() false
#else
#  error "libcrash_report: unsupported compiler (GCC, Clang, MSVC)"
#endif

// Architecture: exactly one flag is true. Only windows/ depends on it, for
// the registers a stack walk starts with, and stops on ARCH_OTHER itself;
// everything else builds on every architecture, so none is rejected here.
#if defined(__x86_64__) || defined(_M_X64)
#  define LIBCRASH_REPORT_FLAG_ARCH_X86_64() true
#  define LIBCRASH_REPORT_FLAG_ARCH_X86() false
#  define LIBCRASH_REPORT_FLAG_ARCH_OTHER() false
#elif defined(__i386__) || defined(_M_IX86)
#  define LIBCRASH_REPORT_FLAG_ARCH_X86_64() false
#  define LIBCRASH_REPORT_FLAG_ARCH_X86() true
#  define LIBCRASH_REPORT_FLAG_ARCH_OTHER() false
#else
#  define LIBCRASH_REPORT_FLAG_ARCH_X86_64() false
#  define LIBCRASH_REPORT_FLAG_ARCH_X86() false
#  define LIBCRASH_REPORT_FLAG_ARCH_OTHER() true
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

namespace crash_report::details {
// The flags as constants, for code that compiles on every target and only
// behaves differently: if constexpr instead of #if.
inline constexpr bool os_linux = LIBCRASH_REPORT_IS(OS_LINUX);
inline constexpr bool os_macos = LIBCRASH_REPORT_IS(OS_MACOS);
inline constexpr bool os_windows = LIBCRASH_REPORT_IS(OS_WINDOWS);
inline constexpr bool compiler_clang = LIBCRASH_REPORT_IS(COMPILER_CLANG);
inline constexpr bool compiler_gcc = LIBCRASH_REPORT_IS(COMPILER_GCC);
inline constexpr bool compiler_msvc = LIBCRASH_REPORT_IS(COMPILER_MSVC);

// A version as one number, in the scheme of Boost.Predef's
// BOOST_VERSION_NUMBER: major * 10'000'000 + minor * 100'000 + patch, with
// major and minor up to 99 and patch up to 99999, so it fits 32 bits and
// compares with < and >=.
constexpr int version_number(int major, int minor, int patch) {
  return (major * 10'000'000) + (minor * 100'000) + patch;
}

// The compiler's version: GCC 13.3.0 is version_number(13, 3, 0). MSVC's
// patch is the build number of _MSC_FULL_VER, as in CMake's version of it
// (19.40.33811). Compare it only together with a compiler constant: GCC,
// Clang and MSVC count apart, and Apple Clang counts versions of its own.
#if LIBCRASH_REPORT_IS(COMPILER_CLANG)
inline constexpr int compiler_version =
    version_number(__clang_major__, __clang_minor__, __clang_patchlevel__);
#elif LIBCRASH_REPORT_IS(COMPILER_GCC)
inline constexpr int compiler_version =
    version_number(__GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#else
inline constexpr int compiler_version =
    version_number(_MSC_VER / 100, _MSC_VER % 100, _MSC_FULL_VER % 100'000);
#endif
}  // namespace crash_report::details
