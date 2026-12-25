# Toolset

The versions of the toolchain and the platforms that this project supports. It
follows the [toolset of the template](https://dirkjink.github.io/cmake-canonical/spec/toolset/),
which has the rules (TOOL-1 to TOOL-7). The tables here hold the versions of
this project.

A version counts as supported only if it was run
([TOOL-1](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-1)). The
*Tested* columns list exactly the versions that were run, in December 2026: in
CI, or locally on Ubuntu 24.04 where a table says so. "Or newer" means that
nothing is known to speak against a newer version. A *Lower bound shown by*
entry is the test result, or the documented fact, that sets the lower bound.

## Platforms {#platforms}

[TOOL-2](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-2). Linux is
the preferred platform; [decision 0006](decisions/0006-crash-report-platforms.md)
says how the code for the others is kept.

| Platform | Architecture | Tested | Notes |
| --- | --- | --- | --- |
| Ubuntu 24.04 LTS | x86-64 | runner image `ubuntu-24.04`, 20261129.29.1 | The reference platform; every required check runs here |
| macOS 15 | x86-64 | 15.8.3 | Not required for a merge. GitHub often has no free runner; the last run in which every test passed was for commit `4bdb340` (2026-12-25) |
| macOS 26 | ARM64 | 26.7.3 | Not required for a merge either; the last run in which every test passed was for commit `feb0cf9` (2026-12-25) |

Not tested: macOS 15 with ARM processors (the workflow has a job for it, but no
run since the last fix for these processors got a runner) and Windows, whose
code was compiled once with MinGW-w64 GCC 13 but never run
([known limits](known-limits.md#not-tested)).

## Build tools {#build-tools}

[TOOL-3](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-3),
[TOOL-4](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-4).

| Tool | Supported | Tested | Lower bound shown by |
| --- | --- | --- | --- |
| CMake | 3.28 or newer (policies up to 4.4) | 3.28.3 (local), 3.31.6, 4.4.3 (macOS 15), 4.5.1 (local, macOS 26) | `cmake_minimum_required(VERSION 3.28...4.4)` |
| CMake for the `tidy` preset | 3.30 or newer | 3.31.6, 4.5.1 (local) | Tested in the template: before 3.30, `GenerateExportHeader` writes `#if 0` without `NOLINT`, which clang-tidy reports |
| CMake presets schema | 6 | 6 | Workflow presets (`cmake --workflow`) |
| Ninja | 1.11 or newer | 1.11.1 (local), 1.13.2 | C++ module scanning needs Ninja 1.11 |
| vcpkg | the tested version only | tool 2026-11-30, registry commit `0e54c56` (2026-12-05) | Not determined |
| Git | 2.43 or newer | 2.43.0 (local), 2.55.0 (macOS 15), 2.56.1 | Not determined below |

On Linux, vcpkg builds the only dependency, libbacktrace, and needs the
Autotools for that. No other platform uses it
([decision 0007](decisions/0007-libbacktrace.md)).

| Package | Tested |
| --- | --- |
| libbacktrace (vcpkg port) | 2024-11-30, port version 2 |
| Autoconf | 2.71 |
| Autoconf Archive | 20220903 |
| Automake | 1.16.5 |
| Libtool | 2.4.7 |

## Compilers {#compilers}

[TOOL-5](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-5). The code
is C++20 without compiler extensions.

| Compiler | Supported | Tested | Notes |
| --- | --- | --- | --- |
| GCC | 13, 14 | 13.3.0, 14.2.0 | 13 is the compiler of the reference jobs |
| Clang | 18, 20 | 18.1.3, 20.1.2 | 19 was not run. Needs `clang-scan-deps` (Ubuntu: `clang-tools-<N>`): CMake scans C++20 sources for modules (CMP0155) |
| Apple Clang | 17, 21 | 17.0.0, 21.0.0 | Xcode 16.4 and 26.6 |
| MSVC | not supported | – | The presets use GCC and Clang flags |

## Tools at run time {#run-time-tools}

What the crash handler of a finished program starts to find file names and
lines. On Linux it needs no tool.

| Tool | Platform | Tested |
| --- | --- | --- |
| `atos` | macOS | those of Xcode 16.4 and 26.6 |
| `addr2line` | Windows | not tested |

## Code quality tools {#code-quality-tools}

[TOOL-6](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-6). The
template was tested with more versions of these tools; here only the ones that
CI uses were run.

| Tool | Supported | Tested | Notes |
| --- | --- | --- | --- |
| clang-format | 20 | 20.1.2 | |
| clang-tidy | 20 | 20.1.2 | Another version can report other findings |
| codespell | the pinned version | 2.4.3 | `.github/requirements.txt` |
| libFuzzer (preset `fuzz`) | Clang 20 | 20.1.2 | Ubuntu: `libclang-rt-20-dev`. Each target ran for 30 seconds in a run started by hand; the nightly run has not happened yet |
| AddressSanitizer, UndefinedBehaviorSanitizer (preset `asan`) | GCC 13 | 13.3.0 | |

## Documentation tools {#documentation-tools}

[TOOL-7](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-7). The Python
tools are pinned by hash in `.github/docs-requirements.txt` and
`.github/mkdocs-requirements.txt`; CI uses exactly those versions.

| Tool | Supported | Tested | Notes |
| --- | --- | --- | --- |
| Doxygen | 1.9.8 or newer | 1.9.8 | `libcrash_report/cmake/libcrash_report-api-docs.cmake` asks for it |
| Python | 3.12 | 3.12.16 | The version the Docs workflow sets up |
| gcovr | the pinned version | 8.9 | Reads the coverage notes through `gcov-13`, the `gcov` of the compiler that wrote them |
| Zensical | the pinned version | 0.1.6 | Builds and publishes the site |
| MkDocs Material | the pinned version, until its end of life (2027-05-05) | 9.8.2 | Builds the same `mkdocs.yml` as a check only |

## Changing a version {#changing}

Change a table only together with a run that proves the entry: the matrix in
`.github/workflows/build.yml` or `.github/workflows/macos.yml` for a compiler
or platform, a local run of the preset otherwise. Dependabot updates the
Python tools; the pull request that does so also changes the version here.
