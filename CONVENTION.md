# Conventions

The most important conventions of this workspace on one page. They are those
of the template [cmake-canonical](https://github.com/dirkjink/cmake-canonical),
which holds the full text; this repository keeps no copy of it:

- the [specification](https://dirkjink.github.io/cmake-canonical/spec/) states the rules,
  each with an ID. Each line below sums up some of them and cites their IDs;
  where this page and the specification differ, the specification applies;
- the [guide](https://dirkjink.github.io/cmake-canonical/guide/) gives the reasons;
- [enforcement](https://dirkjink.github.io/cmake-canonical/spec/enforcement/) names what
  checks each rule.

Comments and messages in this repository that name a file in `docs/spec/` or
`docs/guide/` mean the file of that name in the template.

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
  ([LAY-1](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-1)).
- A package holds one library or one program and configures, builds,
  tests and installs on its own ([LAY-2](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-2)).
- Sources and headers live side by side in `<pkg>/<pkg>/`, not in
  `include/` and `src/` ([LAY-3](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-3)); `details/`
  is installed, `private/` never ([LAY-4](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-4)).
- Packages share no CMake code, and no path leaves its directory: no
  `CMAKE_SOURCE_DIR`, no `..`, no `include()` from outside
  ([LAY-5](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-5), [LAY-6](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-6)).
- A workspace only adds its packages and nested workspaces, producers
  before consumers ([LAY-9](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-9) to
  [LAY-11](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-11)).
- A nested workspace has its own presets and manifest and uses only its
  own packages ([LAY-8](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-8),
  [LAY-12](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-12),
  [LAY-13](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-13)).

## CMake

- `cmake_minimum_required(VERSION 3.28...4.4)`, an in-source guard, then
  `project()` with a `VERSION` ([CMK-1](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-1) to
  [CMK-3](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-3)).
- Only `target_*` commands with `PUBLIC`, `PRIVATE` or `INTERFACE`; no
  directory-wide commands, no `file(GLOB)`, the standard through
  `target_compile_features()` ([CMK-4](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-4) to
  [CMK-6](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-6)).
- Names ([CMK-7](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-7)): package and target
  `libcrash_report`, export `crash_report::crash_report`, macros `LIBCRASH_REPORT_*`, test switch
  `LIBCRASH_REPORT_BUILD_TESTS`, unit test `libcrash_report.core.text.test` from its
  path.
- Headers go into file sets and are installed only through them; the
  installation with its package configuration is the contract
  ([CMK-9](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-9), [CMK-14](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-14),
  [CMK-15](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-15)).
- A package uses another only by its export name:
  `if(NOT TARGET crash_report::crash_report) find_package(libcrash_report … CONFIG REQUIRED) endif()`
  ([CMK-13](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-13)).
- Sources generated from a schema or a language of our own: the input lies
  beside the code in `<pkg>/<pkg>/`, the output below `generated/` in the
  build tree, never checked in; every generated file is declared in
  `OUTPUT` and in the target ([LAY-3](https://dirkjink.github.io/cmake-canonical/spec/layout/#lay-3),
  [CMK-19](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-19),
  [CMK-20](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-20)).
- A program puts everything but `main()` into the `OBJECT` library
  `<pkg>_objects` ([CMK-12](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-12)).

## Presets

- Build policy (warnings, `-Werror`, static or shared, sanitizers,
  coverage) lives in presets, never in a `CMakeLists.txt`
  ([PRE-1](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-1)).
- Presets exist only at a workspace root; `CMakePresets.policy.json` is
  the same in every workspace ([PRE-2](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-2),
  [PRE-3](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-3)).
- The presets are `dev`, `shared`, `ci`, `multi`, `tidy`, `asan`, `docs`
  and `fuzz`; `ci`, `docs` and CI treat warnings as errors
  ([PRE-4](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-4),
  [PRE-6](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-6)).
- Personal settings go into `CMakeUserPresets.json`; `VCPKG_ROOT` comes
  from the environment ([PRE-7](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-7),
  [PRE-9](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-9)).

## Code

- C++20 and C17, without compiler extensions
  ([CODE-1](https://dirkjink.github.io/cmake-canonical/spec/code/#code-1), [CODE-2](https://dirkjink.github.io/cmake-canonical/spec/code/#code-2)).
- Files: `.cpp`, `.hpp`, `.test.cpp`, `.cppm`, `.c`, `.h`, named
  `lower_case`; headers use `#pragma once` and compile on their own
  ([CODE-3](https://dirkjink.github.io/cmake-canonical/spec/code/#code-3) to [CODE-6](https://dirkjink.github.io/cmake-canonical/spec/code/#code-6)).
- Includes always as `<libcrash_report/core/text.hpp>`, never with `""`, in five
  groups: own header, same package, other packages, standard library,
  system ([CODE-9](https://dirkjink.github.io/cmake-canonical/spec/code/#code-9),
  [CODE-10](https://dirkjink.github.io/cmake-canonical/spec/code/#code-10)).
- clang-format decides the formatting
  ([CODE-12](https://dirkjink.github.io/cmake-canonical/spec/code/#code-12),
  [CODE-38](https://dirkjink.github.io/cmake-canonical/spec/code/#code-38)).
- Names: types `PascalCase`, everything else `lower_case`, private members
  `lower_case_`, macros `UPPER_CASE` with the package prefix
  ([CODE-13](https://dirkjink.github.io/cmake-canonical/spec/code/#code-13)).
- Namespaces: `crash_report` for `libcrash_report`, one nested level per public
  subdirectory (`crash_report::core`), internals in `details`, programs in
  `<name>_app` ([CODE-14](https://dirkjink.github.io/cmake-canonical/spec/code/#code-14) to
  [CODE-19](https://dirkjink.github.io/cmake-canonical/spec/code/#code-19)).
- RAII and no `new`/`delete`, the rule of zero, `explicit`, `override`,
  `enum class`, `nullptr`, no C-style casts, `[[nodiscard]]` on results
  that must not be ignored ([CODE-22](https://dirkjink.github.io/cmake-canonical/spec/code/#code-22) to
  [CODE-28](https://dirkjink.github.io/cmake-canonical/spec/code/#code-28)).
- US English; comments say why; the public API is documented with `///`;
  a TODO reads `TODO(<issue or phase>): <next action>`
  ([CODE-34](https://dirkjink.github.io/cmake-canonical/spec/code/#code-34) to
  [CODE-37](https://dirkjink.github.io/cmake-canonical/spec/code/#code-37)).

## Platform code

- Code for one platform lives in a directory of its own (`posix/`,
  `generic/`), chosen by the cache variable `LIBCRASH_REPORT_PLATFORM`; one
  declaration in `private/`, one definition and one unit test per
  directory ([PLAT-1](https://dirkjink.github.io/cmake-canonical/spec/platform/#plat-1) to
  [PLAT-3](https://dirkjink.github.io/cmake-canonical/spec/platform/#plat-3)).
- Where `#if` is unavoidable, only `<pkg>/<pkg>/private/platform_config.hpp`
  tests the compiler's and the platform's macros; code reads its flags
  with `#if LIBCRASH_REPORT_IS(OS_LINUX)`, never with `#ifdef`
  ([PLAT-4](https://dirkjink.github.io/cmake-canonical/spec/platform/#plat-4),
  [PLAT-5](https://dirkjink.github.io/cmake-canonical/spec/platform/#plat-5)).
- The header is tested against the target CMake found, and a mistyped
  flag, a missing include and an unknown target do not compile
  ([PLAT-6](https://dirkjink.github.io/cmake-canonical/spec/platform/#plat-6)).

## Tests

- Unit tests are `*.test.cpp` files next to the code
  ([TEST-1](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-1)); functional tests in `tests/`
  use only the public API and pass against the installation
  ([TEST-3](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-3)).
- No framework, or GoogleTest; no sleeping, no wall-clock time, no network
  ([TEST-5](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-5),
  [TEST-6](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-6)).
- Every test opens with a rationale block
  ([TEST-7](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-7)):

  ```cpp
  // What is tested: …
  // Success criteria: …
  // Why it matters: …
  ```

- Code that reads outside data has a fuzz target `*.fuzz.cpp` with a
  corpus, and a failing input found joins the corpus with its fix
  ([TEST-8](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-8),
  [TEST-9](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-9)).

## Quality

- Warnings `-Wall -Wextra -Wpedantic -Wconversion …` are set once in the
  policy file; builds are reproducible ([QA-1](https://dirkjink.github.io/cmake-canonical/spec/quality/#qa-1),
  [QA-2](https://dirkjink.github.io/cmake-canonical/spec/quality/#qa-2)).
- Every clang-tidy finding is an error; a suppression names its check
  (`NOLINT(<check>)`) and its reason ([QA-3](https://dirkjink.github.io/cmake-canonical/spec/quality/#qa-3),
  [QA-5](https://dirkjink.github.io/cmake-canonical/spec/quality/#qa-5)).
- Tests pass under AddressSanitizer and UndefinedBehaviorSanitizer, and
  every file passes codespell ([QA-7](https://dirkjink.github.io/cmake-canonical/spec/quality/#qa-7),
  [QA-8](https://dirkjink.github.io/cmake-canonical/spec/quality/#qa-8)).

## Dependencies

- One vcpkg manifest per workspace, none per package; the registry is
  pinned in `vcpkg-configuration.json` ([DEP-1](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-1),
  [DEP-6](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-6)).
- Prebuilt through `find_package` first, then a git submodule, FetchContent
  last and pinned ([DEP-8](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-8),
  [DEP-10](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-10)).
- Submodules live in `third_party/` or `external/` and are never changed
  there; no third-party code is copied in
  ([DEP-12](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-12),
  [DEP-13](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-13),
  [DEP-19](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-19)).
- A port is changed only through an overlay port
  ([DEP-26](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-26)).

## Repository and release

- `main` changes only through pull requests with passing checks
  ([REPO-4](https://dirkjink.github.io/cmake-canonical/spec/repository/#repo-4)); actions are pinned by commit
  SHA ([REPO-1](https://dirkjink.github.io/cmake-canonical/spec/repository/#repo-1)).
- Linux is the preferred platform; others remain possible
  ([TOOL-2](https://dirkjink.github.io/cmake-canonical/spec/toolset/#tool-2)).
- A release is the workspace at a tag `vX.Y.Z`, the same version as the
  top-level `project()` and `vcpkg.json`; packages keep versions of their
  own ([REL-1](https://dirkjink.github.io/cmake-canonical/spec/release/#rel-1) to
  [REL-3](https://dirkjink.github.io/cmake-canonical/spec/release/#rel-3)).
- Rules are cited by their ID (`CODE-9`), never by a section title
  ([specification](https://dirkjink.github.io/cmake-canonical/spec/#rule-ids)).

What to run before a pull request: [CONTRIBUTING.md](CONTRIBUTING.md).
