# 0007: libbacktrace instead of addr2line on Linux

**Status:** accepted and implemented on 2026-12-24. macOS has been tested in
CI since the same day, with `atos`.

## Context

On Linux, the crash handler started `addr2line` once per stack frame to get
function, file and line. That needs binutils on every machine the program
runs on, or a copy shipped with the program, and it starts processes inside a
signal handler.

## Options

| Option | For and against |
| --- | --- |
| Keep `addr2line` | A fault while reading debug information stays in another process; needs binutils at run time |
| `std::stacktrace` | No dependency; needs C++23, allocates with `malloc()`, and cannot resolve the addresses that the handler collected |
| cpptrace | All platforms, more functions; would replace most of this library |
| libbacktrace | Small C library, resolves given addresses, uses `mmap()` instead of `malloc()`; a dependency |

## Decision

- `posix/` resolves addresses with libbacktrace on Linux, from the vcpkg port
  `libbacktrace`. `source_location_linux.cpp` and `source_location_macos.cpp`
  implement one internal function.
- macOS keeps `atos` and Windows `addr2line`; both are not tested, and the
  port does not support Windows.
- The build fails if libbacktrace was built to use `malloc()`.
- The function name comes from the symbol table, unless the function was
  inlined: GCC's debug information names a function in an unnamed namespace
  without its scopes and parameters.

## Consequences

- The program needs no tools at run time on Linux.
- The handler still allocates memory for the text of the log, so a crash
  inside `malloc()` can still block it ([known limits](../known-limits.md)).
- Debug information is read in the crashed process: damaged debug information
  can now crash the handler.
- Building needs the Autotools once, for the port.
- A program that links the static library also links libbacktrace, and its
  build has to find the package `unofficial-libbacktrace`. That name and the
  package come from vcpkg; libbacktrace itself has none.
- libbacktrace is under the BSD 3-Clause license: whoever distributes a
  program with it includes its copyright notice.
