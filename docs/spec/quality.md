# Quality

Rules for the checks that keep the code clean: warnings, reproducible
builds, static analysis with clang-tidy and CodeQL, sanitizers, spelling
and the dependency scan.
Keywords and the rule format: [specification](index.md). The reasons and
how the checks work are in the [quality guide](../guide/quality.md).

## Builds

### QA-1: Warning flags {#qa-1}

Every configure preset MUST compile C++, and C once a package enables
it, with at least `-Wall -Wextra -Wpedantic -Wconversion -Wdate-time
-Wvla`. The flags MUST be set once in the policy file
([PRE-1](presets.md#pre-1)), as the variable `WARNING_FLAGS` of the
hidden preset `flags`, and every preset that sets its own
`CMAKE_CXX_FLAGS` or `CMAKE_C_FLAGS` MUST begin them with
`$env{WARNING_FLAGS}`; warnings are errors as
[PRE-6](presets.md#pre-6) says.

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile)
  (the flags); [review](enforcement.md#review) (where they are set)
- *Rationale:* [Warnings](../guide/quality.md#warnings)

### QA-2: Reproducible builds {#qa-2}

The same commit built with the same compiler and preset `ci` MUST give
byte-identical objects, libraries and programs wherever the sources are
checked out, with debug information. `ci` MUST map the source directory
away (`-ffile-prefix-map=${sourceDir}/=`); `__DATE__` and `__TIME__` MUST
NOT be used.

- *Enforced by:* [reproducible build](enforcement.md#reproducible);
  [compiler warnings as errors](enforcement.md#compile) (`-Wdate-time`)
- *Rationale:* [Reproducible builds](../guide/quality.md#reproducible)

## Static analysis

### QA-3: clang-tidy configuration {#qa-3}

The workspace's `.clang-tidy` MUST enable the check groups `bugprone-*`,
`clang-analyzer-*`, `cppcoreguidelines-*`, `misc-*`, `modernize-*`,
`performance-*`, `portability-*` and `readability-*`, and MUST make every
finding an error (`WarningsAsErrors: '*'`). A check MUST be disabled only
by name, with its reason in the [quality guide](../guide/quality.md#disabled-checks).

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [clang-tidy](../guide/quality.md#clang-tidy)

### QA-4: What clang-tidy analyzes {#qa-4}

The preset `tidy` MUST analyze every translation unit of the workspace's
own code. In a pull request, CI MAY analyze only the files that the change
can affect, but never fewer; a push to `main`, the weekly and a manual run
MUST analyze every file.

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy)
- *Rationale:* [clang-tidy in a pull request](../guide/quality.md#tidy-in-pr)

### QA-5: Suppressions carry their reason {#qa-5}

A suppressed finding MUST name its check, `NOLINT(<check>)` or
`NOLINTBEGIN(<check>)` and `NOLINTEND(<check>)`, with a comment that says
why. A bare `NOLINT` MUST NOT be used.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Suppressions](../guide/quality.md#suppressions)

### QA-12: Generated sources are not checked against our conventions {#qa-12}

clang-tidy MUST skip the sources the build generates from an input
([CMK-19](cmake.md#cmk-19)): a source MUST set the property
`SKIP_LINTING`, and the directory `generated/` of the headers MUST be a
`SYSTEM` include directory of the target. The code rules (`CODE`) do not
apply to them. A source whose generator is not ours and causes
compiler warnings MAY set `COMPILE_OPTIONS -w`, the only exception to
[PRE-1](presets.md#pre-1) in a package. A generated source that is checked
in ([CMK-21](cmake.md#cmk-21)) is checked like any other.

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy) (a finding in a
  generated source); [review](enforcement.md#review)
- *Rationale:* [Checks on generated sources](../guide/generated-sources.md#checks)

### QA-6: Every listed tool version agrees {#qa-6}

The code MUST be free of findings under every clang-tidy version that
[TOOL-6](toolset.md#tool-6) lists, and every listed
clang-format version MUST produce the same output. A check of a newer
clang-tidy version that contradicts the code rules MUST be disabled by
name ([QA-3](#qa-3)).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Tool versions](../guide/quality.md#tool-versions)

## Sanitizers

### QA-7: Tests pass under the sanitizers {#qa-7}

The unit and functional tests MUST pass under AddressSanitizer and
UndefinedBehaviorSanitizer (preset `asan`), with undefined behavior not
recoverable (`-fno-sanitize-recover=undefined`).

- *Enforced by:* [sanitizers](enforcement.md#asan)
- *Rationale:* [Sanitizers](../guide/quality.md#sanitizers)

## Spelling

### QA-8: Spelling is checked {#qa-8}

Every file of the repository MUST pass codespell with the workspace's
`.codespellrc`, which checks for British spelling
([CODE-34](code.md#code-34)). Only build output, the local docs site,
`.git/`, `.cache/` and the code under `third_party/` and `external/`
([DEP-22](dependencies.md#dep-22)) MAY be skipped.

- *Enforced by:* [spelling](enforcement.md#codespell)
- *Rationale:* [Spelling](../guide/code.md#spelling)

### QA-11: CodeQL analyzes the code and the workflows {#qa-11}

CodeQL MUST analyze the C and C++ code and the workflows on every pull
request that changes more than documentation, every push to `main` and
weekly. An alert MUST be fixed, or dismissed in the Security tab with its
reason.

- *Enforced by:* [static analysis with CodeQL](enforcement.md#codeql)
- *Rationale:* [CodeQL](../guide/quality.md#codeql)

## Dependency scan

### QA-9: The shipped ports are scanned {#qa-9}

The SBOM of the vcpkg ports that ship MUST be scanned against the OSV
database on every pull request that changes more than documentation,
every push to `main` and weekly; a known
advisory MUST fail the scan. The scan MUST NOT be part of the required
check.

- *Enforced by:* [dependency scan](enforcement.md#dependency-scan)
- *Rationale:* [Vulnerability scan](../guide/vcpkg.md#scan)

### QA-10: Scan exceptions expire {#qa-10}

An advisory MAY be excepted in `osv-scanner.toml` only when it cannot be
fixed yet and is provably not exploitable here, with its reason and an
expiry date (`ignoreUntil`). The scan itself MUST NOT be removed or
switched off.

- *Enforced by:* [dependency scan](enforcement.md#dependency-scan)
  (an expired exception no longer applies); [review](enforcement.md#review)
- *Rationale:* [Vulnerability scan](../guide/vcpkg.md#scan)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Section 2 (warnings, reproducible builds) | `CONVENTION.md` | QA-1, QA-2 |
| Section 10 | `CONVENTION.md` | QA-3, QA-4, QA-6, QA-7 |
| Section 1 (suppressions), section 8 (suppressions, spelling) | `CONVENTION.md` | QA-5, QA-8 |
| "SBOM and vulnerability scan" (the scan) | `docs/VCPKG.md` | QA-9, QA-10 |
