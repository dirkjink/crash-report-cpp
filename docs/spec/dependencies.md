# Dependencies

Rules for the dependencies of packages. Keywords and the rule format:
[specification](index.md).

Every statement of a rule here was tested where its rationale says so;
the reasons, the tests and the procedures are in the guides on
[dependencies](../guide/dependencies.md), [git submodules](../guide/submodules.md),
[vcpkg](../guide/vcpkg.md) and [overlay ports](../guide/overlay-ports.md).

## Manifests

### DEP-1: One manifest per workspace, none per package {#dep-1}

Every workspace that uses vcpkg MUST declare the ports of its packages in
its own `vcpkg.json`, test-only ports in a feature. A package MUST NOT
have a `vcpkg.json` or `vcpkg-configuration.json`; built on its own, it
MUST use the manifest of its enclosing workspace (`VCPKG_MANIFEST_DIR`).

- *Enforced by:* [layout checker](enforcement.md#layout);
  [standalone build](enforcement.md#standalone);
  [nested workspace standalone](enforcement.md#workspace-standalone)
- *Rationale:* [Manifests](../guide/nested-workspaces.md#manifests)

### DEP-2: The root manifest covers every nested one {#dep-2}

The root `vcpkg.json` MUST request every port, every feature (the
dependencies of features included) and every override that the manifest
of a nested workspace requests, the default features of a port included
unless the nested manifest turns them off (`"default-features": false`),
and with no narrower `platform` expression than the nested request. A nested workspace MUST NOT have a
manifest when the root has none.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Manifests](../guide/nested-workspaces.md#manifests)

### DEP-3: One registry pin {#dep-3}

The `default-registry` and `registries` of every workspace's
`vcpkg-configuration.json` MUST be identical to the root's.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Manifests](../guide/nested-workspaces.md#manifests)

### DEP-4: A nested manifest names its workspace {#dep-4}

The `name` in the `vcpkg.json` of a nested workspace `workspaces/<name>/`
MUST be `<name>` with `_` replaced by `-`.

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Manifests](../guide/nested-workspaces.md#manifests)

### DEP-5: The root manifest names the workspace {#dep-5}

The root `vcpkg.json` MUST set `name`, `version-semver`, `description`,
`homepage` and `license`. `version-semver` MUST equal the version of the
top-level `project()` ([CMK-3](cmake.md#cmk-3)), which is the release
version.

- *Enforced by:* [release](enforcement.md#release);
  [review](enforcement.md#review)
- *Rationale:* [The root manifest](../guide/vcpkg.md#manifest)

### DEP-6: The registry is pinned in `vcpkg-configuration.json` {#dep-6}

The vcpkg registry MUST be pinned by the `baseline` of the
`default-registry` in `vcpkg-configuration.json`; `vcpkg.json` MUST NOT
set `builtin-baseline`. A baseline update MUST be a commit of its own. A
single port MAY differ from the baseline through `overrides` in
`vcpkg.json`, and only where it has to.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [The registry pin](../guide/vcpkg.md#baseline)

## Using a dependency

### DEP-7: Packages know only export names {#dep-7}

A package MUST refer to an external dependency only through its export
name (`<ns>::<name>`), found with
`if(NOT TARGET <ns>::<name>) find_package(...) endif()`. A package MUST
NOT contain code that depends on where the dependency comes from: no
vcpkg-specific CMake code, no path into `third_party/` or `external/`, no
FetchContent.

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review)
- *Rationale:* [Export names](../guide/dependencies.md#export-names)

### DEP-8: Prebuilt first {#dep-8}

A dependency SHOULD come prebuilt through `find_package`, from installed
packages or from vcpkg. A dependency built from source SHOULD be a git
submodule; FetchContent MAY be used only where neither fits.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Choosing a source](../guide/dependencies.md#sources)

### DEP-9: Source dependencies stay outside the build policy {#dep-9}

A dependency built from source in the workspace MUST be added as `SYSTEM`
(`add_subdirectory(... SYSTEM)`, `FetchContent_Declare(... SYSTEM)`)
inside a `block()` that sets `CMAKE_COMPILE_WARNING_AS_ERROR` to `OFF`,
sets `CMAKE_CXX_CLANG_TIDY` to an empty string and appends `-w` to
`CMAKE_CXX_FLAGS`. It MUST NOT clear `CMAKE_CXX_FLAGS`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Source builds and the build policy](../guide/dependencies.md#source-builds)

### DEP-10: FetchContent is pinned and stays in its build tree {#dep-10}

A FetchContent dependency MUST be pinned: by a commit SHA as `GIT_TAG`, or
by a URL with `URL_HASH`. `FETCHCONTENT_BASE_DIR` MUST NOT be set; every
build tree keeps its own `_deps/`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [FetchContent](../guide/dependencies.md#fetchcontent)

### DEP-11: An exported library links only installable dependencies {#dep-11}

An exported library MUST link only dependencies that have install rules of
their own: `install(EXPORT)` and a version file. A dependency without them
MAY be used by programs and tests only.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Dependencies of exported libraries](../guide/dependencies.md#install-rules)

### DEP-12: No copied third-party code {#dep-12}

Code of another project SHOULD NOT be copied into the repository; it comes
from vcpkg, a git submodule or FetchContent.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Vendoring](../guide/dependencies.md#vendoring)

## Git submodules

### DEP-13: One directory per dependency, added as a submodule {#dep-13}

A dependency built from a git repository MUST be a submodule in the
workspace root: `third_party/<name>` for code of another project,
`external/<name>` for a repository of our own organization that the
workspace uses at a released version. It MUST be added with
`git submodule add`; every gitlink MUST have an entry with a URL in
`.gitmodules`, and every entry a gitlink.

- *Enforced by:* [gitlinks](enforcement.md#gitlinks);
  [layout checker](enforcement.md#layout) (where a gitlink is);
  [review](enforcement.md#review)
- *Rationale:* [One directory per dependency](../guide/submodules.md#directories)

### DEP-14: A repository developed together is no submodule {#dep-14}

A repository that is regularly changed together with this one MUST NOT be
a submodule. It SHOULD become a package of the workspace, or make releases
and be used from `external/`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Own repositories](../guide/submodules.md#external)

### DEP-15: Pin the commit of a release tag {#dep-15}

A submodule MUST be pinned to the commit of a release tag. `.gitmodules`
MUST NOT have a `branch` key. An update MUST be a commit of its own.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Pinning](../guide/submodules.md#pin)

### DEP-16: Submodule URLs {#dep-16}

The URL of a submodule MUST be relative (`../<name>.git`) when the
dependency lives on the same server as this repository, and an absolute
HTTPS URL otherwise.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [URLs](../guide/submodules.md#url)

### DEP-17: Shallow submodules {#dep-17}

Every entry in `.gitmodules` MUST set `shallow = true`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Shallow clones](../guide/submodules.md#shallow)

### DEP-18: CI checks out the submodules {#dep-18}

Once the repository has a submodule, every `actions/checkout` step that
configures or archives the workspace MUST set `submodules: recursive`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Cloning and switching](../guide/submodules.md#clone)

### DEP-19: No changes inside a submodule {#dep-19}

Code inside a submodule MUST NOT be changed in this repository; a fix goes
upstream or into a fork that the URL then points to. `.gitmodules` MUST
NOT set `ignore`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [No changes inside](../guide/submodules.md#no-changes)

### DEP-20: Only the workspace root adds a submodule {#dep-20}

Only the top-level `CMakeLists.txt` of a workspace MAY add a submodule,
before the packages. It MUST:

1. warn once when a submodule is not at the recorded commit
   (`git submodule status --recursive`, a line starting with `+` or `U`),
   and change nothing;
2. stop with an error when a submodule is missing, telling a checkout
   without submodules from a source archive by the presence of `.git`;
3. add each submodule with `add_subdirectory(... EXCLUDE_FROM_ALL SYSTEM)`
   inside the `block()` of [DEP-9](#dep-9);
4. define the export name as an alias when the dependency defines none.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Adding a submodule to the build](../guide/submodules.md#root)

### DEP-21: Install a submodule dependency separately {#dep-21}

An installation that contains an exported library MUST also contain every
submodule dependency that the library links, installed separately into the
same prefix (`cmake --install <build tree>/third_party/<name>`).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Installing](../guide/submodules.md#install)

### DEP-22: Submodule code is not checked against our conventions {#dep-22}

Compiler warnings, clang-tidy, codespell, the formatting check and the
test rationale check MUST skip `third_party/` and `external/`. Sanitizers
MUST still instrument the code there.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [The workspace's tools](../guide/submodules.md#tools)

### DEP-23: The register lists every submodule {#dep-23}

The [register](#register) MUST list every submodule, and every submodule
of a submodule, with path, version, full commit SHA, license, upstream URL
and the packages that link it. It MUST be updated in the same commit that
adds, updates or removes a submodule.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [The register](../guide/submodules.md#register)

## vcpkg

### DEP-24: Own and internal libraries are overlay ports {#dep-24}

A library of our own or an internal one that comes through vcpkg MUST be
an overlay port in `vcpkg-ports/<name>/`, listed in
`vcpkg-configuration.json` as `"overlay-ports": ["./vcpkg-ports"]`. The
`vcpkg.json` of every overlay port MUST set `license`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Own libraries](../guide/vcpkg.md#own-libraries)

### DEP-25: CI keeps vcpkg's caches {#dep-25}

CI MUST keep vcpkg's binary cache and its registry cache between runs.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Caches](../guide/vcpkg.md#caches)

## Overlay ports

### DEP-26: A port changes only through an overlay port {#dep-26}

A port of the registry MUST be changed only through an overlay port, never
in the vcpkg checkout in `VCPKG_ROOT`. An overlay port MUST NOT be used
where `overrides`, a baseline update, an overlay triplet or the port's
features suffice.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [When an overlay port is the right tool](../guide/overlay-ports.md#when)

### DEP-27: An overlay port starts as a copy {#dep-27}

An overlay port of a registry port MUST start as an unchanged copy of the
registry's port at the configured baseline, with every file of that port,
in a commit of its own. Its `version` MUST stay the upstream version, its
`port-version` MUST be higher than the registry's, and its `description`
MUST say that the port is patched and why.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Anatomy of an overlay port](../guide/overlay-ports.md#anatomy);
  [Creating an overlay port](../guide/overlay-ports.md#creating)

### DEP-28: One problem per patch {#dep-28}

Each patch of an overlay port MUST fix one problem, MUST be a unified diff
relative to the source root as `git diff` writes it, and MUST be listed in
`PATCHES` after the registry's patches, with a comment naming the problem
and the upstream report. `SKIP_PATCH_CHECK` MUST NOT be used.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [How a patch is applied](../guide/overlay-ports.md#patches)

### DEP-29: A regression test per patch {#dep-29}

Every patch MUST have a regression test in the project that fails with the
registry's port and passes with the overlay port.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Creating an overlay port](../guide/overlay-ports.md#creating)

### DEP-30: Overlay ports are documented {#dep-30}

`vcpkg-ports/README.md` MUST list every overlay port with its version and
port version, its reason, its number of patches and, where the project
keeps one, its decision record. For each patch, that file or the port's
own `README.md` MUST state the problem with a minimal reproducer, the
cause, the fix and what it deliberately leaves unchanged, how it was
found, its regression test and its upstream status. The portfile MUST
begin with a comment naming its base and its exit condition. Each changed
hunk SHOULD carry a marker comment naming the project.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Documenting an overlay port](../guide/overlay-ports.md#documenting)

### DEP-31: Every patched bug is reported upstream {#dep-31}

The bug that a patch fixes MUST be reported upstream, with the reproducer
and the patch. The documentation of [DEP-30](#dep-30) MUST link the report,
and its status MUST be checked on every baseline update.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Maintenance](../guide/overlay-ports.md#maintenance)

### DEP-32: A vulnerability fixed by a patch is a scan exception {#dep-32}

A vulnerability that a patch fixes MUST be recorded in `osv-scanner.toml`
with the patch as its reason and an expiry date, and the entry MUST be
removed together with the patch.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [What an overlay changes around the build](../guide/overlay-ports.md#around-the-build)

### DEP-33: Overlay ports are code for CI {#dep-33}

In a workspace with overlay ports, the change classification of the Build
workflow MUST count every file under `vcpkg-ports/`, Markdown included, as
code.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [What an overlay changes around the build](../guide/overlay-ports.md#around-the-build)

### DEP-34: Overlay ports follow the baseline {#dep-34}

When the baseline is updated, every overlay port MUST be compared with the
registry's port at the new baseline, and the registry's changes MUST be
carried over. A patch MUST be dropped when upstream has fixed the problem
and rebased onto the new version otherwise. Every preset and every
regression test of [DEP-29](#dep-29) MUST pass.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Maintenance](../guide/overlay-ports.md#maintenance)

### DEP-35: An overlay port goes when its patches go {#dep-35}

An overlay port MUST be deleted, with its documentation, once an upstream
release in the baseline makes all its patches unnecessary. A single patch
that became unnecessary before that MUST be dropped on its own, with
`port-version` raised.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Maintenance](../guide/overlay-ports.md#maintenance)

## Register {#register}

The submodules of this repository ([DEP-23](#dep-23)).

| Path | Version | Commit | License | Upstream | Linked by |
| --- | --- | --- | --- | --- | --- |
| – | – | – | – | – | – |

<!--
Example row:
| third_party/warny | v1.2.0 | 88616f50df94fe4b963466d1e4c89cf0d37a9b3e | MIT | https://git.example.org/libs/warny.git | libcrash_report (PRIVATE) |
-->

*Commit* is the full SHA that `git submodule status` shows. *Linked by*
names the packages that link the dependency; for an exported library among
them, [DEP-11](#dep-11) and [DEP-21](#dep-21) apply. For `external/<name>`,
*License* is the license of our own repository.

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| R4 | CMake structure guide, "Nested workspaces" | DEP-1, DEP-2, DEP-3, DEP-4 |
| V1 | `docs/VCPKG.md` | DEP-1, DEP-2, DEP-3, DEP-5 |
| V2 | `docs/VCPKG.md` | DEP-6 |
| V3 | `docs/VCPKG.md` | DEP-7 |
| V4 | `docs/VCPKG.md` | CMK-15 |
| V5 | `docs/VCPKG.md` | PRE-9 |
| V6 | `docs/VCPKG.md` | DEP-24 |
| V7 | `docs/VCPKG.md` | DEP-25 |
| Submodule rule 1 | `docs/THIRD_PARTY.md` | DEP-13 |
| Submodule rule 2 | `docs/THIRD_PARTY.md` | DEP-15 |
| Submodule rule 3 | `docs/THIRD_PARTY.md` | DEP-16 |
| Submodule rule 4 | `docs/THIRD_PARTY.md` | DEP-17 |
| Submodule rule 5 | `docs/THIRD_PARTY.md` | DEP-18 (CI); cloning is in the guide |
| Submodule rule 6 | `docs/THIRD_PARTY.md` | DEP-19 |
| Submodule rule 7 | `docs/THIRD_PARTY.md` | DEP-9, DEP-20 |
| Submodule rule 8 | `docs/THIRD_PARTY.md` | DEP-7 |
| Submodule rule 9 | `docs/THIRD_PARTY.md` | DEP-11 |
| Submodule rule 10 | `docs/THIRD_PARTY.md` | DEP-21 |
| Inventory | `docs/THIRD_PARTY.md` | DEP-23, [Register](#register) |
| Review checklist | vcpkg overlay ports guide | DEP-26 to DEP-32 |
| C4 (manifest in a package) | layout checker | DEP-1 |
| C5 | layout checker | DEP-2, DEP-3 |
| C1 (manifest name) | layout checker | DEP-4 |
