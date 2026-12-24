# Toolset

The supported versions of the toolchain and the platforms. Keywords and
the rule format: [specification](index.md). How a version is tested and
changed is in the [maintenance guide](../guide/maintenance.md#tool-versions).

All versions in a *Tested* column were run against this workspace on
Ubuntu 24.04.5 LTS in December 2026. A *Lower bound shown by* entry is the
test result, or the documented fact, that sets the lower bound.

## Support

### TOOL-1: Supported means tested {#tool-1}

A tool version MUST be listed as supported only when the workspace
configures, builds, tests and passes every check with it. The *Tested*
column of each table MUST list exactly the versions that were run.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Tool versions](../guide/maintenance.md#tool-versions)

### TOOL-2: Linux preferred, other platforms possible {#tool-2}

The workspace MUST support Linux, the preferred platform, tested on Ubuntu
24.04 LTS. Other platforms, such as macOS and Windows, remain possible:
workflow jobs and presets MAY target them in addition to Linux. Such a
platform counts as supported only once it is tested
([TOOL-1](#tool-1)); at present Linux is the only one.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Tool versions](../guide/maintenance.md#tool-versions)

## Build tools {#build-tools}

### TOOL-3: Build tools {#tool-3}

The workspace MUST work with these versions:

| Tool | Supported | Tested | Lower bound shown by |
| --- | --- | --- | --- |
| CMake | 3.28 or newer (policies up to 4.4) | 3.28.3, 3.30.0, 4.4.5, 4.5.1 | `cmake_minimum_required(VERSION 3.28...4.4)`; C++ modules without experimental flags |
| CMake for the `tidy` preset | 3.30 or newer | 3.28.3 (fails), 3.29.6 (fails), 3.30.0, 4.4.5, 4.5.1 | Before 3.30, `GenerateExportHeader` writes `#if 0` without `NOLINT`, which clang-tidy reports |
| CMake presets schema | 6 ([PRE-8](presets.md#pre-8)) | 6 | Workflow presets (`cmake --workflow`) |
| Ninja | 1.11 or newer | 1.11.1 | C++ module scanning needs Ninja 1.11 |
| vcpkg | the tested version only | tool 2026-11-30, registry commit `0e54c56` (2026-12-05) | Not determined |

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile)
  (with the versions of the runner image only);
  [review](enforcement.md#review)
- *Rationale:* [Tool versions](../guide/maintenance.md#tool-versions)

### TOOL-4: Git and the source archive {#tool-4}

The workspace MUST work with Git 2.14 or newer, with the current security
fixes (Ubuntu 24.04: package 1:2.43.0-1ubuntu7.1 or newer; tested: 2.43.0,
package 1:2.43.0-1ubuntu7.4). `shallow` in `.gitmodules` exists since Git
2.10, `submodule.recurse` since 2.14 (release notes, not tested). The
source archive of a release (`.github/scripts/source-archive.sh`) MUST
work with Git 2.19 or newer, GNU tar (tested: 1.35) and `realpath -m` from
GNU coreutils (tested: 9.4).

- *Enforced by:* [release](enforcement.md#release);
  [review](enforcement.md#review)
- *Rationale:* [Git](../guide/maintenance.md#git)

## Compilers {#compilers}

### TOOL-5: Compilers {#tool-5}

The workspace MUST build with these compilers:

| Compiler | Supported | Tested | Notes |
| --- | --- | --- | --- |
| GCC | 13, 14 | 13.3.0, 14.2.0 | C++ modules need GCC 14; GCC 13 is rejected |
| Clang | 18, 20 | 18.1.3, 20.1.2 | CMake supports modules from Clang 16; only 18 and 20 are tested. Needs `clang-scan-deps` (Ubuntu: `clang-tools-<N>`): CMake scans C++20 sources for modules (CMP0155) |
| MSVC | not supported | – | The presets use GCC and Clang flags ([TOOL-2](#tool-2)) |

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile);
  [unit and functional tests](enforcement.md#tests)
- *Rationale:* [Tool versions](../guide/maintenance.md#tool-versions)

## Code quality tools {#code-quality-tools}

### TOOL-6: Code quality tools {#tool-6}

The workspace MUST pass its checks with these versions:

| Tool | Supported | Tested | Lower bound shown by |
| --- | --- | --- | --- |
| clang-format | 19 or newer | 19.1.7, 20.1.2, 21.1.8, 22.1.0; identical output | 18 does not know `MainIncludeChar`, which finds the own header of a file among `<…>` includes ([CODE-10](code.md#code-10)) |
| clang-tidy | 17 or newer | 17.0.1, 18.1.3, 19.1.1, 20.1.2, 21.1.6, 22.1.8, 23.1.6; no findings | 15 and 16 report a naming error for the compiler-generated template parameter `expr-type` |
| codespell | 2.3 or newer | 2.3.0, 2.4.3 | 2.2.6 does not know the inline `codespell:ignore` comment |
| clangd | 18 | 18.1.3 | – |
| ccache (optional) | – | 4.9.1 | Only used through a user preset |
| libFuzzer (preset `fuzz`) | Clang 20 | 20.1.2 (Ubuntu: `libclang-rt-20-dev`) | The version the Fuzz workflow uses; GCC has no libFuzzer, its test runs replay the corpus instead |

- *Enforced by:* [formatting](enforcement.md#clang-format);
  [clang-tidy](enforcement.md#clang-tidy);
  [spelling](enforcement.md#codespell); [fuzzing](enforcement.md#fuzzing);
  [review](enforcement.md#review)
- *Rationale:* [Tool versions](../guide/maintenance.md#tool-versions)

## Documentation tools {#documentation-tools}

### TOOL-7: Documentation tools {#tool-7}

The docs site (preset `docs`, `.github/workflows/docs.yml`) MUST build with
these versions. The Python tools MUST be pinned by hash in
`.github/docs-requirements.txt` and `.github/mkdocs-requirements.txt`; CI
uses exactly those versions.

| Tool | Supported | Tested | Lower bound shown by |
| --- | --- | --- | --- |
| Doxygen | 1.9.8 or newer | 1.9.8 | Not determined below; 1.9.8 is the Ubuntu 24.04 package CI uses, and `libcrash_report/cmake/libcrash_report-api-docs.cmake` asks for it |
| gcovr | the pinned version | 8.9 | Reads the coverage notes through the `gcov` of the compiler that wrote them (`gcov-13` for GCC 13) |
| Zensical | the pinned version | 0.1.6 | Builds and publishes the site from `mkdocs.yml` |
| MkDocs Material | the pinned version, until its end of life (2027-05-05) | 9.8.2 | Builds the same `mkdocs.yml` as a check only |

- *Enforced by:* [site build](enforcement.md#site-build)
- *Rationale:* [Tool versions](../guide/maintenance.md#tool-versions)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Build tools | `docs/TOOLSET.md` | TOOL-3, TOOL-4 |
| Compilers | `docs/TOOLSET.md` | TOOL-5 |
| Code quality tools | `docs/TOOLSET.md` | TOOL-6 |
| Documentation tools | `docs/TOOLSET.md` | TOOL-7 |
| Platforms | `docs/TOOLSET.md` | TOOL-2 |
| IDEs | `docs/TOOLSET.md` | [IDEs guide](../guide/ides.md) |
