# Enforcement

Every automated check of this repository, and the rules each one enforces.
A rule names its checks in *Enforced by*; each check below lists exactly
those rules, and `.github/scripts/check-docs.py` verifies that both sides
agree. Rules that no automated check covers are listed under
[review](#review): that list shows where "prove, don't assume" has gaps.

A check MAY list "none yet": it then guards a practice for which the
specification has no rule yet. At present every check is named by a
rule.

The required status checks for `main` are the job "Build" of the Build
workflow and the jobs "Build site" and "Build site (MkDocs)" of the Docs
workflow, which runs on every pull request
([branch protection](#branch-protection)). "Build" passes only if every
job of its workflow passes, except the dependency scan. For a pull request
that changes only documentation, the jobs that build, test or scan the code
are skipped and count as passed; the layout check, the formatting,
spelling, gitlink and rationale checks and the documentation check still
run.

## Build workflow: every pull request and every push to `main`

`.github/workflows/build.yml`; also weekly and on demand.

### Compiler warnings as errors {#compile}

- *What:* every translation unit compiles without a warning under the
  flags of the policy presets, with `CMAKE_COMPILE_WARNING_AS_ERROR`: set
  by the preset `ci`, on the command line for the others.
- *Runs:* jobs "Linux (gcc-13, gcc-14, clang-18, clang-20)" with the
  workflow preset `ci`; jobs "Preset multi, shared, asan" (gcc-13); the
  Docs workflow with the preset `docs`.
- *Enforces:* LAY-11, CMK-20, PRE-4, PRE-6, CODE-2, PLAT-5, QA-1, QA-2, TOOL-3, TOOL-5.

### Unit and functional tests {#tests}

- *What:* every registered test passes: unit tests, functional tests
  in the build tree, fuzz targets in regression mode.
- *Runs:* the jobs of [compile](#compile) through `ctest` or the workflow
  presets.
- *Enforces:* CMK-8, TEST-1, TEST-2, TEST-3, TEST-8, CODE-25, PLAT-6, TOOL-5.

### Sanitizers {#asan}

- *What:* the tests run without a finding of AddressSanitizer or
  UndefinedBehaviorSanitizer.
- *Runs:* job "Preset asan (gcc-13)".
- *Enforces:* PRE-4, QA-7.

### clang-tidy {#clang-tidy}

- *What:* no finding of the checks configured in `.clang-tidy`; findings
  are errors. In a pull request only the files the change can affect
  (`.github/scripts/tidy-changed.py`), otherwise every file.
- *Runs:* job "Preset tidy (gcc-13)", with clang-tidy 20.
- *Enforces:* PRE-4, CODE-8, CODE-13, CODE-20, CODE-22, CODE-24, CODE-26, CODE-27, CODE-28, QA-3, QA-4, QA-12, TOOL-6.

### Layout checker {#layout}

- *What:* `.github/scripts/check-layout.cmake` on the repository, then on
  its fixture trees (`check-layout-fixtures.cmake`).
- *Runs:* job "Layout", also for documentation-only changes.
- *Enforces:* LAY-1, LAY-3, LAY-6, LAY-7, LAY-8, LAY-9, LAY-10, LAY-11, LAY-12, LAY-13, PRE-2, PRE-3, DEP-1, DEP-2, DEP-3, DEP-4, DEP-13, TEST-8, CODE-38, PLAT-4, PLAT-5.

### Standalone build {#standalone}

- *What:* every package built, tested and installed on its own with the
  manifest of its workspace, then its `tests/` against the installation,
  once with static and once with shared libraries; one installation
  prefix per workspace; a `ctest` that finds no test fails
  (`.github/scripts/standalone-build.sh`).
- *Runs:* jobs "Standalone against an installation (static, shared;
  gcc-13)".
- *Enforces:* LAY-2, LAY-13, CMK-9, CMK-12, CMK-13, CMK-14, CMK-15, CMK-19, CMK-22, TEST-3, DEP-1, DEP-7.

### Nested workspace standalone {#workspace-standalone}

- *What:* every nested workspace configured, built and tested with its own
  presets and manifest (`cmake --workflow --preset ci` in its directory).
- *Runs:* job "Workspace &lt;name&gt; standalone (gcc-13)", one per nested
  workspace; skipped when there is none.
- *Enforces:* LAY-6, LAY-13, DEP-1.

### Platform switches {#platforms}

- *What:* every value of every package's switch `<PKG>_PLATFORM`, read
  from the cache after configuring the preset `ci`
  (`.github/scripts/check-platforms.sh`): the values include `auto`;
  every other value configures, builds and passes every test with the
  preset `ci`; a value outside them stops the configuration.
- *Runs:* job "Platform switches (gcc-13)".
- *Enforces:* PLAT-2, PLAT-3.

### Reproducible build {#reproducible}

- *What:* two builds from copies of the sources at different paths give
  byte-identical libraries and programs, for every package.
- *Runs:* jobs "Reproducible (gcc-13, clang-20)".
- *Enforces:* QA-2.

### Formatting {#clang-format}

- *What:* every tracked `*.cpp` and `*.hpp` is formatted as
  `.clang-format` requires (`clang-format --dry-run --Werror`).
- *Runs:* job "Format, spelling and submodules", with clang-format 20.
- *Enforces:* CODE-10, CODE-12, TOOL-6.

### Spelling {#codespell}

- *What:* no finding of codespell with `.codespellrc` (US English).
- *Runs:* job "Format, spelling and submodules".
- *Enforces:* CODE-34, QA-8, TOOL-6.

### Gitlinks {#gitlinks}

- *What:* every gitlink has an entry in `.gitmodules` with a URL, and every
  entry has a gitlink (`.github/scripts/check-gitlinks.sh`).
- *Runs:* job "Format, spelling and submodules".
- *Enforces:* DEP-13.

### Documentation check {#check-docs}

- *What:* the structure of this specification and the rule IDs cited in
  the repository (`.github/scripts/check-docs.py`;
  [Keeping the structure](index.md#keeping-the-structure)).
- *Runs:* job "Format, spelling and submodules".
- *Enforces:* REPO-7.

### Test rationale {#test-rationale}

- *What:* every test opens with a well-formed rationale block
  (`.github/scripts/generate-test-catalog.py --check`).
- *Runs:* job "Test rationale".
- *Enforces:* TEST-7.

### Dependency scan {#dependency-scan}

- *What:* the SBOM of the shipped ports has no known vulnerability in the
  OSV database, apart from the exceptions in `osv-scanner.toml`, each with
  a reason and an expiry date (`.github/scripts/osv-scan.py`).
- *Runs:* job "Dependency vulnerability scan"; deliberately outside the
  required check, so that a new advisory does not block unrelated pull
  requests.
- *Enforces:* QA-9, QA-10.

## Other workflows

### Static analysis with CodeQL {#codeql}

- *What:* CodeQL's queries on the C and C++ code and on the workflows.
- *Runs:* `.github/workflows/codeql.yml`, jobs "Analyze (c-cpp)" and
  "Analyze (actions)", on every pull request that changes more than
  documentation, every push to `main` and weekly.
- *Enforces:* QA-11.

### Site build {#site-build}

- *What:* the documentation site builds with Zensical and with MkDocs, both
  with `--strict` (a link to a missing page or anchor fails), and every
  page of the navigation is present. Before, the job "Build site" builds
  the API references with the preset `docs`, where every Doxygen warning
  is an error, an undocumented element and a function without `\param` or
  `\return` included.
- *Runs:* `.github/workflows/docs.yml`, jobs "Build site" and "Build site
  (MkDocs)", on every pull request and every push to `main`; both are
  required checks.
- *Enforces:* CMK-16, PRE-4, CODE-36, TOOL-7.

### Fuzzing {#fuzzing}

- *What:* every fuzz target runs time-boxed with libFuzzer,
  AddressSanitizer and UndefinedBehaviorSanitizer without a crash.
- *Runs:* `.github/workflows/fuzz.yml`, nightly and on demand.
- *Enforces:* PRE-4, TEST-8, TOOL-6.

### OpenSSF Scorecard {#scorecard}

- *What:* the Scorecard checks of the repository's security practices,
  among them pinned actions, token permissions and branch protection;
  the results go to the Security tab and fail nothing
  ([accepted findings](../guide/repository.md#scorecard)).
- *Runs:* `.github/workflows/scorecard.yml`, on pushes to `main` and
  weekly.
- *Enforces:* REPO-1, REPO-2, REPO-4, REPO-6.

### Release {#release}

- *What:* the release tag, the top-level `project()` and `vcpkg.json`
  state the same version; the source archive is built twice and must be
  identical; the SBOM and the SLSA provenance of exactly the uploaded
  assets are attached to the release.
- *Runs:* `.github/workflows/release.yml`, on a published release and on
  demand.
- *Enforces:* DEP-5, REL-2, REL-4, REL-5, REL-6, REL-7, TOOL-4.

## Outside the workflows

### CMake configure step {#configure}

- *What:* what stops at configure time: an in-source build (the guard in
  every file with `project()`), a generator that does not match an
  existing tree (CMake itself), and, once the repository has a submodule,
  a missing submodule (the check the top-level `CMakeLists.txt` gets with
  the first submodule, which only warns about a submodule at another
  commit than recorded).
- *Runs:* every configure, locally and in CI.
- *Enforces:* CMK-2.

### Dependabot {#dependabot}

- *What:* weekly pull requests for new versions of the vcpkg registry pin
  (root and nested workspaces, grouped), the GitHub Actions and the pip
  requirements.
- *Runs:* `.github/dependabot.yml`.
- *Enforces:* REPO-5.

### Branch protection {#branch-protection}

- *What:* `main` accepts changes only through pull requests whose checks
  "Build", "Build site" and "Build site (MkDocs)" from GitHub Actions
  passed, with all review conversations resolved; no force push, no
  deletion, and no bypass, for administrators either.
- *Runs:* repository settings, applied by
  `.github/scripts/configure-repository.sh`; not re-checked
  automatically.
- *Enforces:* REPO-4.

### Review {#review}

- *What:* rules that no automated check covers; a reviewer checks them.
- *Runs:* every pull request.
- *Enforces:* LAY-2, LAY-3, LAY-4, LAY-5, LAY-14, LAY-15, CMK-1, CMK-2, CMK-3, CMK-4, CMK-5, CMK-6, CMK-7, CMK-8, CMK-9, CMK-10, CMK-11, CMK-12, CMK-13, CMK-14, CMK-15, CMK-17, CMK-18, CMK-19, CMK-20, CMK-21, CMK-22, PRE-1, PRE-5, PRE-7, PRE-8, PRE-9, TEST-1, TEST-4, TEST-5, TEST-6, TEST-8, TEST-9, DEP-5, DEP-6, DEP-7, DEP-8, DEP-9, DEP-10, DEP-11, DEP-12, DEP-13, DEP-14, DEP-15, DEP-16, DEP-17, DEP-18, DEP-19, DEP-20, DEP-21, DEP-22, DEP-23, DEP-24, DEP-25, DEP-26, DEP-27, DEP-28, DEP-29, DEP-30, DEP-31, DEP-32, DEP-33, DEP-34, DEP-35, CODE-1, CODE-2, CODE-3, CODE-4, CODE-5, CODE-6, CODE-7, CODE-9, CODE-11, CODE-14, CODE-15, CODE-16, CODE-17, CODE-18, CODE-19, CODE-20, CODE-21, CODE-22, CODE-23, CODE-24, CODE-25, CODE-26, CODE-27, CODE-28, CODE-29, CODE-30, CODE-31, CODE-32, CODE-33, CODE-34, CODE-35, CODE-37, PLAT-1, PLAT-2, PLAT-3, PLAT-4, PLAT-6, QA-1, QA-3, QA-5, QA-6, QA-10, QA-12, REL-1, REL-3, REL-6, TOOL-1, TOOL-2, TOOL-3, TOOL-4, TOOL-6, REPO-1, REPO-2, REPO-3.
