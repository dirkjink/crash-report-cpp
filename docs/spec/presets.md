# Presets

Rules for the build policy and the presets that carry it. Keywords and the
rule format: [specification](index.md). Reasons:
[structure guide](../guide/structure.md#presets).

### PRE-1: Build policy lives in presets {#pre-1}

Build policy (warning flags, warnings as errors, static or shared
libraries, sanitizers, coverage, compiler launchers) MUST be set in
presets and MUST NOT be set in a `CMakeLists.txt`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Principles](../guide/structure.md#principles)

### PRE-2: Presets only at a workspace root {#pre-2}

`CMakePresets.json` and `CMakePresets.policy.json` MUST exist only in the
root directory of a workspace. Packages have no presets; a package built
on its own is configured on the command line.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Presets](../guide/structure.md#presets)

### PRE-3: One policy file, the same in every workspace {#pre-3}

Once `workspaces/` exists, every workspace MUST have
`CMakePresets.policy.json`, byte-identical to the root's, and its
`CMakePresets.json` MUST include it. The policy file holds the hidden
presets `base`, `vcpkg`, `flags`, `docs-policy` and `fuzz-policy`, and
the presets `dev`, `shared`, `ci`, `multi`, `tidy` and `asan` with their
build, test and workflow presets. `CMakePresets.json` holds only what
names packages: the preset `docs`, inheriting `docs-policy`, and, once a
package of the workspace has a fuzz target, the preset `fuzz`, inheriting
`fuzz-policy`, with their build, test and workflow presets. Without
`workspaces/`, a single `CMakePresets.json` MAY hold everything.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Presets](../guide/structure.md#presets)

### PRE-4: The presets {#pre-4}

Every workspace MUST provide these configure presets, `fuzz` only once a
package has a fuzz target. Each MUST have a build preset of the same name
and, if it runs tests, a test preset of the same name; `multi` has the
build and test presets `multi-debug` and `multi-release` instead, one per
configuration. Every test preset MUST fail when it finds no test
(`"noTestsAction": "error"`): a test that drops out of the build must not
pass unnoticed.

| Preset | Generator | Configuration | Libraries | Tests | Workflow preset |
| --- | --- | --- | --- | --- | --- |
| `dev` | Ninja | Debug | static | unit and functional | – |
| `shared` | Ninja | Debug | shared | functional | – |
| `ci` | Ninja | Release | static | unit and functional | yes |
| `multi` | Ninja Multi-Config | Debug and Release | static | unit and functional | yes |
| `tidy` | Ninja | Debug | static | none (clang-tidy while compiling) | – |
| `asan` | Ninja | Debug | static | unit and functional, with AddressSanitizer and UndefinedBehaviorSanitizer | – |
| `docs` | Ninja | Debug | static | unit and functional, with coverage, a JUnit report and the API reference | yes |
| `fuzz` | Ninja | Debug | static | none (libFuzzer executables, Clang only: enabled only when `CXX` names Clang) | – |

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile);
  [sanitizers](enforcement.md#asan); [clang-tidy](enforcement.md#clang-tidy);
  [site build](enforcement.md#site-build); [fuzzing](enforcement.md#fuzzing)
- *Rationale:* [Presets](../guide/structure.md#presets)

### PRE-5: Where presets build {#pre-5}

The hidden preset `base`, which every configure preset inherits, MUST set
`binaryDir` to `${sourceDir}/build/${presetName}`, `installDir` to
`${sourceDir}/build/${presetName}-install`, the generator,
`CMAKE_EXPORT_COMPILE_COMMANDS` to `ON` and `CMAKE_CXX_EXTENSIONS` to
`OFF`. A preset with another generator MUST have a `binaryDir` of its own.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Presets](../guide/structure.md#presets)

### PRE-6: Warnings are errors in `ci`, `docs` and CI {#pre-6}

The presets `ci` and `docs` MUST treat warnings as errors, and they MUST
do so with `CMAKE_COMPILE_WARNING_AS_ERROR`, not with a compiler flag. The
other presets MUST NOT set it. CI MUST build every other preset it compiles
with warnings as errors too, by setting
`-DCMAKE_COMPILE_WARNING_AS_ERROR=ON` on the command line.

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile)
- *Rationale:* [Presets](../guide/structure.md#presets)

### PRE-7: Personal settings in user presets {#pre-7}

Personal settings (compiler caches, build trees elsewhere, local
toolchains, job pools) MUST go into `CMakeUserPresets.json`, which is
ignored by git and never checked in.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Presets](../guide/structure.md#presets)

### PRE-8: Schema version 6 {#pre-8}

The presets files MUST use schema version 6.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [IDE support](../guide/ides.md#schema-version)

### PRE-9: The vcpkg toolchain and `VCPKG_ROOT` {#pre-9}

The hidden preset `base` MUST inherit the hidden preset `vcpkg`, which
sets the toolchain file `$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake`.
`VCPKG_ROOT` MUST come from the environment: no committed presets file
sets it. A user preset ([PRE-7](#pre-7)) MAY set it for an IDE.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Enabling vcpkg](../guide/vcpkg.md#enabling);
  [`VCPKG_ROOT`](../guide/vcpkg.md#vcpkg-root)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Principle 3 | CMake structure guide, "Principles" | PRE-1 |
| C2 | layout checker | PRE-2, PRE-3 |
| Appendix C | `CONVENTION.md` | PRE-3, PRE-4, PRE-5 |
| V5 | `docs/VCPKG.md` | PRE-9 |
