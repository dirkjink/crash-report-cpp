# vcpkg

The workspace takes third-party libraries from
[vcpkg](https://learn.microsoft.com/vcpkg/) in manifest mode. vcpkg is
enabled: the `base` preset inherits the `vcpkg` preset, so every preset
gets the vcpkg toolchain, and `VCPKG_ROOT` must be set wherever the
workspace is configured. The manifest `vcpkg.json` names the workspace and
lists no dependency yet. The rules are
[DEP-1 to DEP-6](../spec/dependencies.md#manifests),
[DEP-24 and DEP-25](../spec/dependencies.md#vcpkg) and
[PRE-9](../spec/presets.md#pre-9); when to use vcpkg rather than installed
packages or git submodules is in the
[dependencies guide](dependencies.md#sources). The SBOM built from
vcpkg's data and the vulnerability scan of the ports are
[below](#sbom).

**Tests.** Every statement marked *(tested)* was verified on a copy of
this workspace with vcpkg 2026-11-30 and fmt 12.0.0 as the dependency
([toolset](../spec/toolset.md#build-tools)), in two variants: switched off
without `VCPKG_ROOT`, and switched on as described here. In both, every
preset, the build of a single package and the functional tests against
the installation passed. The proxy of the test environment blocked release
archives from GitHub, so fmt came through an overlay port that fetches
with git; the route through the public registry itself is not tested here.

## Setup on a new machine {#setup}

```sh
git clone --filter=blob:none https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT=~/vcpkg PATH=~/vcpkg:$PATH
```

Keep `~/vcpkg` at the tool version of
[toolset](../spec/toolset.md#build-tools):
`git -C ~/vcpkg pull && ~/vcpkg/bootstrap-vcpkg.sh -disableMetrics`. The
registry baseline does not depend on this checkout ([The registry
pin](#baseline)).

`-disableMetrics` turns off vcpkg's telemetry, which is on by default; in
CI, the environment variable `VCPKG_DISABLE_METRICS` does the same
([vcpkg privacy](https://learn.microsoft.com/vcpkg/about/privacy)).

## How it is enabled {#enabling}

`vcpkg new --application` in the workspace root wrote an empty
`vcpkg.json` and a `vcpkg-configuration.json` that pins the vcpkg registry
to a commit. The `base` preset in the policy file
`CMakePresets.policy.json`, which every workspace's `CMakePresets.json`
includes, inherits the hidden preset `vcpkg`
([PRE-9](../spec/presets.md#pre-9)):

```json
{
  "name": "vcpkg",
  "hidden": true,
  "description": "vcpkg toolchain in manifest mode, inherited by base. Needs VCPKG_ROOT; see docs/guide/vcpkg.md.",
  "toolchainFile": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
},
{
  "name": "base",
  "hidden": true,
  "inherits": ["vcpkg"],
  ...
}
```

Through `base`, every preset gets the toolchain without a second list of
presets. In manifest mode, the toolchain runs `vcpkg install` at configure
time, so `cmake --workflow --preset ci` stays the only command. A project
that removes the inheritance again configures without `VCPKG_ROOT`, as
before *(tested)*.

**Switching it off.** Remove that inheritance (in the policy file of every
workspace) and the two files, in the root and in every nested workspace;
the `setup-vcpkg` and `save-vcpkg` steps of every workflow that configures
(`build.yml`, `codeql.yml`, `docs.yml`, `fuzz.yml`, `release.yml` in
`.github/workflows/`); the SBOM and scan steps of `build.yml` and
`release.yml` ([SBOM](#sbom), [scan](#scan)); and the `vcpkg` entry of
`.github/dependabot.yml`.

## The root manifest {#manifest}

One manifest per workspace ([DEP-1](../spec/dependencies.md#dep-1)): each
workspace then uses one version of each dependency, as with submodules
([DEP-13](../spec/dependencies.md#dep-13)). A package built on its own
uses the manifest of its **enclosing workspace** through
`-DVCPKG_MANIFEST_DIR=<root or workspaces/<name>>`; without it,
`find_package` does not find the dependency *(tested)*. In a build of the
whole repository only the root manifest takes effect, its `overrides`
included ([nested workspaces guide](nested-workspaces.md#manifests)).
Whether a nested manifest is complete shows its own standalone build in
CI.

Besides the dependencies, the root manifest names the workspace
([DEP-5](../spec/dependencies.md#dep-5)): `name`, `version-semver`,
`description`, `homepage` and `license`. `version-semver` is the release
version; the release workflow stops when it differs from the tag or the
top-level `project()` ([REL-2](../spec/release.md#rel-2)).

## The registry pin {#baseline}

[DEP-6](../spec/dependencies.md#dep-6): with a `git` default registry,
vcpkg fetches the registry itself, so any vcpkg checkout works, also a
shallow one *(tested)*. `builtin-baseline` instead reads the history of
the checkout in `VCPKG_ROOT`; a shallow checkout then fails with "failed
to `git show` versions/baseline.json" *(tested)*. Update the baseline with
`vcpkg x-update-baseline` (recipe below); Dependabot proposes the updates.

## Packages and vcpkg {#packages}

Packages know only `find_package` and export names
([DEP-7](../spec/dependencies.md#dep-7)): vcpkg stays a workspace decision
in the presets and the manifest, and the same package builds against
distribution packages or an installation. Enabling vcpkg changed no
package file *(tested)*. Dependencies arrive as imported targets with
system include directories, so the `block()` and `SYSTEM` of
[DEP-9](../spec/dependencies.md#dep-9) are not needed: `ci` with `-Werror`
(and `-std=c++20`), `tidy`, `asan`, `shared` and `multi` pass *(tested)*.

An exported library that links a vcpkg dependency calls `find_dependency`
in its package config ([CMK-15](../spec/cmake.md#cmk-15)). Consumers of
the installation need the dependency themselves: from their own vcpkg, or
through `CMAKE_PREFIX_PATH` *(tested)*.

## `VCPKG_ROOT` {#vcpkg-root}

`VCPKG_ROOT` comes from the environment
([PRE-9](../spec/presets.md#pre-9)): shell and CI export it; an IDE that
does not inherit the shell environment gets it from a user preset (recipe
below) *(tested)*. The path differs per machine. Without it, configuring
stops with "Could not find toolchain file:
/scripts/buildsystems/vcpkg.cmake" *(tested)*.

## Own libraries {#own-libraries}

Own or internal libraries are overlay ports in `vcpkg-ports/<name>/`
([DEP-24](../spec/dependencies.md#dep-24)): an overlay port takes
precedence over the registry and can fetch with `vcpkg_from_git`
*(tested)*. Without `license`, the generated SPDX file says `NOASSERTION`
*(tested)*. How to write, patch, document and retire an overlay port: the
[overlay ports guide](overlay-ports.md). Once several repositories need
the same port, a custom registry fits better.

## Caches {#caches}

CI keeps vcpkg's binary cache (`VCPKG_BINARY_SOURCES`, recipe below) and
its registry cache between runs ([DEP-25](../spec/dependencies.md#dep-25)),
both in `.github/actions/setup-vcpkg` and `save-vcpkg`. A cached build
restores each dependency instead of building it *(tested)*; the first
registry fetch took 19 s and 142 MB in the test.

The registry cache holds the clone of the git registry and the port trees
vcpkg extracted from it; locally it is `~/.cache/vcpkg/registries`, in CI
the directory that `X_VCPKG_REGISTRIES_CACHE` names, outside the checkout.
It does not depend on the compiler, so the jobs share one per baseline
and manifest. With fmt as the only dependency and the binary cache warm,
configuring took 8.9 s with an empty registry cache and 2.8 s with a
filled one, which held 144 MB *(tested)*. A workspace without
dependencies fetches no registry and saves no registry cache.

## What changes in the workspace {#what-changes}

- **Transient files** stay below `build/`: each preset installs its
  dependencies into `build/<preset>/vcpkg_installed/` *(tested)*. vcpkg's
  own work directories live in `VCPKG_ROOT`, its caches in
  `~/.cache/vcpkg/`. `/vcpkg_installed/` is ignored in case someone runs
  `vcpkg install` by hand in the workspace root, which creates it there
  *(tested)*.
- **Presets reuse binaries:** the first `ci` workflow, which built fmt,
  took 12 s; configuring each further preset, restore from the binary
  cache included, took 4 to 4.5 s *(tested)*. FetchContent builds a
  dependency again in every preset.
- **Multi-config** links the debug library in Debug and the release
  library in Release (`libfmtd.a`, `libfmt.a`) *(tested)*.
- **Sanitizers** do not reach the dependencies: vcpkg builds them with its
  triplet's flags, not with the `asan` preset. The fmt library in the
  `asan` tree contained no ASan symbols, `libcrash_report` 53 *(tested)*. A
  custom triplet with `-fsanitize` would change that (not tested).
- **Inventory:** direct dependencies are in `vcpkg.json`, their versions
  follow from the baseline. vcpkg writes an SPDX file and the copyright
  for every installed port, transitive ones included:
  `build/<preset>/vcpkg_installed/<triplet>/share/<port>/vcpkg.spdx.json`
  *(tested)*.

## The SBOM {#sbom}

`.github/scripts/vcpkg-sbom.py` folds vcpkg's SPDX files into one SPDX 2.3
document ([REL-6](../spec/release.md#rel-6)): the workspace (version from
the top-level `CMakeLists.txt`) contains its packages (each with the
version of its `project()` call) and depends on every vcpkg port. vcpkg's
helper ports (`vcpkg-cmake` ...) and host-only build tools are left out,
and so are test-only features: install the manifest without them. The
SBOM is deterministic: the same commit gives the same bytes *(tested)*.
The Build workflow builds it on every pull request that changes more than
documentation, on `main` and weekly, for the [vulnerability scan](#scan), and the release attaches it to every
release ([releasing guide](releasing.md)).

```sh
vcpkg install --triplet x64-linux --x-install-root=build/sbom/vcpkg_installed
python3 .github/scripts/vcpkg-sbom.py build/sbom/vcpkg_installed/x64-linux build/sbom/crash-report-cpp.spdx.json
python3 .github/scripts/osv-scan.py build/sbom/crash-report-cpp.spdx.json
```

## Vulnerability scan {#scan}

`.github/scripts/osv-scan.py` queries the [OSV](https://osv.dev/)
database for the upstream source of every port in the SBOM (its git
repository and tag or commit, as vcpkg records it) and fails on a known
advisory *(tested with zlib)*. The Build workflow runs it on every pull
request that changes more than documentation, on `main` and weekly ([QA-9](../spec/quality.md#qa-9)), in the
job "Dependency vulnerability scan". The job is outside the required
check: a newly published advisory must be visible at once, but must not
block unrelated pull requests.

An exception in `osv-scanner.toml` ([QA-10](../spec/quality.md#qa-10))
carries its reason and an expiry date, so that the advisory is assessed
again; an expired exception no longer applies, and the scan fails again.
The format is in the comment at the top of the file. An overlay port that
fixes a vulnerability with a patch is such a case
([DEP-32](../spec/dependencies.md#dep-32)).

## Recipes {#recipes}

**Add a dependency:**

```sh
vcpkg add port fmt
```

Then, in the package that uses it, the form of
[DEP-7](../spec/dependencies.md#dep-7), so that the package also builds
when the workspace provides `fmt::fmt` another way:

```cmake
if(NOT TARGET fmt::fmt)
  find_package(fmt CONFIG REQUIRED)
endif()
target_link_libraries(libcrash_report PRIVATE fmt::fmt)
```

and in `libcrash_report-config.cmake.in`: `find_dependency(fmt)`
([CMK-15](../spec/cmake.md#cmk-15)).

**Update the baseline:**

```sh
vcpkg x-update-baseline
cp vcpkg-configuration.json workspaces/greet/   # every nested workspace pins the same
git add vcpkg-configuration.json workspaces/*/vcpkg-configuration.json
git commit -m "build: update vcpkg baseline"
```

**Build a package on its own, then its functional tests against the
installation:**

```sh
TC=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
cmake -S libcrash_report -B build/libcrash_report -G Ninja --toolchain $TC -DVCPKG_MANIFEST_DIR=$PWD
cmake --build build/libcrash_report && cmake --install build/libcrash_report --prefix /opt/crash_report
cmake -S libcrash_report/tests -B build/libcrash_report-tests -G Ninja --toolchain $TC \
      -DVCPKG_MANIFEST_DIR=$PWD -DCMAKE_PREFIX_PATH=/opt/crash_report
cmake --build build/libcrash_report-tests && ctest --test-dir build/libcrash_report-tests
```

A package of a nested workspace takes that workspace's manifest:
`-DVCPKG_MANIFEST_DIR=$PWD/workspaces/greet`. Every package at once, in
build order, as CI does it: `.github/scripts/standalone-build.sh <prefix
root> [static|shared]`.

**Build a nested workspace on its own**, with its own presets and
manifest:

```sh
cd workspaces/greet && cmake --workflow --preset ci
```

**Add a dependency to a nested workspace:** `vcpkg add port <port>` in
`workspaces/<name>/` and in the root, so that the root manifest stays a
superset ([DEP-2](../spec/dependencies.md#dep-2)).

**CI** (keep the cache directory between runs):

```sh
export VCPKG_BINARY_SOURCES="clear;files,$HOME/.cache/vcpkg-ci,readwrite"
cmake --workflow --preset ci
```

In this repository, `.github/actions/setup-vcpkg` does this: it checks out
vcpkg at the registry baseline of `vcpkg-configuration.json`, so CI uses
the tool version that baseline pins, and restores the binary cache;
`.github/actions/save-vcpkg` saves it. The cache key names the baseline,
and the restore never falls back to the cache of another baseline: a new
baseline changes the ABI of nearly every port, so its archives would be
carried along and saved again in every run without being used. A new
baseline therefore builds its ports once; a changed manifest keeps the
cache of its baseline.

**`VCPKG_ROOT` for an IDE** (`CMakeUserPresets.json`, not committed):

```json
{
  "version": 6,
  "configurePresets": [
    { "name": "dev-local", "inherits": "dev",
      "environment": { "VCPKG_ROOT": "/home/me/vcpkg" } }
  ]
}
```

## Why not Conan {#conan}

Tested with Conan 2.32 and a locally created package, because ConanCenter
was not reachable from the test environment. Conan works with this
workspace, but against three of its conventions:

- The auto-detected profile sets `compiler.cppstd=gnu17`; Conan's
  toolchain then sets `CMAKE_CXX_EXTENSIONS ON` as a normal variable and
  overrides the presets: the build uses `-std=gnu++20`. Fix:
  `compiler.cppstd=20` in the profile.
- Conan installs one build type per call. With only Release installed, the
  Debug presets do not find the dependency's headers. Fix: install both.
- Conan writes `CMakeUserPresets.json` into the workspace root and
  includes its generated presets from `build/`. After `rm -rf build`,
  every preset fails ("Could not read presets"). Fix:
  `-c tools.cmake.cmaketoolchain:user_presets=` (experimental).

With all three fixes the presets pass, but `conan install` stays a step
before every configure. vcpkg runs inside the configure step.

## References {#references}

- [vcpkg: CMake integration](https://learn.microsoft.com/vcpkg/users/buildsystems/cmake-integration)
- [vcpkg: manifest mode](https://learn.microsoft.com/vcpkg/concepts/manifest-mode)
- [vcpkg.json reference](https://learn.microsoft.com/vcpkg/reference/vcpkg-json)
- [vcpkg: privacy](https://learn.microsoft.com/vcpkg/about/privacy)
- [Conan: CMakeToolchain](https://docs.conan.io/2/reference/tools/cmake/cmaketoolchain.html)
