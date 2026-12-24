# Platform code

Rules for code that depends on the build target: the directories that
hold code for one platform and the switch between them, and the build
configuration header that tests the target where a preprocessor condition
remains. Keywords and the rule format: [specification](index.md). Reasons
and the procedure for adding a platform: [platform guide](../guide/platform.md).
Which platforms the workspace supports is [TOOL-2](toolset.md#tool-2);
how a conditionally added subdirectory is built,
[CMK-11](cmake.md#cmk-11); the POSIX feature macro and the fallback of a
compiler builtin, [CODE-2](code.md#code-2).

## Platform directories

### PLAT-1: Platform code in translation units of its own {#plat-1}

Code that compiles only for some operating systems, compilers or
architectures SHOULD live in a directory of its own (such as `posix/` and
`generic/`) that the package's `CMakeLists.txt` adds for the target. A
preprocessor condition on the build target SHOULD be used only where such
a directory cannot do the job: around an `#include`, around a
declaration, or for a few lines that would otherwise duplicate a file.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Platform directories](../guide/platform.md#directories)

### PLAT-2: One switch chooses the platform directory {#plat-2}

A package with platform directories MUST choose among them with the cache
variable `<PKG>_PLATFORM`: its default `auto` picks the directory for the
target, the cache property `STRINGS` lists its values, and any other value
MUST stop the configuration with `FATAL_ERROR`. The package MUST add
exactly the chosen directory, which has a `CMakeLists.txt` of its own
([CMK-11](cmake.md#cmk-11)).

- *Enforced by:* [platform switches](enforcement.md#platforms) (`auto`,
  every value, a value outside them); [review](enforcement.md#review)
  (exactly the chosen directory added)
- *Rationale:* [The switch](../guide/platform.md#switch)

### PLAT-3: One declaration, one definition per platform {#plat-3}

What differs per platform MUST be declared once, in a header in
`private/` (in `details/` if a public header needs it,
[LAY-4](layout.md#lay-4)), and defined in every platform directory, in the
namespace `details` of the package ([CODE-16](code.md#code-16)). Every
platform directory MUST have a unit test of its own
([TEST-1](testing.md#test-1)).

- *Enforced by:* [platform switches](enforcement.md#platforms) (every
  directory built and tested); [review](enforcement.md#review) (a unit
  test for every directory)
- *Rationale:* [The interface](../guide/platform.md#interface)

## The platform configuration header

### PLAT-4: One header tests the build target {#plat-4}

The macros that a compiler, a platform or its C and C++ libraries
predefine for the build target (`_WIN32`, `__linux__`, `__clang__`,
`__GNUC__`, `_MSC_VER`, `__x86_64__`, `__GLIBCXX__`, …) MUST be tested only
in the package's platform configuration header:
`<pkg>/<pkg>/private/platform_config.hpp`, or
`<pkg>/<pkg>/details/platform_config.hpp` if a public header needs it
([LAY-4](layout.md#lay-4)); `platform_config.h` in a C package. A package MUST
have at most one. The header MUST stop the build with `#error` on a target
it does not know. Standard feature tests (`__has_include`,
`__has_cpp_attribute`, `__cplusplus`, `__cpp_*`, `__cpp_lib_*`) test no
build target and MAY be used anywhere.

- *Enforced by:* [layout checker](enforcement.md#layout) (heuristic: the
  preprocessor lines); [review](enforcement.md#review) (the `#error`)
- *Rationale:* [The platform configuration header](../guide/platform.md#platform-config)

### PLAT-5: Flags are read through `<PKG>_IS()` {#plat-5}

The platform configuration header MUST define each yes-or-no property of
the target it knows as a function-like macro `<PKG>_FLAG_<NAME>()` that
expands to `true` or `false` (in C to `1` or `0`), and the macro
`<PKG>_IS(<NAME>)` that reads one (`LIBCRASH_REPORT_IS(OS_LINUX)`). Every other
file MUST read a flag through `<PKG>_IS()` only, and MUST NOT test it with
`#ifdef`, `#ifndef` or `defined()`. A property with a value, such as the
compiler's version, MAY be a constant in the namespace `details`
(`crash_report::details::compiler_version`).

- *Enforced by:* [layout checker](enforcement.md#layout) (`#ifdef`,
  `#ifndef` and `defined()` of a flag);
  [compiler warnings as errors](enforcement.md#compile) (an unknown flag
  or a missing include does not compile)
- *Rationale:* [Flags](../guide/platform.md#flags)

### PLAT-6: The platform configuration header is tested {#plat-6}

A package with a platform configuration header MUST have a unit test that
compares its flags with the target CMake found (`CMAKE_SYSTEM_NAME`,
`CMAKE_CXX_COMPILER_ID`) and its compiler version, if it has one, with
`CMAKE_CXX_COMPILER_VERSION`, and tests that show, by the compiler's exit code
and its diagnostic, that a mistyped flag, a file that reads a flag without
the header, and a target the header does not know do not compile. Where
the compiler is Clang, a test MUST also compile the header with `--target`
for every operating system it knows and check the flags it reports.

- *Enforced by:* [unit and functional tests](enforcement.md#tests);
  [review](enforcement.md#review) (that the tests exist)
- *Rationale:* [Tests](../guide/platform.md#tests)

## Former IDs

None: [decision record 0004](../decisions/0004-platform-code.md) set up
this area, and its rules had no identifiers before.
