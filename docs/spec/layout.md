# Layout

Rules for the kinds of directory, packages, workspaces, nested workspaces
and build output. Keywords and the rule format:
[specification](index.md). Reasons:
[structure guide](../guide/structure.md) and
[nested workspaces guide](../guide/nested-workspaces.md).

## Terms

- **Workspace:** the repository root, or a nested workspace. It combines
  packages with `add_subdirectory()` and builds them together.
- **Nested workspace:** a directory directly below `workspaces/` in the
  root: a group of packages that builds inside the repository and on its
  own, and that can later move into a repository of its own.
- **Package:** a directory directly below a workspace whose
  `CMakeLists.txt` calls `project()`. Its name starts with `lib` if it
  holds a library; otherwise it holds a program.
- **Sub-area:** every other directory inside a package, such as
  `libcrash_report/libcrash_report/core/` or `tests/`.
- **Special directory:** a directory directly below a workspace that is
  neither a package nor a nested workspace: `docs/`, `third_party/`,
  `external/`, `build/`, `workspaces/`, `vcpkg-ports/`, and every directory
  whose name starts with `.`.
- **Build policy:** what whoever builds decides: warnings, warnings as
  errors, static or shared libraries, sanitizers, coverage, compiler
  caches.

## Packages

### LAY-1: Every directory at workspace level has a kind {#lay-1}

