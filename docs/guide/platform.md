# Platform code explained

Why code that depends on the build target is organized the way it is, and
how a platform is added. The rules are in the specification:
[platform code](../spec/platform.md) (PLAT-1 to PLAT-6). Which platforms
the workspace supports is [TOOL-2](../spec/toolset.md#tool-2): Linux is
preferred and at present the only one, with GCC and Clang
([TOOL-5](../spec/toolset.md#tool-5)); others remain possible. Statements marked
*(tested)* were verified on this workspace with the tool versions of
[toolset](../spec/toolset.md).

The order of preference is the order of this page: a directory per
platform first; where a file cannot be split, one header that knows the
target and flags that fail loudly.

## Platform directories {#directories}

**A directory per platform, not `#ifdef` per line**
([PLAT-1](../spec/platform.md#plat-1)). Every file then compiles
completely for the platform it is written for; no branch rots unseen
because no build compiles it, and clang-tidy and the IDE see the code that
runs. In `libcrash_report`, `posix/platform.cpp` and `generic/platform.cpp`
define the same function, and the package builds one of them.

`if constexpr` is no substitute: outside a template the discarded branch
is still checked, so a call to a function that only one platform declares
does not compile on the others ("'CreateFileW' was not declared in this
scope" with GCC, "use of undeclared identifier" with Clang, *tested*), and
an `#include` cannot depend on it at all. It fits code that compiles
everywhere and only behaves differently; the constants of the build
configuration header serve it ([flags](#flags)).

## The switch {#switch}

**One cache variable chooses the directory**
([PLAT-2](../spec/platform.md#plat-2)): `LIBCRASH_REPORT_PLATFORM` in
`libcrash_report/CMakeLists.txt`, section "Platform-specific implementation".
How a conditionally added directory is built, and why the package root
keeps the target, is in the
[structure guide](structure.md#subdirectories) ([CMK-11](../spec/cmake.md#cmk-11)).

- **`auto` by default:** a build that sets nothing gets the directory for
  its target, `posix` where CMake reports `UNIX`, `generic` elsewhere.
- **A cache variable, not a fixed choice:** a build can take another
  directory than `auto` would, such as the portable fallback on Linux;
  with `-DLIBCRASH_REPORT_PLATFORM=generic`, `libcrash_report.generic.platform.test`
  runs instead of the POSIX test *(tested)*.
- **`STRINGS`** offers the values as a list in `ccmake` and `cmake-gui`.
- **`FATAL_ERROR` on any other value:** a mistyped value would otherwise
  build a directory nobody chose, or none.
  `-DLIBCRASH_REPORT_PLATFORM=posx` stops with "LIBCRASH_REPORT_PLATFORM must be auto,
  posix or generic, not 'posx'" *(tested)*.

**CI builds every value**, not only the one `auto` picks: the job
"Platform switches" ([platform switches](../spec/enforcement.md#platforms))
runs `.github/scripts/check-platforms.sh`. It configures the preset `ci`
once and finds the switches in the cache, where CMake keeps a variable's
`STRINGS` (`LIBCRASH_REPORT_PLATFORM-STRINGS:INTERNAL=auto;posix;generic`), so
the workflow keeps no list of packages or values. For each switch it
checks that the values include `auto`, builds and tests every other value
with the preset `ci`, and expects `not-a-platform` to stop the
configuration. A broken `generic/platform.cpp`, a switch that accepts any
value, and `STRINGS` without `auto` each make it fail with the rule's ID
*(tested)*. Since Linux is at present the only supported
platform, every value has to build there; a directory that cannot is code
that no supported platform tests.

## The interface {#interface}

**One declaration, one definition per platform**
([PLAT-3](../spec/platform.md#plat-3)): `libcrash_report/private/platform.hpp`
declares `crash_report::details::platform_name()`, each platform directory
defines it, and the library calls it like any other function. The linker
sees exactly one definition, because the build compiles exactly one
directory.

- **No virtual functions for this:** an interface with exactly one
  implementation per binary needs no base class and no vtable; the call is
  direct and can be inlined. Virtual functions fit where several
  implementations live in one binary and the choice falls at run time,
  such as a backend the user selects.
- **The namespace `details`:** a platform directory sorts, it opens no
  namespace ([CODE-16](../spec/code.md#code-16)).
- **A unit test per directory** ([TEST-1](../spec/testing.md#test-1)):
  `posix/platform.test.cpp` and `generic/platform.test.cpp`; the test of
  the chosen directory shows that it was built in, and the job "Platform
  switches" runs the test of every directory ([the switch](#switch)).

## The platform configuration header {#platform-config}

**Where `#if` remains, one header knows the target**
([PLAT-4](../spec/platform.md#plat-4)): `libcrash_report/private/platform_config.hpp`.
It recognizes Linux, macOS and Windows, and GCC, Clang and MSVC. The
workspace at present supports only Linux with GCC and Clang
([TOOL-2](../spec/toolset.md#tool-2), [TOOL-5](../spec/toolset.md#tool-5));
the other branches are prepared, so that a project that adds macOS or
Windows finds their flags in place, and tested by compiling for those
targets ([tests](#tests)). The predefined macros have traps that are solved
there once, instead of in every `#if`. Which compiler defines what was
read from Clang 18 for each target (`clang++ --target=<triple> -dM -E`),
and the test checks the header against it *(tested)*:

| Target | Predefined (excerpt) | Trap |
| --- | --- | --- |
| Linux, Clang | `__linux__`, `__clang__`, `__GNUC__` (4) | Clang is no GCC: `__clang__` is tested before `__GNUC__` |
| Android | `__linux__`, `__ANDROID__` | not Linux in the sense of the workspace: rejected |
| macOS | `__APPLE__`, `__MACH__`, `__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__`, `TARGET_OS_OSX` 1 | `__APPLE__` and `__MACH__` alone also hold for iOS |
| iOS | `__APPLE__`, `__MACH__`, `__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__` | no macOS deployment target macro: rejected |
| Windows, clang-cl | `_WIN32`, `_WIN64`, `_MSC_VER`, `__clang__` | Clang is no MSVC: `__clang__` is tested before `_MSC_VER` |
| Windows, MinGW (Clang) | `_WIN32`, `__MINGW32__`, `__GNUC__`, `__clang__` | `_WIN32` names Windows for every compiler |

- **macOS without an SDK header:** the deployment target macro
  `__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__` is set by Clang and by
  GCC (in `darwin_cpp_builtins` of its Darwin target code) for macOS only,
  so the header does not include `<TargetConditionals.h>`, which only an
  Apple SDK has. Clang 18 predefines `TARGET_OS_OSX` as well *(tested)*;
  the header does not rely on it, since Apple documents
  `<TargetConditionals.h>` as its source.
- **The flags describe the target, not the switch:** with
  `-DLIBCRASH_REPORT_PLATFORM=generic` on Linux, `OS_LINUX` is still true
  ([PLAT-2](../spec/platform.md#plat-2)).
- **clang-cl is `COMPILER_CLANG`:** whether it speaks MSVC's dialect is no
  property of the compiler; what the Windows ABI needs is a question of
  `OS_WINDOWS`.
- With GNU extensions, GCC predefines `linux` and `unix` *(tested:
  `-std=gnu++20`, not with `-std=c++20`, [CODE-2](../spec/code.md#code-2))*.
- From the compilers' documentation, not tested here: Cygwin defines no
  `_WIN32` and is rejected, and MSVC reports `__cplusplus` as `199711L`
  unless `/Zc:__cplusplus` is given.

The header ends with `#error` on a target it does not know, so a new
platform stops the build there instead of leaving every flag false.
Standard feature tests such as `__has_include` and `__cpp_lib_*` ask for a
feature, not a target; they stay where they are needed.

**`private/`, not `details/`:** the flags are an internal of the package.
Only when a public header needs one does the header move to `details/` and
get installed ([LAY-4](../spec/layout.md#lay-4)); its macros carry the
package prefix ([CODE-13](../spec/code.md#code-13)).

## Flags {#flags}

**Flags are function-like macros** ([PLAT-5](../spec/platform.md#plat-5)):
`#if LIBCRASH_REPORT_IS(OS_LINUX)` expands to `#if (LIBCRASH_REPORT_FLAG_OS_LINUX())`.
The two usual forms fail silently *(tested with GCC 13.3 and Clang 18.1)*:

| Mistake | `#ifdef X`, or `#if X` with `X` defined as 0 or 1 | `#if LIBCRASH_REPORT_IS(X)` |
| --- | --- | --- |
| Mistyped flag name | compiles, the branch is false | does not compile |
| Header not included | compiles, every flag is false | does not compile |
| `#ifdef` or `defined()` of a flag | – | always true: the [layout checker](../spec/enforcement.md#layout) reports it |

An undefined name in `#if` becomes `0`; `0()` is no expression. GCC says
"missing binary operator before token "("", Clang "function-like macro
'LIBCRASH_REPORT_FLAG_OS_LINUXX' is not defined". `-Wundef` would catch the first
two mistakes for the 0-or-1 form as well, but only in a build that switches
it on, and warnings are build policy, which whoever builds decides
([PRE-1](../spec/presets.md#pre-1)): a project that adds the package with
`add_subdirectory()` builds without this workspace's presets. The
function-like macro makes the mistake an error in every build.

- **`true` and `false`:** in a C++ `#if` they are `1` and `0`; the
  constants in `crash_report::details` (`os_linux`, `os_macos`, `os_windows`,
  `compiler_clang`, `compiler_gcc`, `compiler_msvc`) take a flag without a
  conversion, for `if constexpr`.
  With `1` and `0`, the constant `LIBCRASH_REPORT_IS(OS_LINUX) == 1` expands to
  `(1) == 1`, which clang-tidy 20 reports as `misc-redundant-expression`,
  and `> 0` as well *(tested)*. In C before C23, `true` is a macro of
  `<stdbool.h>` and `0` in an `#if` without it, so a C package's flags are
  `1` and `0`.
- **The flag name is expanded before it is pasted,** so the test can pass
  a flag through a macro (`LIBCRASH_REPORT_IS(LIBCRASH_REPORT_TEST_EXPECTED_OS)`). A flag
  name that is a macro itself fails loudly: `linux` under `-std=gnu++23`
  turns into `LIBCRASH_REPORT_FLAG_1` *(tested)*.
- **One suppression:** `cppcoreguidelines-macro-usage` reports every
  function-like macro (5 findings with clang-tidy 20, 6 with 18,
  *tested*). The header suppresses it once, with its reason
  ([QA-5](../spec/quality.md#qa-5)): only the preprocessor can steer an
  `#include`.

## The compiler's version {#compiler-version}

`crash_report::details::compiler_version` holds the compiler's version as one
`int`, `version_number(major, minor, patch)`: major·10'000'000 +
minor·100'000 + patch, the scheme of
[Boost.Predef](https://www.boost.org/libs/predef)'s `BOOST_VERSION_NUMBER`,
with major and minor up to 99 and patch up to 99999, so it fits 32 bits.
GCC 13.3.0 is 130'300'000, Clang 18.1.3 is 180'100'003 *(tested: the unit
test compares it with CMake's `CMAKE_CXX_COMPILER_VERSION` in the GCC and
the Clang build, and fails with Clang's minor and patch swapped)*.

- **A number, not a struct:** it compares with `<` and `>=` as it is. A
  struct would need comparison operators written by hand, since `<compare>`
  is a standard header and the platform configuration header includes
  none, so that it compiles for every target ([tests](#tests)).
- **Only together with a compiler constant:**
  `if constexpr (details::compiler_gcc && details::compiler_version < details::version_number(14, 0, 0))`.
  GCC, Clang and MSVC count apart. Clang reports itself as GCC 4.2.1 in
  `__GNUC__` *(tested)*, which is why the header reads `__clang_major__`
  for Clang; Apple Clang reports Apple's version numbers (not tested here).
- **MSVC:** major and minor come from `_MSC_VER` (1940 is 19.40), the
  patch is the build number in `_MSC_FULL_VER`, as CMake reports MSVC's
  version (19.40.33811.0). The expression compiles in the test
  `targets` with clang-cl's values (19.33.0); it is not tested against
  MSVC.
- **No `#if` form:** code that needs a version in the preprocessor, such as
  an `#include` only newer compilers have, asks for the feature instead
  (`__has_include`, `__cpp_lib_*`), or the header gets a flag of its own
  for it; the version macros stay in the header
  ([PLAT-4](../spec/platform.md#plat-4)).

## Tests {#tests}

**What the tests show** ([PLAT-6](../spec/platform.md#plat-6)), in
`libcrash_report/CMakeLists.txt`, section "Platform configuration":

- `libcrash_report.private.platform_config.test` reads, in `#if`, the flags that
  CMake's `CMAKE_SYSTEM_NAME` and `CMAKE_CXX_COMPILER_ID` name (Linux,
  Darwin, Windows; GNU, Clang, MSVC), checks that exactly one flag and one
  constant of each group is true, and compares `compiler_version` with
  `CMAKE_CXX_COMPILER_VERSION` ([the compiler's version](#compiler-version)).
- Three tests compile a file that must not compile, through
  `cmake/libcrash_report-expect-compile-error.cmake`, which checks the exit code
  and the diagnostic, since `WILL_FAIL` would count a mistyped path as the
  expected error: a mistyped flag (`unknown-flag`), a file without the
  header (`not-included`), and a target the header does not know,
  simulated by removing `__linux__`, `__APPLE__` and `_WIN32` (`unsupported-os`).
- `libcrash_report.private.platform_config.targets`, in the Clang builds only,
  compiles the unit test's source for every target of the table above
  with `--target`, syntax only, through `cmake/libcrash_report-check-targets.cmake`:
  the source includes nothing but the header, so no SDK or system header
  of the target is needed, and with `LIBCRASH_REPORT_TEST_SYNTAX_ONLY` its checks
  become a `static_assert`. MSVC and GCC on macOS and MinGW are simulated
  by removing `__clang__`, which leaves `_MSC_VER` or `__GNUC__`. Android
  and iOS must stop with "unsupported operating system".

Each fails when its mistake is allowed *(tested: flags defined as plain 0
or 1 let `unknown-flag` fail with "compiled, but must not"; the input of
`not-included` with the header included lets `not-included` fail; macOS
recognized by `__APPLE__` alone lets `targets` fail for iOS, `_MSC_VER`
tested before `__clang__` for clang-cl, and Android not excluded for
Android)*. The tests call the compiler with GCC's and Clang's options, as
[TOOL-5](../spec/toolset.md#tool-5) allows; with MSVC they are not
registered.

## Adding a platform {#adding-a-platform}

1. **Support it:** [TOOL-2](../spec/toolset.md#tool-2) allows other
   platforms next to Linux. Add CI jobs and presets for it, then name it in
   TOOL-2 and the tables of the toolset; supported means tested
   ([TOOL-1](../spec/toolset.md#tool-1)).
2. **A directory, if the code differs:** `<package>/<package>/<platform>/`
   with a `CMakeLists.txt` that adds its sources and its unit test, the
   definitions of the declarations in `private/`
   ([PLAT-3](../spec/platform.md#plat-3)); its name joins the `STRINGS`,
   the `auto` branch and the check of `<PKG>_PLATFORM`
   ([PLAT-2](../spec/platform.md#plat-2)). The job "Platform switches"
   builds every value on Linux; a value that builds only on the new
   platform needs that platform's CI to take it over there.
3. **The flags, if `#if` needs them:** macOS and Windows have theirs
   already. For another target, one `#elif` in `platform_config.hpp` that
   defines every flag of the group, the new one `true`, the others
   `false`; the other branches define the new flag as `false`. Test the
   most specific macro first, as `__clang__` before `__GNUC__`.
4. **The tests:** map CMake's name of the target to its flag in the
   section "Platform configuration" (done for Darwin, Windows and MSVC),
   give the target a line in `cmake/libcrash_report-check-targets.cmake`, and let
   `unsupported-os` also remove its macro, so that it simulates an unknown
   target there too.

## What the layout checker sees {#checks}

The `#if`, `#elif`, `#ifdef` and `#ifndef` lines with their continuation
lines, without a `//` comment at the end
([layout checker](../spec/enforcement.md#layout)). A predefined macro in
C++ code, such as `static_assert(__GNUC__ >= 13)`, passes it; review and
the [known limits](known-limits.md) cover that.
