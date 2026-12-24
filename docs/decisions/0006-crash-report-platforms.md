# 0006: No Qt, and platforms that CI does not build

**Status:** accepted and implemented on 2026-12-24. Since the same day, a
workflow of its own builds and tests on macOS (`.github/workflows/macos.yml`);
where this record calls macOS not tested, it describes the state before.

## Context

The project was a fork of asmCrashReport: one source file for Qt 5, built
with qmake, for MinGW on Windows and Clang on macOS. Moving it onto the
template cmake-canonical raised two questions that the template does not
answer.

- **Qt.** The template builds with CMake and takes dependencies from vcpkg.
  Qt served as string, file, process and time library; none of it is needed
  for a crash report. As a vcpkg port, Qt would have to be built from source
  in every CI job with a cold cache.
- **Platforms.** The template supports Linux only (TOOL-2), and CI builds
  every value of a platform switch there (PLAT-2, PLAT-3). The code for
  Windows cannot be built there.

## Decision

- Qt is replaced by the C++ standard library and the API of the platform.
  The API changes with it, so it also takes the names of the conventions:
  `crash_report::set_signal_handler()`.
- The code for Linux and macOS is one directory, `posix/`; where they differ,
  it reads `LIBCRASH_REPORT_IS(OS_MACOS)`.
- The code for Windows stays, in `windows/`. `LIBCRASH_REPORT_PLATFORM`
  offers only the values that the target can build: on Linux `posix` and
  `generic`, on Windows `windows` and `generic`. CI therefore still builds
  and tests every value offered.
- macOS and Windows are documented as not tested. They count as supported
  once CI builds them (TOOL-1).
- The platform configuration header also names the architecture, which the
  stack walk on Windows depends on. An unknown one is no error there, because
  nothing else depends on it.

## Consequences

- Users of asmCrashReport have to change their code; the README lists how.
- `windows/` can stop compiling without notice. It was compiled with
  MinGW-w64 GCC 13 when it was written, but never run.
- The example and the test program of asmCrashReport, which differed in the
  kinds of crash only, are one program, `crash_report`.
