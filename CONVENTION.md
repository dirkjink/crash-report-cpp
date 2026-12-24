# Conventions

The most important conventions of this workspace on one page. It states
none of them itself: each line sums up rules of the
[specification](docs/spec/index.md) and cites their IDs, and where this
page and the specification differ, the specification applies. The reasons
are in the [guide](docs/guide/index.md); what checks each rule is in
[enforcement](docs/spec/enforcement.md). The section numbers of the former
`CONVENTION.md` are translated by the "Former IDs" section at the end of
each spec file.

## Layout

```
<workspace>/                  # the root, or workspaces/<name>/: composes, defines no target
├── CMakeLists.txt  CMakePresets.json  CMakePresets.policy.json  vcpkg.json
├── libcrash_report/                 # a package: one library (lib<name>) or one program
│   ├── CMakeLists.txt  .clang-format
│   ├── libcrash_report/             # sources, headers, *.test.cpp, *.fuzz.cpp side by side
│   │   ├── core/             # a nested namespace: crash_report::core
│   │   ├── details/          # installed, no API promise
│   │   └── private/          # never installed
│   ├── cmake/  docs/  fuzz/corpus/
│   └── tests/                # functional tests: a project of their own
├── workspaces/               # nested workspaces, one level deep
└── build/                    # everything a build creates; ignored
```

