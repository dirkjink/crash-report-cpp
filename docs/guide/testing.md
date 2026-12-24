# Testing

There are two kinds of tests with separate tasks, and fuzz targets for code
that processes outside data. Unit tests check internals and live next to
the code; functional tests check only the public API and also run against
the installation. The rules are in the specification
([testing](../spec/testing.md)); this guide explains them.

|  | Unit tests | Functional tests |
| --- | --- | --- |
| Location | `*.test.cpp` next to the tested code | `tests/<name>/` in the package root |
| Sees | internals too, e.g. `details/` | only the public API |
| Project | part of the package project | own `project()` |
| Links against | `libcrash_report` or `crash_report_objects` | `crash_report::crash_report` from the build tree or the installation |
| Runs for libraries | only in the static build | static and shared |

## Unit tests {#unit-tests}

```cmake
# package root; libcrash_report_add_unit_test() is shown in the structure guide, "Subdirectories"
libcrash_report_add_unit_test(libcrash_report/libcrash_report.test.cpp)
libcrash_report_add_unit_test(libcrash_report/core/text.test.cpp)
libcrash_report_add_unit_test(libcrash_report/details/format.test.cpp)
```

**Why next to the code** ([TEST-1](../spec/testing.md#test-1)): P1204R0
puts unit tests directly next to the tested module, which keeps both
together when changing them. CTest evaluates the exit code, so a test
framework is optional. Every test preset fails when it finds no test
(`noTestsAction`, [PRE-4](../spec/presets.md#pre-4)), and so does every
`ctest` of the standalone build: a package whose tests drop out of the
build, a switch left off, fails instead of passing with nothing run. Files are listed explicitly, not found with
`file(GLOB)`, for the same reason as headers
([structure guide](structure.md#file-sets)); the target names follow from
the path ([naming](structure.md#naming)).

**Why library unit tests run only in the static build**
([TEST-2](../spec/testing.md#test-2)): with `hidden` visibility, a shared
library does not export its internals. The unit test for
`details::decorate` then fails with "undefined reference" (tested).
Functional tests use only exported symbols and run in both variants. The
preset `dev` builds static, `shared` builds shared.

**An alternative for libraries that are only ever shared: the `OBJECT`
pattern.** The sources then live in an object library that the library and
its unit tests link against. This also works in the shared build (tested).
Without `OBJECTS DESTINATION`, CMake exports the object library as
`INTERFACE IMPORTED` and installs no `.o` files (tested). The price: a
second target per library, PIC and `libcrash_report_EXPORTS` by hand, and
dependencies spread over two targets. This only pays off if the library
never exists as a static one, as with plugins.

## Functional tests {#functional-tests}

```cmake
cmake_minimum_required(VERSION 3.28...4.4)
# in-source guard as in every project() file
project(libcrash_report-tests LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
if(NOT TARGET crash_report::crash_report)
  find_package(libcrash_report 0.1 CONFIG REQUIRED)
endif()
```

**Why a project of their own** ([TEST-3](../spec/testing.md#test-3)): the
same test project runs in the build tree and against an installation,
without code changes (tested, static and shared). Against the installation,
errors show up that are invisible in the build tree; in the template, these
were a missing RPATH and access to private headers. CI therefore builds
every package on its own and runs its tests against the installation
([standalone build](../spec/enforcement.md#standalone)); only this step
uncovers includes of a neighboring package's private headers, which
compile in the workspace (tested).

**Tests of a program call the program:** in the build tree through
`$<TARGET_FILE:crash_report>`, built on its own through `find_program` in
`CMAKE_PROGRAM_PATH` only (`NO_DEFAULT_PATH`, `NO_CACHE`: a `crash_report` in the
`PATH` or a stale cache entry would test another binary). The generator
expression is also right in multi-config trees, where the program lies
under `Debug/` or `Release/`; a fixed path such as
`${CMAKE_BINARY_DIR}/crash_report` would break there. Each test runs the program
through `tests/expect-output.cmake`, which checks the exit code and the
whole output ([TEST-3](../spec/testing.md#test-3)). CTest's
`PASS_REGULAR_EXPRESSION` would ignore the exit code: a program that
prints the right line and then fails, crashes or reports a leak under
AddressSanitizer would pass *(tested)*.

## Test switches {#switches}

```cmake
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
endif()
option(LIBCRASH_REPORT_BUILD_TESTS "Build libcrash_report unit and functional tests" ${PROJECT_IS_TOP_LEVEL})
```

[TEST-4](../spec/testing.md#test-4): built on its own, a package tests
itself. Whoever includes it with `add_subdirectory` or FetchContent does
not build the tests along. The workspace calls `include(CTest)` itself and
sets the switches as normal variables: with policy CMP0077 (NEW from
minimum version 3.13 on), `option()` takes over a normal variable set
beforehand, so the workspace switches the tests on without touching the
cache.

## Frameworks and determinism {#frameworks}

[TEST-5](../spec/testing.md#test-5): GoogleTest is the most used C++ test
framework (31 % in 2025, next is CppUnit with 8 %), and also the most used
in C (13 %). [TEST-6](../spec/testing.md#test-6): a test that depends on
time, scheduling or the network fails at random, and a test that fails at
random is ignored.

## Test evidence {#evidence}

[TEST-7](../spec/testing.md#test-7): from the rationale blocks and a real
test run, `.github/scripts/generate-test-catalog.py` generates the
[test-evidence page](../tests/test-evidence.md) of the docs site. The page
shows for every test why it exists and what it proves, generated from the
code and a real run, so it cannot drift from the suite. The Build workflow
checks the blocks on every pull request
([test rationale](../spec/enforcement.md#test-rationale)); a test without a
block fails it, as does a malformed block.

The check finds a test by its form: a `TEST()` head whose name
clang-format moved to the next line counts, and so does the body of a
package's macro `<PKG>_FUZZ_TARGET(<Name>) { … }`, which a package with
many fuzz targets can use to define `LLVMFuzzerTestOneInput` once, with
shared helpers. Every `main()` below a package's `tests/` counts as a
test; a program there that a test only builds or runs as its input, such
as a program that must fail to link, names that test instead:

```cpp
// Not a test: libcrash_report-tests.no-link, which builds it and expects the link to fail.
int main() { return crash_report::internal_function(); }
```

An `add_test()` that runs a program instead of a test source of its own
needs the block directly above it; a blank line or a command in between
separates the two, and the check reports the test. Where a helper function
names the test's source through a variable, only the build knows the
source: the page generation, not `--check`, finds a missing block there.

```sh
python3 .github/scripts/generate-test-catalog.py --check   # every test has a well-formed block
```

## Fuzzing {#fuzzing}

[TEST-8](../spec/testing.md#test-8): a fuzz target is a `*.fuzz.cpp` next
to the code, like a unit test, registered through a second function of the
package:

```cmake
libcrash_report_add_fuzz_target(libcrash_report/core/text.fuzz.cpp)   # target libcrash_report.core.text.fuzz
```

The same source runs two ways:

- **regression, in every test run with static libraries** and with every
  compiler, as the test `libcrash_report.core.text.fuzz`: linked with
  `fuzz/regression_main.cpp`, it replays the empty input and every file in
  its corpus `fuzz/corpus/<target>/` (tested). A corpus that is missing,
  empty or unreadable fails the test, so a renamed target or a new one
  without inputs cannot replay nothing and pass
  ([TEST-8](../spec/testing.md#test-8)); the nightly job fails the same
  way;
- **fuzzing, nightly** in the workflow `fuzz.yml`: with `LIBCRASH_REPORT_FUZZING`
  (preset `fuzz`, Clang only: enabled only when `CXX` names Clang), it becomes a libFuzzer executable that runs
  with AddressSanitizer and UndefinedBehaviorSanitizer, one job per target
  (tested).

```sh
CXX=clang++-20 cmake --preset fuzz && cmake --build --preset fuzz
mkdir -p /tmp/corpus   # libFuzzer adds new inputs to the first directory, which must exist
build/fuzz/libcrash_report/libcrash_report.core.text.fuzz -max_total_time=60 /tmp/corpus libcrash_report/fuzz/corpus/libcrash_report.core.text.fuzz
```

The standard entry point `LLVMFuzzerTestOneInput` needs no framework,
OSS-Fuzz and the OpenSSF Scorecard recognize it, and the regression mode
keeps every finding fixed with any compiler. The targets are found by their
file name; there is no list of them.

**A finding** ([TEST-9](../spec/testing.md#test-9)) comes as the artifact
`fuzz-finding-<target>` of the nightly run. It goes into the target's
corpus, where it is a permanent regression input from then on, and the
code is fixed in the same change.
