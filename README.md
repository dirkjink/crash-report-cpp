# crash_report

<!-- The build badge shows the required check "Build" on main, not the
     workflow: that also fails for a job on which "Build" does not depend,
     such as the dependency scan (build.yml). -->
[![Build](https://img.shields.io/github/check-runs/dirkjink/crash-report-cpp/main?nameFilter=Build&label=Build)](https://github.com/dirkjink/crash-report-cpp/actions/workflows/build.yml?query=branch%3Amain)
[![CodeQL](https://github.com/dirkjink/crash-report-cpp/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dirkjink/crash-report-cpp/actions/workflows/codeql.yml)
[![Docs](https://github.com/dirkjink/crash-report-cpp/actions/workflows/docs.yml/badge.svg?branch=main)](https://dirkjink.github.io/crash-report-cpp/)
[![Coverage](https://dirkjink.github.io/crash-report-cpp/coverage/badge.svg)](https://dirkjink.github.io/crash-report-cpp/coverage/)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/dirkjink/crash-report-cpp/badge)](https://scorecard.dev/viewer/?uri=github.com/dirkjink/crash-report-cpp)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/20)

A small C++20 library that writes a stack trace to a log file when the
program crashes. On Linux it reads the debug information with
[libbacktrace](https://github.com/ianlancetaylor/libbacktrace), its only
dependency; the program needs no tools at run time.

It started as a fork of Andy Maloney's
[asmCrashReport](https://github.com/asmaloney/asmCrashReport), which is made
for Qt applications built with MinGW or on macOS; his article
[explains how it works](https://asmaloney.com/2017/08/code/crash-reporting-for-mingw-32-windows-and-clang-macos-with-qt/).
This version uses the standard library instead of Qt and supports Linux
([Coming from asmCrashReport](#coming-from-asmcrashreport)).

## Usage

```cpp
#include <libcrash_report/libcrash_report.hpp>

#include <filesystem>
#include <iostream>

int main() {
  crash_report::set_signal_handler(
      {.name = "app", .version = "1.0.0"}, "/var/tmp/app-logs",
      [](const std::filesystem::path& log_file, bool success) {
        if (success) {
          std::cerr << "app has crashed, see " << log_file << '\n';
        }
      });
  // ...
}
```

```cmake
find_package(libcrash_report 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE crash_report::crash_report)
```

- **Dependency:** on Linux, the static library also needs libbacktrace when a
  program is linked. `find_package()` looks for it as
  `unofficial-libbacktrace`, the name of vcpkg's port `libbacktrace`. The
  shared library contains it.
- **Directory:** without one, logs go to `<Desktop>/<name> Crash Logs`.
- **Callback:** optional; it runs after the log was written, still inside the
  crashed program.
- **Exit code:** the program ends with 1.
- **What counts as a crash:** SIGSEGV, SIGFPE, SIGILL, SIGABRT (so also an
  uncaught exception and a failed `assert()`), SIGINT and SIGTERM.

For file names and lines, compile with `-g`; optimized code may leave out
functions that the compiler inlined. Without debug information, the log names
the functions only.

A log on Linux:

```
crash_report v0.1.0
24 Dec 2026 @ 14:57:35

Caught SIGFPE: (integer divide by zero)

[0] 0x000056e4e4e23ebf crash_report_app::(anonymous namespace)::divide(int) at crash.cpp:19
[1] 0x000056e4e4e23ee7 crash_report_app::(anonymous namespace)::divide_by_zero() at crash.cpp:25
[2] 0x000056e4e4e24097 crash_report_app::crash(crash_report_app::CrashKind) at crash.cpp:65
[3] 0x000056e4e4e24d60 main at crash_report.cpp:43
```

The program `crash_report` shows it: `crash_report [<kind> [<directory>]]`
crashes in the way `<kind>` names, such as `divide-by-zero` or
`stack-overflow`.

## Platforms

| Platform | State | Needs at run time |
| --- | --- | --- |
| Linux | supported, tested in CI | nothing |
| macOS | tested in CI on macOS 15 (Intel) and 26 (ARM); not required for a merge | `atos` (Xcode command line tools) |
| Windows (MinGW) | not tested; compiled once by hand with MinGW-w64 GCC 13 | `tools\addr2line.exe` next to the program |
| others | the fallback `generic`: a log without a stack trace | nothing |

What the debug information and the symbols do not name appears in the log as
module and offset; so does everything on macOS without `atos`, except the
names the program exports.

### Windows

`addr2line` finds an address only if the program is loaded where it was
linked to be: link it with `-Wl,--disable-dynamicbase`. The MinGW
distributions contain `addr2line.exe` in their `bin` directory; ship the DLLs
it needs with it.

### Limits

The handler allocates memory, and on macOS and Windows it starts a program,
which POSIX does not allow in a signal handler. After a crash inside `malloc()` it can block; it then
ends the program after 60 seconds, without a log. This and more:
[known limits](docs/known-limits.md).

## Coming from asmCrashReport

| asmCrashReport | here |
| --- | --- |
| `asmCrashReport.pri` in a qmake project | the CMake package `libcrash_report` |
| `#include "asmCrashReport.h"` | `#include <libcrash_report/libcrash_report.hpp>` |
| `asmCrashReport::setSignalHandler( dir, callback )` | `crash_report::set_signal_handler(application, dir, callback)` |
| name and version from `QCoreApplication` | the argument `application` |
| `QString` in the callback | `const std::filesystem::path&` |
| defined for release builds only (`ASM_CRASH_REPORT`) | works in every build |

Why Qt went: [decision record 0006](docs/decisions/0006-crash-report-platforms.md).

## Development

The repository follows the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical): a workspace of
independent packages in the P1204R0 layout, which build, test and install on
their own or together.

```
crash-report-cpp/
├── CMakeLists.txt            # composes the packages, nothing else
├── CMakePresets.json         # presets docs and fuzz; includes the policy
├── CMakePresets.policy.json  # build policy: warnings, -Werror, static/shared, tidy, asan
├── vcpkg.json                # vcpkg manifest: libbacktrace on Linux
├── CONVENTION.md             # the most important conventions on one page
├── CONTRIBUTING.md           # how to contribute
├── SECURITY.md               # how to report a vulnerability
├── docs/                     # known limits, decision records
├── libcrash_report/          # the library
├── crash_report/             # the example program
└── build/                    # everything a build creates; ignored
```

vcpkg builds libbacktrace once and needs the Autotools for that:

```sh
sudo apt install autoconf autoconf-archive automake libtool   # Debian, Ubuntu
```

```sh
export VCPKG_ROOT=~/vcpkg                            # where vcpkg is installed
cmake --workflow --preset ci                         # static, Release, -Werror, all tests
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
```

Every other check, and how to run it locally:
[quality checks explained](https://dirkjink.github.io/cmake-canonical/guide/quality/#locally).
The conventions are those of the template; [CONVENTION.md](CONVENTION.md) sums
them up and links to the full text. The docs site, with the test evidence, the
coverage report and the API reference, is published at
<https://dirkjink.github.io/crash-report-cpp/>.
