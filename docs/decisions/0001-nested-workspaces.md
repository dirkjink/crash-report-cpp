# 0001: Nested workspaces

**Status:** implemented (decided and implemented on 2026-12-18). The rules
in force are in the specification: [layout](https://dirkjink.github.io/cmake-canonical/spec/layout/#workspaces)
(LAY-6 to LAY-14), [presets](https://dirkjink.github.io/cmake-canonical/spec/presets/#pre-3) (PRE-2, PRE-3) and
[dependencies](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#manifests) (DEP-1 to DEP-4); the
checks are listed in [enforcement](https://dirkjink.github.io/cmake-canonical/spec/enforcement/#layout). The
[nested workspaces guide](https://dirkjink.github.io/cmake-canonical/guide/nested-workspaces/) explains them,
with the limits of the heuristics, backward compatibility and how to
create a nested workspace. The rules and checks named here (R1 to R8, C1
to C7, V1) are those of the time; the "Former IDs" sections of the
specification translate them. Where this document and the specification
differ, the specification applies. This document keeps the reasons: the
decisions, and the options that were not taken, under "Rejected options".

## Why this document exists

Downstream projects need groups of packages that can later move into a
repository of their own, with their history: a DSL library and its compiler
program, for example. Today such a group cannot be told apart from a program
package at the root. Its third-party dependencies are declared only at the
root. And whether it really stands on its own is a convention that nothing
checks; CMake has no sandbox.

The proposal was a container `workspaces/<name>/` for such groups, rules R1
to R8 and a layout checker. The inventory of the repository (section
"Background") showed that parts of the proposal contradicted documented,
tested conventions of this template: rule V1 of `docs/VCPKG.md` ("one
manifest") and the presets rule of the structure guide ("presets only in
the root"). The work therefore stopped before any change, to settle these
points first. This document records the conflicts, the decisions and the
reasons.

## Decisions

### D1: one manifest per workspace, none per package

- A **workspace** has a manifest: the root, and every nested workspace
  `workspaces/<name>/`. Each has its own `vcpkg.json` and
  `vcpkg-configuration.json`.
- A **package** has no manifest of its own. A package built on its own sets
  `VCPKG_MANIFEST_DIR` to its **enclosing workspace**: the root for
  `libcrash_report`, `workspaces/greet` for `libgreet`.
- **Is a nested workspace's manifest complete?** Its own standalone build
  in CI shows it: `cmake --workflow --preset ci` in `workspaces/<name>/`,
  and each of its packages built on its own against that manifest.
- **The checker compares the root with each nested workspace.** The root
  manifest must contain every port the nested one requests, with every
  feature it requests; the dependencies of features count too. Every
  `overrides` entry of the nested manifest must also be in the root's. The
  registry pin (`default-registry`, `registries`) must be identical. *Why:*
  in a build of the whole repository only the root manifest takes effect.
  If the root lacks a port, the nested workspace builds alone but not in
  the repository. If the pins differ, the two builds resolve different
  versions.
- **Rule V1 of `docs/VCPKG.md` becomes general:** "One manifest per
  workspace; packages have none; a package built on its own uses the
  manifest of its enclosing workspace." Its reason (one version of each
  dependency) is unchanged.
- **Motivation 2** ("an extracted package no longer knows what it needs")
  is answered at the level of the workspace. The extraction unit is the
  nested workspace (R8), not the package. A package that must be able to
  leave on its own goes into a nested workspace of its own.

How this relates to the options of the first version:

- It keeps the standalone mechanism of **option B**
  (`VCPKG_MANIFEST_DIR` points to a workspace). But it has no package
  declarations, which in B would never have taken effect: the workspace
  manifest is the declaration, and its own standalone build exercises it.
- **Option A** (one copy of the registry configuration per package) is
  dropped: no copies.
- **Option C** (an assembled manifest directory) is dropped, and with it
  the generator script it needed. The files of the workspace are complete
  as they are.
- **Options D and E** stay rejected (see below).
- **Proposal R4** is replaced by D1. Check C4 no longer requires a manifest
  per package; it forbids one.

### D2: one policy file, identical in every workspace

- **The build policy moves to `CMakePresets.policy.json`:** the hidden
  building blocks `base`, `vcpkg` and `flags`; the configure presets `dev`,
  `shared`, `ci`, `multi`, `tidy` and `asan` with their build, test and
  workflow presets; and the hidden blocks `docs-policy` and `fuzz-policy`
  with the flags of `docs` and `fuzz`. The file is byte-identical in every
  workspace, and CI checks that (C2). The split is required only once a
  project has `workspaces/` (D9). A project without it may keep its single
  `CMakePresets.json`.
- **`CMakePresets.json` is the workspace's file.** It includes the policy
  file and adds what names packages:
  - the configure presets `docs` and `fuzz`, which inherit `docs-policy`
    and `fuzz-policy` and add the options of the packages the workspace
    builds (`LIBCRASH_REPORT_BUILD_API_DOCS`, `LIBCRASH_REPORT_FUZZING`, …);
  - the build preset `docs` with the API reference targets;
  - the test and workflow presets of `docs` and the build preset of `fuzz`.

  The root builds the nested workspaces too, so its file also names their
  packages' options.
- **"Package options in the own `CMakePresets.json"** means the
  `CMakePresets.json` of the workspace. **Packages get no presets**, and C2
  rejects a presets file anywhere but a workspace root.
- *Why `docs` and `fuzz` live in the workspace file, not in the policy:* a
  preset can refer only to presets of its own file or of a file that file
  includes. A test preset `docs` in the policy file cannot name the
  configure preset `docs` of the including file; CMake stops with "is not
  reachable from the preset's file" (fact 6).

### D3: rule texts, no decision record

V1 in `docs/VCPKG.md` and the preset rule of the structure guide are
rewritten in the scope of D1 and D2. The reasons stand next to the rules, as
everywhere in this repository. There is no separate decision record; the
repository has no ADR convention.

### D4: template adoption removes the example

`adopt-template.py` removes `workspaces/greet/` by default, with every line
that names it: the `add_subdirectory()` in the root, its options in the root
`CMakePresets.json`, its API reference link and its Dependabot directory.
`--keep-nested-example` keeps it. The fixtures of the layout checker stay;
they use neutral names of their own. The adopted project then has no
`workspaces/`, but it keeps the policy file and its include. That is valid
(D9) and ready for a first nested workspace.

### D5: one discovery from the markers

A single CMake script finds workspaces and packages by their marker files.
The CI matrix, the layout checker, `tidy-changed.py`, the test-evidence page,
the SBOM, the coverage filters, the API reference copy and the list of fuzz
targets all use it, so no list of packages has to be maintained by hand.

- **`.github/scripts/layout.cmake`** holds the functions;
  **`discover-layout.cmake`** prints the result as JSON for workflows and
  Python scripts; **`check-layout.cmake`** checks the rules on the same
  result.
- **Files:** `git ls-files --cached --others --exclude-standard`, so what is
  committed or would be, never ignored build output (`build/`, `site/`,
  `vcpkg_installed/`). The scripts therefore need a git checkout.
- **Workspaces:** the root and every directory directly below
  `workspaces/`.
- **Packages:** a directory directly below a workspace that is not special
  and whose `CMakeLists.txt` calls `project()`. Special are `docs/`,
  `third_party/`, `external/`, `build/`, `workspaces/`, `vcpkg-ports/`
  (overlay ports, VCPKG.md rule V6) and every directory whose name starts
  with `.` (`.github/` and other tool settings).
- **Order:** the order of the `add_subdirectory()` calls in the workspace's
  `CMakeLists.txt`, with each nested workspace expanded at the place where
  the root adds it. This is the producer-before-consumer order a build of a
  single package needs.
- **Kind:** a library if the name starts with `lib`, otherwise a program
  (R2: the prefix denotes the kind). **Tests:** whether `tests/CMakeLists.txt`
  exists.

### D6: the rules as adopted

R1, R2, R5, R6, R7 and R8 as proposed. Changes:

- **R1:** the special directories also include `vcpkg-ports/` and hidden
  directories.
- **R3 (markers):** a workspace always has a `CMakeLists.txt` that adds its
  packages with `add_subdirectory()` and defines no targets, and a
  `CMakePresets.json`. For a nested workspace both are required in every
  case. **`CMakePresets.json` is the one unconditional marker that tells a
  workspace from a package**: a package never has one. Two further markers
  are conditional (D9), so they cannot serve as that distinction:
  - `CMakePresets.policy.json`, once `workspaces/` exists;
  - `vcpkg.json` and `vcpkg-configuration.json`, when the root uses vcpkg.

  A package has a `CMakeLists.txt` with `project()` and none of the other
  files. Like the root, a workspace's `CMakeLists.txt` may also have the
  in-source guard, `include(CTest)` and the test switches of its packages.
  "No targets" is what is checked.
- **R4** is replaced by D1.
- **The `vcpkg.json` of a nested workspace** names it the way the root's
  names the repository: `name` is `<name>` with `_` replaced by `-`
  (vcpkg allows only lowercase letters, digits and hyphens, fact 2).

### D7: the checks

| Check | What fails |
| --- | --- |
| C1 | a workspace without one of its markers (the conditional ones as in D9); a file directly in `workspaces/`; a target defined in a workspace's `CMakeLists.txt`; a package or nested workspace its workspace does not add, or adds twice; a nested manifest whose `name` does not follow D6 |
| C2 | `CMakePresets.json` or `CMakePresets.policy.json` outside a workspace root; with `workspaces/`, a policy file that is missing in the root or a nested workspace, or that differs from the root's |
| C3 | a `workspaces/` directory inside a nested workspace |
| C4 | a directory at workspace level that is neither special nor a package; a `vcpkg.json` or `vcpkg-configuration.json` in a package |
| C5 | a nested manifest that requests a port, a feature or an override the root manifest lacks; a registry pin that differs from the root's |
| C6 | `CMAKE_SOURCE_DIR` or `CMAKE_BINARY_DIR`, a `../` path or an `include()` of a file outside the directory, in the CMake files of a workspace or package; `#include "../…"` in a source |
| C7 | a package of a nested workspace that calls `find_package()` with the name of a package outside that workspace; a root that adds one of its own packages before a nested workspace |

C6 and C7 are heuristics. Their limits are listed in the structure guide:
comments are removed line by line (`#` to the end of the line), so a `#`
inside a string or a bracket comment can hide or invent a finding. Paths
assembled from variables are not followed. C7 sees only `find_package()`
names. It does not map them to vcpkg ports, whose names often differ
(`nlohmann_json` against `nlohmann-json`), and a target named without
`find_package()` passes.

**Fixtures:** one checked-in tree per violation, plus valid trees, under
`.github/layout-fixtures/<check>-<case>/`. Hidden directories are not part of
the layout, so the fixtures are not checked as part of the repository. The
valid trees are:

- `valid-nested`, with a nested workspace;
- `valid-flat`, the layout of `main` before this change: one presets file,
  no policy file;
- `valid-no-vcpkg`, a flat project without manifests.

`valid-nested` and the C5 fixtures use real ports and features (`fmt`,
`curl[ssl]`, …), so the superset check compares real requests and not
empty lists.

The runner `check-layout-fixtures.cmake` lists the fixtures by name. It
fails when a fixture directory is not listed, and it expects each violation
tree to fail with exactly its own check, no other.

*Where the fixture tests run:* only in CI, in the job "Layout", not in CTest.
The root workspace defines no targets and no tests of its own, and the
checker belongs to the repository's tooling, not to a package. A package
test would have to reach outside its own directory (R6).

### D8: CI

- **Job "Layout":** runs the checker on the repository, then the fixture
  runner. It reads the sources only, so it runs for every pull request,
  documentation-only ones included, like the formatting check.
- **Job "Standalone against an installation":** builds every package on its
  own, in discovery order, with `VCPKG_MANIFEST_DIR` set to its workspace.
  Each package is built, tested and installed, and then its `tests/` are
  run against the installation. Each workspace installs into a prefix of
  its own. A package of a nested workspace sees only that prefix; a root
  package also sees the nested prefixes, which R5 allows. So the build
  itself enforces R5: a nested package that finds a root package fails
  here.
- **Job "Workspace <name> standalone":** one matrix entry per nested
  workspace, running `cmake --workflow --preset ci` in its directory. The
  matrix comes from the discovery. When there is no nested workspace (after
  the template adoption), the job is skipped, and the summary job "Build"
  accepts that.
- **Job "Reproducible":** compares the library and program files of every
  package found by the discovery, not a fixed list.
- **Dependabot:** the vcpkg entry watches `/` and `/workspaces/*`, grouped
  with `group-by: dependency-name`, so a baseline update changes every pin
  in one pull request. GitHub documents this grouping for several
  directories, but this repository has not tested it with vcpkg; if the
  pull requests come split, C5 fails them, and the pins are moved together
  by hand.
- **Optional `ctest --build-and-test` per nested workspace:** not added. It
  would put a test of the repository into the root workspace and would
  repeat what the job "Workspace <name> standalone" already does.

### D9: backward compatibility

**A project without `workspaces/` stays valid without any change.** The
template's own layout before this change and every project made from it
pass the checker as they are. Two markers are therefore conditional:

- **`CMakePresets.policy.json`** is required only once `workspaces/` exists.
  Then it must be present, byte-identical, in the root and in every nested
  workspace. Without `workspaces/`, a single `CMakePresets.json` is valid,
  and so is the split.
- **`vcpkg.json` and `vcpkg-configuration.json`** are required in a nested
  workspace only when the root has them. VCPKG.md describes how to switch
  vcpkg off, and a project that did so has no manifest. Without a root
  manifest, C5 has nothing to compare and is skipped. A manifest in a
  nested workspace of such a project is a C5 finding: the root would not
  install what it requests.

**Migration.** The structure guide gets a short section "Adding a first
nested workspace to an existing project":

1. Switch every layout-dependent tool to the marker-based discovery first:
   the CI matrix, `tidy-changed.py`, the SBOM, the test-evidence page, the
   coverage filters and the fuzz target list. Copies taken from the template
   before this change assume the root layout. They would treat a nested
   workspace wrongly without any error: its packages would be missing from
   the standalone build, and its libraries would be analyzed as programs.
2. Extract the policy into `CMakePresets.policy.json` and include it from
   `CMakePresets.json`.
3. Move the project-specific options (`<PKG>_BUILD_API_DOCS`,
   `<PKG>_FUZZING`, the API reference targets) into the workspace presets.
4. Create `workspaces/<name>/` with its markers, before any code moves in
   (R8).

**Definition of done, in addition to the original list:** the new checker
passes on the state of `main` before this change (7d7abfe). That state is
checked out into a temporary directory with `git worktree add`, and the
checker runs there. The fixture `valid-flat` keeps this case covered in CI
afterwards.

## Rejected options

| Option | Reason |
| --- | --- |
| A. Registry configuration copied into every package | One more pinned file per package and Dependabot updates for each. The package is not the unit that leaves the repository (D1) |
| B. Package manifests as a declaration only | They would never take effect, so a missing entry goes unnoticed. The workspace manifest takes their place (D1) |
| C. Manifest directory assembled per package build | A generator script and an extra step for every local package build. It is not needed once the workspace is the unit |
| D. `builtin-baseline` in package manifests | Breaks VCPKG.md rule V2: a shallow `VCPKG_ROOT` checkout fails |
| E. Package manifests without a pin | Versions would follow the `VCPKG_ROOT` checkout, and overlay ports would be lost (fact 3) |
| P2. Full presets copy per workspace, compared by a naming rule | The comparison would depend on telling package variables apart by name, a heuristic. P1 compares bytes |
| P3. No presets before extraction | A nested workspace could not build itself with the presets, so its standalone build would not test what it gets after extraction |

## Background

### Inventory before the change

What the repository held on `main` (7d7abfe):

- **Layout.** The root is the workspace. It has two packages: the library
  `libcrash_report` (export `crash_report::crash_report`) and the program `crash_report`. Each has its
  own `project()` and a `tests/` directory with a separate project for the
  functional tests. Special directories are `docs/`, `build/` (transient),
  and `third_party/` and `external/` for submodules. Neither of the last two
  exists yet.
- **Root `CMakeLists.txt`.** It has an in-source guard,
  `project(crash_report-workspace VERSION 0.1.0)`, `include(CTest)`, the test
  switches of both packages as normal variables, and `add_subdirectory()`
  with the producer first. It defines no targets.
- **Packages.** `cmake_minimum_required(VERSION 3.28...4.4)` and an
  in-source guard come before `project()`. `PROJECT_IS_TOP_LEVEL` gates
  `include(CTest)` and the default of `<PKG>_BUILD_TESTS`. A package reaches
  a sibling with `if(NOT TARGET crash_report::crash_report) find_package(libcrash_report …)`.
  There is no shared CMake code.
- **`CMakePresets.json`** (schema 6, root only). It has the hidden building
  blocks `base` (inherits `vcpkg`), `vcpkg` and `flags`, and the visible
  presets `dev`, `shared`, `ci`, `multi`, `tidy`, `asan`, `docs` and `fuzz`.
  `docs` sets `LIBCRASH_REPORT_BUILD_API_DOCS`, and its build preset builds
  `libcrash_report_api_docs`; `fuzz` sets `LIBCRASH_REPORT_FUZZING`.
- **vcpkg.** The root `vcpkg.json` names the workspace and has **no
  dependencies**. `vcpkg-configuration.json` pins a `git` default registry.
  There are no overlay ports.
- **Standalone builds in CI.** They use no presets. Each package is
  configured with the vcpkg toolchain and
  `-DVCPKG_MANIFEST_DIR=<repository root>`, then built, tested and
  installed. Its functional tests then build against the installation. The
  packages were listed by hand. `.github/actions/setup-vcpkg` checks vcpkg
  out at the baseline of the root `vcpkg-configuration.json`.
- **Hard-coded package lists** existed in the build workflow (`standalone`,
  `reproducible`) and the docs workflow (gcovr filters, API reference).
  `tidy-changed.py` took a first path component starting with `lib` as a
  library. The test-evidence page grouped tests by the first path
  component, the fuzz workflow did the same for packages, and the SBOM read
  the root's `add_subdirectory()` calls.
- **Decision records:** none; rules carry their reasons in place.

### Deviations from the assumed model

| Assumed | Found | Effect |
| --- | --- | --- |
| Packages only use `find_package()`; vcpkg through the root manifest | As assumed. VCPKG.md rule V1 also says: "The packages have no manifest of their own" | Proposal R4 contradicted V1. Resolved by D1 |
| CI builds each package alone | With `-DVCPKG_MANIFEST_DIR=<root>`, the root manifest | Kept, generalized to the enclosing workspace (D1) |
| Build policy in the root `CMakePresets.json` | The guide also says presets exist only in the root until a package moves out | Proposal R3 contradicted this. Resolved by D2 |
| The root manifest lists the dependencies | It lists none | Only the fixtures exercise C5 with real ports (D7) |
| Root presets are policy only | `docs` and `fuzz` name `libcrash_report`'s options | Moved to the workspace file (D2) |
| An ADR convention may exist | None | No decision record (D3) |

### Facts checked

With vcpkg 2026-11-30 at the pinned baseline `0e54c56` and CMake 4.5.1 on
Linux; each fact was checked in a scratch directory:

1. A project manifest needs no `name`.
2. `"name": "lib_greet"` fails with "is not a valid package name": only
   lowercase letters, digits and hyphens.
3. vcpkg does not search parent directories for `vcpkg-configuration.json`.
   Without one next to the manifest, it resolved the ports from the ports
   tree of the `VCPKG_ROOT` checkout, not from the git registry.
4. vcpkg has no option that points to a configuration file elsewhere
   (`vcpkg help install`, `vcpkg help environment-variables`).
5. A `CMakePresets.json` that includes a policy file and defines a preset
   inheriting from a hidden preset there configures with both sets of
   variables.
6. A preset in an included file cannot refer to a preset of the including
   file: "Test preset "docs" references configure preset "docs", but "docs"
   is not reachable from the preset's file".
