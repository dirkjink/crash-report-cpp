# Quality checks explained

How warnings, reproducible builds, clang-tidy, CodeQL and the sanitizers
work in this workspace, and why they are set up this way. The rules are in
the specification: [quality](../spec/quality.md) (QA-1 to QA-11); which CI
job runs which check is listed in [enforcement](../spec/enforcement.md).
The dependency scan is explained in the [vcpkg guide](vcpkg.md#scan),
spelling in the [code guide](code.md#spelling). Statements marked
*(tested)* were verified on this workspace with the tool versions of
[toolset](../spec/toolset.md).

| Preset | Runs | Where |
| --- | --- | --- |
| `tidy` | clang-tidy on every compiled file (`CMAKE_CXX_CLANG_TIDY`), every finding is an error; in a pull request only on the files the change can affect ([below](#tidy-in-pr)) | CI, and locally before a pull request |
| `asan` | AddressSanitizer and UndefinedBehaviorSanitizer, unit and functional tests | CI |
| `ci` | Release build with warnings as errors | CI |

All three pass on the template *(tested)*.

## Running the checks locally {#locally}

Every check of CI, and the other presets, from the workspace root. Every
preset uses the vcpkg toolchain; set `VCPKG_ROOT` first
([vcpkg guide](vcpkg.md#setup)). Which CI job runs which check:
[enforcement](../spec/enforcement.md).

```sh
export VCPKG_ROOT=~/vcpkg
cmake --workflow --preset ci                      # static, Release, -Werror, all tests
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy on every file, findings are errors
cmake --preset asan && cmake --build --preset asan && ctest --preset asan   # ASan + UBSan
clang-format --dry-run --Werror $(git ls-files '*.hpp' '*.cpp' '*.cppm' '*.h' '*.c')   # formatting check
codespell                                         # US English spelling, settings in .codespellrc
cmake --preset dev    && cmake --build --preset dev    && ctest --preset dev
cmake --preset shared && cmake --build --preset shared && ctest --preset shared
cmake --workflow --preset docs                    # coverage build, JUnit report, API reference (Doxygen)
python3 .github/scripts/generate-test-catalog.py --check   # every test has a rationale block

# Fuzzing (Clang only): libFuzzer + ASan + UBSan; every static test run replays the corpus anyway
CXX=clang++-20 cmake --preset fuzz && cmake --build --preset fuzz
mkdir -p /tmp/corpus   # libFuzzer adds new inputs to the first directory, which must exist
build/fuzz/libcrash_report/libcrash_report.core.text.fuzz -max_total_time=60 /tmp/corpus libcrash_report/fuzz/corpus/libcrash_report.core.text.fuzz

# Docs site locally, after the docs workflow preset; in a venv with
# pip install --require-hashes -r .github/docs-requirements.txt
# one --filter per package's source directory, as the Docs workflow takes
# them from the layout discovery
gcovr --root . --filter 'libcrash_report/libcrash_report/' --filter 'crash_report/crash_report/' \
      --filter 'workspaces/greet/phrasec/phrasec/' --filter 'workspaces/greet/libgreet/libgreet/' \
      --filter 'workspaces/greet/greet/greet/' \
      --exclude '.*\.test\.cpp$' --exclude '.*\.fuzz\.cpp$' \
      --gcov-executable gcov-13 --html-details build/docs/coverage/index.html build/docs
python3 .github/scripts/generate-test-catalog.py && python3 .github/scripts/generate-doc-pages.py
zensical serve                                    # http://localhost:8000, links to coverage/API go to Pages

# Ninja Multi-Config: one tree, configuration chosen at build/test/install time
cmake --workflow --preset multi                   # configure, build + test Debug and Release
cmake --build --preset multi-release              # or: cmake --build build/multi --config Release
ctest --preset multi-debug                        # plain ctest needs -C <config>, else "Not Run"
cmake --install build/multi --config Debug        # install both into build/multi-install
cmake --install build/multi --config Release

# Every value of every platform switch <PKG>_PLATFORM, with the preset ci
.github/scripts/check-platforms.sh

# Layout rules (docs/spec/enforcement.md, "Layout checker") and the checker's own tests
cmake -P .github/scripts/check-layout.cmake
cmake -P .github/scripts/check-layout-fixtures.cmake

# A nested workspace on its own, with its own presets and manifest
# (workspaces/greet/ is the template's example, removed by the adoption)
(cd workspaces/greet && cmake --workflow --preset ci)

# Every package on its own, in build order, then its tests against the installation
.github/scripts/standalone-build.sh /tmp/prefix          # static libraries
.github/scripts/standalone-build.sh /tmp/prefix shared   # shared libraries

# One package on its own, then its functional tests against the installation;
# without a preset, pass the vcpkg toolchain and the manifest of its workspace
TC=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake -S libcrash_report -B build/libcrash_report -G Ninja --toolchain $TC -DVCPKG_MANIFEST_DIR=$PWD
cmake --build build/libcrash_report && cmake --install build/libcrash_report --prefix /opt/crash_report
cmake -S libcrash_report/tests -B build/libcrash_report-tests -G Ninja --toolchain $TC \
      -DVCPKG_MANIFEST_DIR=$PWD -DCMAKE_PREFIX_PATH=/opt/crash_report
cmake --build build/libcrash_report-tests && ctest --test-dir build/libcrash_report-tests
```

The site build needs the generated pages first: the test evidence
(`generate-test-catalog.py`, after the preset `docs`) and the copies of
`SECURITY.md` and `CONVENTION.md` (`generate-doc-pages.py`); without
them, the `--strict` build fails.

## Warnings {#warnings}

`-Wall -Wextra -Wpedantic -Wconversion -Wdate-time -Wvla`
([QA-1](../spec/quality.md#qa-1)) are set once, as `WARNING_FLAGS` in the
hidden preset `flags` of the policy file; every preset begins its flags
with them ([structure guide](structure.md#presets)). The first package
that enables C adds `"CMAKE_C_FLAGS": "$env{WARNING_FLAGS} …"` next to
each `CMAKE_CXX_FLAGS` of the policy file; before, CMake would warn that
the variable is unused. Why they belong to the presets
and where `-Werror` applies ([PRE-6](../spec/presets.md#pre-6)) is
explained there as well.

## Reproducible builds {#reproducible}

The same commit and compiler give byte-identical objects, libraries and
programs, wherever the source is checked out and with debug information
([QA-2](../spec/quality.md#qa-2)) *(tested)*. The `ci` preset maps the
source directory away (`-ffile-prefix-map=${sourceDir}/=`); its build
directory and vcpkg's headers lie below it. `-Wdate-time` rejects
`__DATE__` and `__TIME__`. The Build workflow checks both (job
"Reproducible").

**Why the prefix map only in `ci`:** with it, debug information holds
relative paths, and a debugger started elsewhere than in the source
directory no longer finds the sources. The development presets keep
absolute paths; what ships is built like `ci`. A build directory outside
the sources is not covered by the map; a project that builds that way
adds `-ffile-prefix-map=<build dir>=build` *(tested)*.

## clang-tidy {#clang-tidy}

**Why clang-tidy in the build:** in 2025, 27 % of C++ developers used
Clang-Tidy, and more than a quarter used no analysis tool at all. Running
it as part of a preset makes it impossible to forget. `.clang-tidy` in the
workspace root enables the check groups of
[QA-3](../spec/quality.md#qa-3), makes every finding an error and holds
the naming options of [CODE-13](../spec/code.md#code-13).

`HeaderFilterRegex` matches the P1204R0 layout: sources live in
`<pkg>/<pkg>/`, headers generated at configure time in
`<build>/<pkg>/<pkg>/`. Headers in other layouts are not analyzed, nor are
third-party headers and those generated from an input: they are included
as `SYSTEM` ([DEP-9](../spec/dependencies.md#dep-9),
[QA-12](../spec/quality.md#qa-12)).

### Disabled checks {#disabled-checks}

| Check | Why off |
| --- | --- |
| `bugprone-easily-swappable-parameters` | Flags every function with two parameters of the same type |
| `cppcoreguidelines-avoid-magic-numbers`, `readability-magic-numbers` | Flags obvious literals; ES.45 is applied in review |
| `modernize-use-trailing-return-type` | Rewrites every function to `auto f() -> T`; not common practice |
| `readability-identifier-length` | Forbids `i`, `x`, `n` even in tiny scopes; NL.7 is applied in review |
| `misc-/cppcoreguidelines-non-private-member-variables-in-classes` | Flags public members of plain structs |
| `portability-avoid-pragma-once` ([clang-tidy 21+](../spec/toolset.md#code-quality-tools)) | Contradicts [CODE-5](../spec/code.md#code-5); flagged every header with clang-tidy 21 *(tested)* |
| `cppcoreguidelines-pro-bounds-avoid-unchecked-container-access` ([clang-tidy 23+](../spec/toolset.md#code-quality-tools)) | Flags every `operator[]`, also after an explicit size check *(tested)* |

One check option differs from clang-tidy's default:
`readability-function-cognitive-complexity` ignores macros
(`IgnoreMacros: true`). GoogleTest's `EXPECT_*` and `ASSERT_*` expand to
`if` and `else`, so a test of twenty assertions counts as a deeply nested
function and goes over the limit of 25 while its body is a straight list
of steps. In Beezer, the first project moved onto the template, twelve
tests went over the limit for this reason alone *(tested)*. The project's
own code has hardly any macros to hide behind:
`cppcoreguidelines-macro-usage` flags them.

### Tool versions {#tool-versions}

IDEs bundle their own clang-tidy, usually newer than the one in CI, and
the wildcard check groups grow with every release. Checks that contradict
the code rules are therefore excluded by name
([QA-6](../spec/quality.md#qa-6)); with that, the template is clean under
every clang-tidy version listed in
[toolset](../spec/toolset.md#code-quality-tools), and every listed
clang-format version produces identical output *(tested)*. Where IDE and
CI must agree exactly, point the IDE to the CI's clang-tidy binary.
`clang-tidy --verify-config` warns about excluded checks an older version
does not know yet; normal runs ignore them.

### Suppressions {#suppressions}

A suppression names the check and gives the reason
([QA-5](../spec/quality.md#qa-5)):

```cpp
// Version macros stay macros on purpose: consumers test them with #if.
// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum,modernize-macro-to-enum)
```

A bare `NOLINT` is indistinguishable from a forgotten bug, and it also
silences every check that a later clang-tidy version adds.

### clang-tidy in a pull request {#tidy-in-pr}

clang-tidy analyzes each translation unit on its own, and no compiler
cache keeps its results, so the full run grows with the project; in
NewGUI, a project on this template with many backends, it takes about an
hour and a half. The job "Build", the required check, waits for it. In a
pull request the job "Preset tidy" therefore only configures the preset
and runs `.github/scripts/tidy-changed.py`
([QA-4](../spec/quality.md#qa-4)), which analyzes:

- every changed source file that `compile_commands.json` compiles, except
  foreign code in `third_party/` and `external/`, which the build compiles
  without clang-tidy ([DEP-9](../spec/dependencies.md#dep-9));
- every source file that includes a changed header, directly or through
  other headers. The script matches the `#include` lines by path suffix,
  so it may analyze a few more files than needed, never fewer;
- every source file that includes a header the build generates from a
  changed file, be it a schema or a source of the generator. Ninja's build
  graph names the inputs of every file below `generated/`
  ([generated sources](generated-sources.md)).

When clang-tidy's configuration or the dependencies change
(`.clang-tidy`, the presets and the policy file, the vcpkg manifest and
configuration, an overlay port, the script itself), every file's findings
can change; then the script builds the whole preset. A build file
(`CMakeLists.txt`, `*.cmake`, a configured file such as `version.hpp.in`
or `*-config.cmake.in`) counts by where it is:

- directly in a workspace (the root or `workspaces/<name>/`), in a
  library package (`lib*`) outside its `tests/`, or outside every package
  (a `cmake/` directory of a workspace): the whole preset, because a
  workspace's settings and a library's usage requirements reach every
  consumer. Workspaces and packages come from the layout discovery
  (`.github/scripts/layout.py`), so a library of a nested workspace counts
  as a library;
- in a package's `tests/`: every compiled file of that `tests/` tree;
- elsewhere in a program package, a module of its `cmake/` directory
  included: every compiled file of the package.

A change to a `CMakeLists.txt` or `*.cmake` that touches only comments
and blank lines is ignored, and so is every change in
`.github/layout-fixtures/`, the layout checker's fixtures, which no build
compiles. A line that opens a bracket comment (`#[[`) counts as code,
because changing it can turn the lines below it into code. A push to
`main`, the weekly and a manual run always build the whole preset, so a
finding the selection misses, such as one that a header change causes in
a file that does not include that header, surfaces there at the latest.

clang-tidy runs from the build directory, as `CMAKE_CXX_CLANG_TIDY` runs
it, so `HeaderFilterRegex` applies as in the full run. Headers generated
at configure time (export headers, configured files) exist after
configuring. The files the build generates are built first, with their
generators; the selected files need no other build.

On the template *(tested)*: a naming violation in
`libcrash_report/libcrash_report/details/format.hpp` fails in the three source files that
include it; a changed `crash_report/crash_report/utility.cpp` is analyzed alone; a change
to `docs/` analyzes nothing; a change to `libcrash_report/CMakeLists.txt` or
`libcrash_report/libcrash_report/posix/CMakeLists.txt` builds the whole preset; a changed
`texts.phrases` analyzes `libgreet.cpp`, which includes the header
generated from it, and a changed header of its generator that source and
the generator's own; code added to `crash_report/CMakeLists.txt` analyzes the
three files of `crash_report/`, and to `libcrash_report/tests/CMakeLists.txt` the one
below it; a comment added to `crash_report/CMakeLists.txt`,
`libcrash_report/CMakeLists.txt` or `libcrash_report-config.cmake.in` analyzes nothing.

Locally, after `cmake --preset tidy`, the same selection checks a branch
against `main`; it analyzes the working tree:

```sh
python3 .github/scripts/tidy-changed.py --build-dir build/tidy \
    --base origin/main --head HEAD
```

### clang-tidy by hand {#tidy-by-hand}

Run it from the build directory, as the preset `tidy` does through
`CMAKE_CXX_CLANG_TIDY`: `cd build/<preset> && run-clang-tidy -p .`.
Started from the source root (or from outside the tree), clang-tidy 20
ignores the `HeaderFilterRegex` of `.clang-tidy` altogether, even `.*`,
and reports no finding in a header, silently *(tested)*.
`--config-file=.clang-tidy` or `--header-filter=` on the command line
work from anywhere.

## CodeQL {#codeql}

clang-tidy checks the code against conventions and known bug patterns,
one translation unit at a time. CodeQL ([QA-11](../spec/quality.md#qa-11))
follows data across functions and files, from where it enters to where it
is used, and looks for security flaws: an unchecked size that reaches a
copy, a format string from outside. It also analyzes the workflows, for
untrusted input in a `run:` step or a token with more rights than it
uses. `.github/workflows/codeql.yml` runs on its own, because uploading
the results needs `security-events: write`, which the Build workflow does
not get ([REPO-2](../spec/repository.md#repo-2)), and because an analysis
takes minutes.

Its result is not a required check: an alert shows in the pull request
and in the Security tab, and is fixed, or dismissed there with its reason.
A pull request that changes only documentation skips the analysis; the
paths are those that the job "Changes" of the Build workflow classifies
as documentation. The steps of `github/codeql-action` come in one
Dependabot pull request ([maintenance guide](maintenance.md#dependabot)).

## Sanitizers {#sanitizers}

They find use-after-free, overflow and undefined behavior at run time,
which neither compiler warnings nor clang-tidy can see. The preset `asan`
runs the unit and functional tests under AddressSanitizer and
UndefinedBehaviorSanitizer ([QA-7](../spec/quality.md#qa-7));
`-fno-sanitize-recover=undefined` makes undefined behavior fail the test
instead of only printing. Data races need ThreadSanitizer, which no
preset runs ([CODE-29](../spec/code.md#code-29) is a review rule).
Dependencies from vcpkg are not instrumented
([vcpkg guide](vcpkg.md#what-changes)); dependencies built from source
are.