- Every directory at workspace level is a package or a special directory
  ([LAY-1](docs/spec/layout.md#lay-1)).
- A package holds one library or one program and configures, builds,
  tests and installs on its own ([LAY-2](docs/spec/layout.md#lay-2)).
- Sources and headers live side by side in `<pkg>/<pkg>/`, not in
  `include/` and `src/` ([LAY-3](docs/spec/layout.md#lay-3)); `details/`
  is installed, `private/` never ([LAY-4](docs/spec/layout.md#lay-4)).
- Packages share no CMake code, and no path leaves its directory: no
  `CMAKE_SOURCE_DIR`, no `..`, no `include()` from outside
  ([LAY-5](docs/spec/layout.md#lay-5), [LAY-6](docs/spec/layout.md#lay-6)).
- A workspace only adds its packages and nested workspaces, producers
  before consumers ([LAY-9](docs/spec/layout.md#lay-9) to
  [LAY-11](docs/spec/layout.md#lay-11)).
- A nested workspace has its own presets and manifest and uses only its
  own packages ([LAY-8](docs/spec/layout.md#lay-8),
  [LAY-12](docs/spec/layout.md#lay-12),
  [LAY-13](docs/spec/layout.md#lay-13)).

## CMake

- `cmake_minimum_required(VERSION 3.28...4.4)`, an in-source guard, then
  `project()` with a `VERSION` ([CMK-1](docs/spec/cmake.md#cmk-1) to
  [CMK-3](docs/spec/cmake.md#cmk-3)).
- Only `target_*` commands with `PUBLIC`, `PRIVATE` or `INTERFACE`; no
  directory-wide commands, no `file(GLOB)`, the standard through
  `target_compile_features()` ([CMK-4](docs/spec/cmake.md#cmk-4) to
  [CMK-6](docs/spec/cmake.md#cmk-6)).
- Names ([CMK-7](docs/spec/cmake.md#cmk-7)): package and target
  `libcrash_report`, export `crash_report::crash_report`, macros `LIBCRASH_REPORT_*`, test switch
  `LIBCRASH_REPORT_BUILD_TESTS`, unit test `libcrash_report.core.text.test` from its
  path.
- Headers go into file sets and are installed only through them; the
  installation with its package configuration is the contract
  ([CMK-9](docs/spec/cmake.md#cmk-9), [CMK-14](docs/spec/cmake.md#cmk-14),
  [CMK-15](docs/spec/cmake.md#cmk-15)).
- A package uses another only by its export name:
  `if(NOT TARGET crash_report::crash_report) find_package(libcrash_report … CONFIG REQUIRED) endif()`
  ([CMK-13](docs/spec/cmake.md#cmk-13)).
- Sources generated from a schema or a language of our own: the input lies
  beside the code in `<pkg>/<pkg>/`, the output below `generated/` in the
  build tree, never checked in; every generated file is declared in
  `OUTPUT` and in the target ([LAY-3](docs/spec/layout.md#lay-3),
  [CMK-19](docs/spec/cmake.md#cmk-19),
  [CMK-20](docs/spec/cmake.md#cmk-20)).
- A program puts everything but `main()` into the `OBJECT` library
  `<pkg>_objects` ([CMK-12](docs/spec/cmake.md#cmk-12)).

## Presets

- Build policy (warnings, `-Werror`, static or shared, sanitizers,
  coverage) lives in presets, never in a `CMakeLists.txt`
  ([PRE-1](docs/spec/presets.md#pre-1)).
- Presets exist only at a workspace root; `CMakePresets.policy.json` is
  the same in every workspace ([PRE-2](docs/spec/presets.md#pre-2),
  [PRE-3](docs/spec/presets.md#pre-3)).
- The presets are `dev`, `shared`, `ci`, `multi`, `tidy`, `asan`, `docs`
  and `fuzz`; `ci`, `docs` and CI treat warnings as errors
  ([PRE-4](docs/spec/presets.md#pre-4),
  [PRE-6](docs/spec/presets.md#pre-6)).
- Personal settings go into `CMakeUserPresets.json`; `VCPKG_ROOT` comes
  from the environment ([PRE-7](docs/spec/presets.md#pre-7),
  [PRE-9](docs/spec/presets.md#pre-9)).

## Code

- C++20 and C17, without compiler extensions
  ([CODE-1](docs/spec/code.md#code-1), [CODE-2](docs/spec/code.md#code-2)).
- Files: `.cpp`, `.hpp`, `.test.cpp`, `.cppm`, `.c`, `.h`, named
  `lower_case`; headers use `#pragma once` and compile on their own
  ([CODE-3](docs/spec/code.md#code-3) to [CODE-6](docs/spec/code.md#code-6)).
- Includes always as `<libcrash_report/core/text.hpp>`, never with `""`, in five
  groups: own header, same package, other packages, standard library,
  system ([CODE-9](docs/spec/code.md#code-9),
  [CODE-10](docs/spec/code.md#code-10)).
- clang-format decides the formatting
  ([CODE-12](docs/spec/code.md#code-12),
  [CODE-38](docs/spec/code.md#code-38)).
- Names: types `PascalCase`, everything else `lower_case`, private members
  `lower_case_`, macros `UPPER_CASE` with the package prefix
  ([CODE-13](docs/spec/code.md#code-13)).
- Namespaces: `crash_report` for `libcrash_report`, one nested level per public
  subdirectory (`crash_report::core`), internals in `details`, programs in
  `<name>_app` ([CODE-14](docs/spec/code.md#code-14) to
  [CODE-19](docs/spec/code.md#code-19)).
- RAII and no `new`/`delete`, the rule of zero, `explicit`, `override`,
  `enum class`, `nullptr`, no C-style casts, `[[nodiscard]]` on results
  that must not be ignored ([CODE-22](docs/spec/code.md#code-22) to
  [CODE-28](docs/spec/code.md#code-28)).
- US English; comments say why; the public API is documented with `///`;
  a TODO reads `TODO(<issue or phase>): <next action>`
  ([CODE-34](docs/spec/code.md#code-34) to
  [CODE-37](docs/spec/code.md#code-37)).

## Platform code

- Code for one platform lives in a directory of its own (`posix/`,
  `generic/`), chosen by the cache variable `LIBCRASH_REPORT_PLATFORM`; one
  declaration in `private/`, one definition and one unit test per
  directory ([PLAT-1](docs/spec/platform.md#plat-1) to
  [PLAT-3](docs/spec/platform.md#plat-3)).
- Where `#if` is unavoidable, only `<pkg>/<pkg>/private/platform_config.hpp`
  tests the compiler's and the platform's macros; code reads its flags
  with `#if LIBCRASH_REPORT_IS(OS_LINUX)`, never with `#ifdef`
  ([PLAT-4](docs/spec/platform.md#plat-4),
  [PLAT-5](docs/spec/platform.md#plat-5)).
- The header is tested against the target CMake found, and a mistyped
  flag, a missing include and an unknown target do not compile
  ([PLAT-6](docs/spec/platform.md#plat-6)).

## Tests

- Unit tests are `*.test.cpp` files next to the code
  ([TEST-1](docs/spec/testing.md#test-1)); functional tests in `tests/`
  use only the public API and pass against the installation
  ([TEST-3](docs/spec/testing.md#test-3)).
- No framework, or GoogleTest; no sleeping, no wall-clock time, no network
  ([TEST-5](docs/spec/testing.md#test-5),
  [TEST-6](docs/spec/testing.md#test-6)).
- Every test opens with a rationale block
  ([TEST-7](docs/spec/testing.md#test-7)):

  ```cpp
  // What is tested: …
  // Success criteria: …
  // Why it matters: …
  ```

- Code that reads outside data has a fuzz target `*.fuzz.cpp` with a
  corpus, and a failing input found joins the corpus with its fix
  ([TEST-8](docs/spec/testing.md#test-8),
  [TEST-9](docs/spec/testing.md#test-9)).

## Quality

- Warnings `-Wall -Wextra -Wpedantic -Wconversion …` are set once in the
  policy file; builds are reproducible ([QA-1](docs/spec/quality.md#qa-1),
  [QA-2](docs/spec/quality.md#qa-2)).
- Every clang-tidy finding is an error; a suppression names its check
  (`NOLINT(<check>)`) and its reason ([QA-3](docs/spec/quality.md#qa-3),
  [QA-5](docs/spec/quality.md#qa-5)).
- Tests pass under AddressSanitizer and UndefinedBehaviorSanitizer, and
  every file passes codespell ([QA-7](docs/spec/quality.md#qa-7),
  [QA-8](docs/spec/quality.md#qa-8)).

## Dependencies

- One vcpkg manifest per workspace, none per package; the registry is
  pinned in `vcpkg-configuration.json` ([DEP-1](docs/spec/dependencies.md#dep-1),
  [DEP-6](docs/spec/dependencies.md#dep-6)).
- Prebuilt through `find_package` first, then a git submodule, FetchContent
  last and pinned ([DEP-8](docs/spec/dependencies.md#dep-8),
  [DEP-10](docs/spec/dependencies.md#dep-10)).
- Submodules live in `third_party/` or `external/` and are never changed
  there; no third-party code is copied in
  ([DEP-12](docs/spec/dependencies.md#dep-12),
  [DEP-13](docs/spec/dependencies.md#dep-13),
  [DEP-19](docs/spec/dependencies.md#dep-19)).
- A port is changed only through an overlay port
  ([DEP-26](docs/spec/dependencies.md#dep-26)).

## Repository and release

- `main` changes only through pull requests with passing checks
  ([REPO-4](docs/spec/repository.md#repo-4)); actions are pinned by commit
  SHA ([REPO-1](docs/spec/repository.md#repo-1)).
- Linux is the preferred platform; others remain possible
  ([TOOL-2](docs/spec/toolset.md#tool-2)).
- A release is the workspace at a tag `vX.Y.Z`, the same version as the
  top-level `project()` and `vcpkg.json`; packages keep versions of their
  own ([REL-1](docs/spec/release.md#rel-1) to
  [REL-3](docs/spec/release.md#rel-3)).
- Rules are cited by their ID (`CODE-9`), never by a section title
  ([specification](docs/spec/index.md#rule-ids)).

What to run before a pull request: [CONTRIBUTING.md](CONTRIBUTING.md).