Every directory directly below a workspace MUST be a package or a special
directory. A symbolic link to a directory is neither and MUST NOT stand
there.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Kinds of directory](../guide/structure.md#kinds-of-directory)

### LAY-2: The package is the unit {#lay-2}

A package MUST hold exactly one library or one program, MUST have its own
`project()`, and MUST configure, build, test and install on its own.

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review) (one library or program)
- *Rationale:* [Principles](../guide/structure.md#principles)

### LAY-3: Sources live in a directory named like the package {#lay-3}

The sources and headers of a package `<pkg>` MUST live side by side in
`<pkg>/<pkg>/` and its subdirectories, not split into `include/` and
`src/`. The files a generator translates into sources of the package, such
as schemas, grammars and files in a language of our own, are sources too
and MUST live there as well ([CMK-19](cmake.md#cmk-19)). The package root
MUST hold only build and project metadata and the package's files that are
no sources: `CMakeLists.txt`, `.clang-format`, `.clang-tidy`, `cmake/`,
`data/`, `docs/`, `fuzz/`, `tests/`, `tools/`, `README` and `LICENSE`
files. `data/` holds the files the package embeds, installs or reads at
run time and that are no source code, such as icons, fonts and
translations; `tools/` holds the scripts and programs its maintainers or
its build run, such as a generator of sources.

- *Enforced by:* [layout checker](enforcement.md#layout) (the entries of
  the package root); [review](enforcement.md#review)
- *Rationale:* [Package layout](../guide/structure.md#package-layout)

### LAY-4: `details/` is installed, `private/` never {#lay-4}

Headers that public headers need but that are no API promise MUST live in
`details/`. Internals that must never be installed MUST live in
`private/`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Package layout](../guide/structure.md#package-layout)

### LAY-5: Packages share no CMake code {#lay-5}

A package's `cmake/` directory MUST hold only files of that package. A
package MUST NOT use CMake code of the workspace or of another package;
cross-cutting concerns go into presets.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Principles](../guide/structure.md#principles)

### LAY-6: Paths stay inside the directory {#lay-6}

The CMake files of a workspace or package MUST NOT use `CMAKE_SOURCE_DIR`
or `CMAKE_BINARY_DIR`, a `..` path, or `include()` a file outside their
directory; the CMake files of a workspace are its `CMakeLists.txt` and the
`*.cmake` files beside it. Where the root of the build tree itself is
meant, `CMAKE_BINARY_DIR` MAY be used, on a line that ends with the
comment `# LAY-6: build tree root`. Sources MUST NOT `#include "../…"`. A
symbolic link in a package MUST NOT point to a directory outside the
package.

- *Enforced by:* [layout checker](enforcement.md#layout) (heuristic);
  [nested workspace standalone](enforcement.md#workspace-standalone)
- *Rationale:* [Paths stay inside the directory](../guide/nested-workspaces.md#paths)

## Workspaces

### LAY-7: `workspaces/` holds nested workspaces only {#lay-7}

A nested workspace MUST be a directory directly below `workspaces/` in
the root, and `workspaces/` MUST hold nothing else, no symbolic link and
no submodule either. A nested workspace
SHOULD carry the name the repository would get after extraction.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [The container](../guide/nested-workspaces.md#container)

### LAY-8: A workspace has its markers {#lay-8}

A workspace MUST have a `CMakeLists.txt` that calls `project()` and a
`CMakePresets.json`. A nested workspace MUST also have `vcpkg.json` and
`vcpkg-configuration.json` when the root has a `vcpkg.json`. A package
MUST NOT have a `CMakePresets.json` ([PRE-2](presets.md#pre-2)) or a
manifest ([DEP-1](dependencies.md#dep-1)).

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Markers](../guide/nested-workspaces.md#markers)

### LAY-9: A workspace defines no targets {#lay-9}

The `CMakeLists.txt` of a workspace MUST NOT define a target. Besides
`project()` and `add_subdirectory()`, it MAY hold the in-source guard,
`include(CTest)` and the test switches of its packages
([TEST-4](testing.md#test-4)).

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [The workspace](../guide/structure.md#workspace)

### LAY-10: A workspace adds each of its directories once {#lay-10}

A workspace MUST add every package and every nested workspace directly
below it exactly once with `add_subdirectory()`.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [The workspace](../guide/structure.md#workspace)

### LAY-11: Producers come before consumers {#lay-11}

A workspace MUST add a package before every package that uses it. The
root MUST add its nested workspaces before its own packages.

- *Enforced by:* [layout checker](enforcement.md#layout) (nested
  workspaces first); [compiler warnings as errors](enforcement.md#compile)
  (a consumer before its producer does not configure)
- *Rationale:* [The workspace](../guide/structure.md#workspace)

### LAY-12: One level of nesting {#lay-12}

A nested workspace MUST NOT contain `workspaces/`.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [One level](../guide/nested-workspaces.md#one-level)

### LAY-13: A nested workspace depends only on itself {#lay-13}

A package in a nested workspace MUST use only packages of the same nested
workspace and ports of that workspace's `vcpkg.json`. Packages outside MAY
use its packages, through their export names.

- *Enforced by:* [standalone build](enforcement.md#standalone) (a prefix
  per workspace); [nested workspace standalone](enforcement.md#workspace-standalone);
  [layout checker](enforcement.md#layout) (heuristic)
- *Rationale:* [Dependency direction](../guide/nested-workspaces.md#dependency-direction)

### LAY-14: A nested workspace exists before its code {#lay-14}

A nested workspace MUST be created before code moves into it, so that its
history can be extracted.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Extraction](../guide/nested-workspaces.md#extraction)

## Build output

### LAY-15: Everything a build creates goes below `build/` {#lay-15}

Build trees, installation staging and every other file a build creates
MUST go below `build/` of the workspace that is built, never into a
package directory. A single package built on its own SHOULD go to
`build/<package>/`. The documentation site is the exception: it is built
into `site/` from pages generated into `docs/tests/` and `docs/project/`.
None of these directories is checked in.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Transient directories](../guide/structure.md#transient-directories)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| R1 | CMake structure guide, "Nested workspaces" | Terms; LAY-1 |
| R2 | CMake structure guide, "Nested workspaces" | LAY-7 |
| R3 | CMake structure guide, "Nested workspaces" | LAY-8, LAY-9; [PRE-3](presets.md#pre-3) |
| R4 | CMake structure guide, "Nested workspaces" | [DEP-1 to DEP-4](dependencies.md#dep-1) |
| R5 | CMake structure guide, "Nested workspaces" | LAY-11, LAY-13 |
| R6 | CMake structure guide, "Nested workspaces" | LAY-6 |
| R7 | CMake structure guide, "Nested workspaces" | LAY-12 |
| R8 | CMake structure guide, "Nested workspaces" | LAY-14 |
| C1 | layout checker | LAY-7, LAY-8, LAY-9, LAY-10; [DEP-4](dependencies.md#dep-4) |
| C2 | layout checker | [PRE-2](presets.md#pre-2), [PRE-3](presets.md#pre-3) |
| C3 | layout checker | LAY-12 |
| C4 | layout checker | LAY-1; [DEP-1](dependencies.md#dep-1) |
| C5 | layout checker | [DEP-2](dependencies.md#dep-2), [DEP-3](dependencies.md#dep-3) |
| C6 | layout checker | LAY-6 |
| C7 | layout checker | LAY-11, LAY-13 |
| Principle 1 | CMake structure guide, "Principles" | LAY-2, LAY-5 |
