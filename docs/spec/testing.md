# Testing

Rules for unit tests, functional tests and fuzz targets. Keywords and the
rule format: [specification](index.md). Reasons:
[testing guide](../guide/testing.md).

### TEST-1: Unit tests live next to the code {#test-1}

A unit test MUST be a file `*.test.cpp` next to the code it tests, built
into an executable of its own and registered with the package's function
`<pkg>_add_unit_test()`, which derives the target and test name from the
path ([CMK-7](cmake.md#cmk-7)). A program package, whose few unit tests
link its object library, MAY register them with `add_executable()` and
`add_test()` instead, under the same names. The test passes with exit
code 0.

- *Enforced by:* [unit and functional tests](enforcement.md#tests);
  [review](enforcement.md#review)
- *Rationale:* [Unit tests](../guide/testing.md#unit-tests)

### TEST-2: What unit tests link {#test-2}

The unit tests of a library MUST link the library and MUST be registered
only in a static build. The unit tests of a program MUST link its
`OBJECT` library ([CMK-12](cmake.md#cmk-12)).

- *Enforced by:* [unit and functional tests](enforcement.md#tests)
- *Rationale:* [Unit tests](../guide/testing.md#unit-tests)

### TEST-3: Functional tests run against the installation {#test-3}

A package's functional tests MUST be a project of their own in `tests/`
that uses only the public API, through the export name
([CMK-13](cmake.md#cmk-13)); a library's tests have one subdirectory per
test. They MUST pass in the build tree and against the installation,
static and shared. A test of a program MUST run the program:
`$<TARGET_FILE:<program>>` in the build tree, `find_program()` in
`CMAKE_PROGRAM_PATH` only against the installation. It MUST check the
exit code as well as the output, so not with `PASS_REGULAR_EXPRESSION`
alone, which ignores the exit code.

- *Enforced by:* [unit and functional tests](enforcement.md#tests);
  [standalone build](enforcement.md#standalone)
- *Rationale:* [Functional tests](../guide/testing.md#functional-tests)

### TEST-4: The test switches {#test-4}

A package MUST call `include(CTest)` only when `PROJECT_IS_TOP_LEVEL`, and
MUST offer `option(<PKG>_BUILD_TESTS … ${PROJECT_IS_TOP_LEVEL})`. A
workspace MUST call `include(CTest)` (a nested workspace only when it is
top level) and MUST switch on the tests of its packages by setting
`<PKG>_BUILD_TESTS` as a normal variable.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Test switches](../guide/testing.md#switches)

### TEST-5: GoogleTest, if a framework {#test-5}

A test MAY use no framework. A test that uses one MUST use GoogleTest.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Frameworks](../guide/testing.md#frameworks)

### TEST-6: Tests are deterministic {#test-6}

A test MUST NOT sleep, read the wall-clock time or use the network. Time
and randomness MUST be injected.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Frameworks](../guide/testing.md#frameworks)

### TEST-7: Every test opens with a rationale block {#test-7}

Every test MUST open with three comments in this order: `What is tested:`,
`Success criteria:`, `Why it matters:`. A label MAY continue over indented
lines; there is no fourth label. Given/When/Then comments that follow MUST
be separated by a line holding only `//`. The block MUST stand at the top
of `main()` of a test executable or of the entry point of a fuzz target
(`LLVMFuzzerTestOneInput()`, or the body of the package's macro
`<PKG>_FUZZ_TARGET(<Name>)` that defines it, [TEST-8](#test-8)), at the
top of the body of a GoogleTest `TEST(Suite, Name)`, or, for a test that
only runs a program, as `#` comments directly above its
`add_test(NAME <name> …)`. A program below a package's `tests/` that is no
test but the input of one, built or run by it, MUST instead carry a
comment line `// Not a test: <the test>` naming that test.

```cpp
int main() {
  // What is tested: crash_report::greet() builds the greeting around the name.
  // Success criteria: greet("World") returns exactly "Hello, <World>!".
  // Why it matters: the greeting is the library's contract.
  //
  // When / Then
  return crash_report::greet("World") == "Hello, <World>!" ? 0 : 1;
}
```

- *Enforced by:* [test rationale](enforcement.md#test-rationale)
- *Rationale:* [Test evidence](../guide/testing.md#evidence)

### TEST-8: Code that reads outside data is fuzzed {#test-8}

Code that processes data from outside or computes bounds MUST have a fuzz
target: a file `*.fuzz.cpp` next to the code, registered with the
package's function `<pkg>_add_fuzz_target()`, that defines
`LLVMFuzzerTestOneInput`, directly or through a macro of the package named
`<PKG>_FUZZ_TARGET`, checks the invariants of the code under test and
calls `std::abort()` when one breaks. Its corpus MUST live in
`<pkg>/fuzz/corpus/<target>/` and hold at least one input. Every test run
with static libraries (the replay links like a unit test,
[TEST-1](#test-1)) MUST replay the empty input and the corpus, linked
with `<pkg>/fuzz/regression_main.cpp`; a missing, empty or unreadable
corpus MUST fail it. The preset `fuzz` of every workspace whose build
holds the package MUST set the package's option `<PKG>_FUZZING` to `ON`
([PRE-3](presets.md#pre-3)), or the target is never fuzzed.

- *Enforced by:* [unit and functional tests](enforcement.md#tests)
  (regression); [fuzzing](enforcement.md#fuzzing);
  [layout checker](enforcement.md#layout) (the option in the preset);
  [review](enforcement.md#review) (which code needs a target)
- *Rationale:* [Fuzzing](../guide/testing.md#fuzzing)

### TEST-9: A finding joins the corpus {#test-9}

An input that a fuzz target found failing MUST be added to the target's
corpus, in the same change that fixes the code.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Fuzzing](../guide/testing.md#fuzzing)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Section 9 | `CONVENTION.md` | TEST-1, TEST-5, TEST-6, TEST-7, TEST-8, TEST-9; [LAY-15](layout.md#lay-15) (generated pages) |
| Item 4 of "Library package" | CMake structure guide | TEST-4 |
