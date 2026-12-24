# Patching third-party libraries with vcpkg overlay ports

Sometimes a library from the vcpkg registry has to be built differently from
the way the registry builds it. Upstream may not have released a bug fix yet,
the library's CMake package configuration may be broken, a build option may
need to change, or the library may have no port at all. In each case an
**overlay port** is the tool. This guide explains how vcpkg resolves and
builds one, how to write one and its patches, what it changes for caching,
SBOM and scanning, and how to maintain it and eventually remove it again.

The rules are [DEP-24](../spec/dependencies.md#dep-24), which places overlay ports in
`vcpkg-ports/<name>/`, and [DEP-26 to DEP-35](../spec/dependencies.md#overlay-ports); this
guide explains them and how vcpkg works with an overlay.

Every statement marked *(tested)* was verified with vcpkg 2026-11-30 and the
registry at commit `0e54c56` ([toolset](../spec/toolset.md#build-tools)). The test
project was a scratch manifest project with overlays for `fmt` and `zlib`,
and a real patch on zlib 1.4.

## In short {#in-short}

- An overlay port is a directory with the same name as a registry port. It
  holds a `vcpkg.json` and a `portfile.cmake`, plus any patches and helper
  files.
- `vcpkg-configuration.json` lists the directory under `overlay-ports`. vcpkg
  then takes the port from there and **ignores the registry's port of that
  name entirely**. This includes the registry's version, the baseline,
  `version>=` constraints and `overrides`.
- The overlay holds no library sources. The portfile still downloads the
  upstream sources, pinned by SHA512. `PATCHES` lists unified diffs that
  vcpkg applies to the extracted sources with `git apply`, in order, before
  the build. A patch that does not apply stops the build.
- Every file in the port directory feeds the package's ABI hash. Any change
  to the port therefore rebuilds the package and misses the binary cache.
- An overlay is a fork of the build recipe. It does not follow the registry
  and Dependabot does not update it. It needs a documented reason, an
  upstream report and an exit condition.

## When an overlay port is the right tool {#when}

Choose the least invasive option that solves the problem
([DEP-26](../spec/dependencies.md#dep-26)):

| Need | Tool | Overlay port? |
| --- | --- | --- |
| A different version that the registry has | `overrides` in `vcpkg.json` ([DEP-6](../spec/dependencies.md#dep-6)) | no |
| A newer registry version for everything | a new baseline (`vcpkg x-update-baseline`) | no |
| Different compiler flags or CMake options for all ports | an overlay **triplet** (`VCPKG_CMAKE_CONFIGURE_OPTIONS`, `VCPKG_C_FLAGS`, per port with `if(PORT STREQUAL ...)`) | no |
| A feature of the port switched on or off | `features` / `"default-features": false` in `vcpkg.json` | no |
| A source fix that upstream has not released | **overlay port** with a patch | yes |
| A fix to the port's own files (CMake config, usage, wrapper) | **overlay port** with a changed helper file | yes |
| A library the registry does not have | **overlay port** written from scratch | yes |
| Your own libraries, shared by several repositories | a custom git **registry** | no: a registry versions its ports, an overlay does not |
| Code that you develop together with the project | not vcpkg: a package of the workspace ([DEP-14](../spec/dependencies.md#dep-14)) | no |

Two alternatives are ruled out:

- **Copying the sources into the repository (vendoring,
  [DEP-12](../spec/dependencies.md#dep-12)).** The library then leaves vcpkg's SBOM and the
  vulnerability scan, and nothing records which upstream version the copy
  came from.
- **Editing the port in `$VCPKG_ROOT/ports` ([DEP-26](../spec/dependencies.md#dep-26)).** The
  checkout is not part of the repository, so CI and other machines never
  see the change. A `git pull` overwrites it. And with a `git` default
  registry ([DEP-6](../spec/dependencies.md#dep-6)), vcpkg does not even read ports from
  there.

## How vcpkg finds a port {#resolution}

### Where overlays come from

There are three sources. When more than one of them has a port of the same
name, the first match in this order wins *(tested)*:

1. `--overlay-ports=<path>` on the command line, in the given order. The
   vcpkg toolchain turns the CMake variable `VCPKG_OVERLAY_PORTS` into such
   options when it runs `vcpkg install` during configure.
2. `"overlay-ports"` in `vcpkg-configuration.json`, in the given order. Paths
   are relative to that file.
3. The environment variable `VCPKG_OVERLAY_PORTS` (a path list).

Only after all overlays does vcpkg ask the registries. Prefer
`vcpkg-configuration.json`: it is committed, so every developer, IDE, CI job
and fuzz job builds the same patched library. The other two are useful for a
local experiment, such as trying a fix before committing it.

An entry may be either form *(tested)*:

- **A directory of ports**, such as `"./vcpkg-ports"`. Every subdirectory
  with a `vcpkg.json` is a port named after its `name` field. This is the
  usual form: adding a port then needs no change to the configuration.
- **A single port directory**, such as `"./vcpkg-ports/zlib"`. vcpkg sees
  the `vcpkg.json` directly inside it.

```json
{
  "default-registry": {
    "kind": "git",
    "baseline": "<registry commit>",
    "repository": "https://github.com/microsoft/vcpkg"
  },
  "overlay-ports": ["./vcpkg-ports"]
}
```

### What "replaces" means

An overlay port replaces the port of that name **completely**:

- **Versions are ignored.** A manifest asking for `fmt` `version>=` 12.0.0,
  with an `override` to 11.0.2, installed an overlay `fmt` 0.0.1 without any
  warning *(tested)*. The overlay's `vcpkg.json` is the only version that
  exists.
- **Transitive users get it too.** If library A depends on library B and B
  is overlaid, A is built against the patched B. That is usually the point:
  a fix in a rasterizer reaches the SVG library that draws with it.
- **Nothing of the registry port is inherited.** The overlay needs its own
  copy of every file: the registry's patches, `usage`, wrappers, `*.cmake.in`
  and all features the manifest uses. A feature missing from the overlay
  fails the install even though the registry port has it.
- **Moving the baseline does not move the overlay.** A newer registry
  version is shadowed until the overlay itself is updated or removed.

The install plan shows where each port comes from *(tested)*:

```text
    zlib:x64-linux@1.4 -- /path/to/workspace/./vcpkg-ports/zlib
...
/path/to/workspace/./vcpkg-ports/zlib: info: installing overlay port from here
```

`vcpkg install --dry-run` prints the plan without building. Use it to check
that a new overlay is in effect.

## Anatomy of an overlay port {#anatomy}

```text
vcpkg-ports/
├── README.md                     # index: every port, its reason, version, exit
└── libfoo/
    ├── vcpkg.json                # name, version, port-version, license, dependencies, features
    ├── portfile.cmake            # the registry's recipe + the PATCHES list
    ├── 0001-registry-patch.patch # the registry's own patches, unchanged
    ├── fix-overflow.patch        # your patches
    ├── usage                     # copied from the registry port, if it has one
    └── README.md                 # per patch: problem, cause, fix, test, upstream status
```

### `vcpkg.json`

```json
{
  "name": "libfoo",
  "version": "1.3.3",
  "port-version": 3,
  "description": "... With <project>'s patches that ...",
  "homepage": "https://github.com/example/libfoo",
  "license": "MIT",
  "dependencies": [
    { "name": "vcpkg-cmake", "host": true },
    { "name": "vcpkg-cmake-config", "host": true }
  ]
}
```

What [DEP-27](../spec/dependencies.md#dep-27) asks of these fields, and why:

- **`version`** stays the upstream version that the patches apply to. Do not
  invent a version such as `1.3.3-patched`. The scan looks up the upstream
  version, and a different string makes it look like another release.
- **`port-version`** must be higher than the registry's for the same
  `version`. It then shows up in the install plan, in `vcpkg list` and in
  the SBOM (`1.3.3#3`) *(tested)*, so people can tell the patched build from
  the stock one. One common convention is one increment per patch or change.
  The binary cache needs no such increment because the ABI hash already
  covers every file (see below).
- **`license`** must be set, or the SPDX document says `NOASSERTION`
  ([DEP-24](../spec/dependencies.md#dep-24)).
- **`description`**: add a sentence saying that the port is patched and why.
  The text is shown by `vcpkg search` and ends up in the SBOM.

### `portfile.cmake`

Start from the registry's portfile at the **baseline commit** and change as
little as possible: usually just the `PATCHES` list. A comment at the top
names the origin and the exit condition:

```cmake
# The port of the vcpkg baseline (ports/libfoo), with <project>'s patches
# fix-overflow.patch and fix-lock.patch; drop the overlay once libfoo
# releases the fixes and the baseline has that release.

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO example/libfoo
    REF "v${VERSION}"
    SHA512 5734...
    HEAD_REF main
    PATCHES
        0001-registry-patch.patch   # from the registry port, unchanged
        # coordinates beyond 2^20 overflow the fixed-point conversion
        # (example/libfoo#99)
        fix-overflow.patch
        # the cache lock is a no-op without C11 threads (example/libfoo#100)
        fix-lock.patch
)
```

Every source helper of vcpkg takes a `PATCHES` list: `vcpkg_from_github`,
`vcpkg_from_gitlab`, `vcpkg_from_git`, `vcpkg_from_bitbucket`, `vcpkg_from_sourceforge`
and `vcpkg_extract_source_archive` (after `vcpkg_download_distfile`).

`SHA512` pins the downloaded **upstream** archive, not the patched result.
It does not change when you add a patch. It changes only when `version` or
`REF` changes.

## How a patch is applied {#patches}

During the build, the source helper does this:

1. **Download** the archive, or take it from `$VCPKG_ROOT/downloads`, and
   check its SHA512.
2. **Extract** it to
   `<buildtrees>/<port>/src/<ref>-<hash>.clean.tmp/<top-level directory>`.
3. **Apply** each entry of `PATCHES` in the listed order, with the working
   directory at the source root. Relative patch paths are resolved against
   the port directory. The command is
   `git -c core.autocrlf=false ... apply <patch> --ignore-whitespace --whitespace=nowarn`
   (vcpkg's `scripts/cmake/z_vcpkg_apply_patches.cmake`).
4. **Rename** the directory to `....clean` and hand it to the portfile as
   `SOURCE_PATH`.

Consequences:

- **Format:** a unified diff with `a/` and `b/` prefixes, relative to the
  source root, which is what `git diff` writes (`git apply` strips one path
  component by default). Patches produced with `diff -u` from the directory
  above the source root also work.
- **Order matters.** Each patch must apply to the source as the previous
  patches left it. Put your own patches after the registry's.
- **Failure is fatal.** A patch that does not apply stops the build with
  `Applying patch failed: <git's message>` *(tested)*. git's output is kept
  in `<buildtrees>/<port>/patch-<triplet>-<n>-err.log`. `git apply` is
  atomic per patch: a patch applies completely or not at all. The option
  `SKIP_PATCH_CHECK` of `vcpkg_from_github`, `vcpkg_from_git` and
  `vcpkg_extract_source_archive` turns the failure into a status message.
  It exists for builds from a moving `HEAD_REF`. An overlay does not use
  it ([DEP-28](../spec/dependencies.md#dep-28)), because a fix that silently stopped applying
  is what it would hide.
- **Line endings:** git applies patches with `core.autocrlf=false`. Sources
  with CRLF files need CRLF in the patch context. Create the patch in a
  repository with `core.autocrlf=false` (below), or git rewrites the line
  endings and the patch no longer matches.

The default buildtrees directory is `$VCPKG_ROOT/buildtrees`.
`--x-buildtrees-root=<dir>` moves it, which is useful for a clean
experiment.

## Creating an overlay port, step by step {#creating}

The example patches `libfoo`. Replace the name, and set `BASELINE` to the
`baseline` of `vcpkg-configuration.json`.

**1. Copy the registry port at the baseline**, not from whatever commit the
local vcpkg checkout happens to be on:

```sh
BASELINE=$(python3 -c "import json; print(json.load(open('vcpkg-configuration.json'))['default-registry']['baseline'])")
git -C "$VCPKG_ROOT" fetch origin "$BASELINE"     # only if the commit is missing
mkdir -p vcpkg-ports/libfoo
git -C "$VCPKG_ROOT" archive "$BASELINE" ports/libfoo | tar -x -C vcpkg-ports/libfoo --strip-components=2
```

This copies every file of the port, including the registry's own patches and
helper files *(tested with zlib)*. Commit this copy unchanged, as a commit of
its own. The next commit then shows exactly what the project changed.

**2. Raise `port-version`** in `vcpkg-ports/libfoo/vcpkg.json` above the
registry's, add a sentence to `description` and check `license`.

**3. Get the sources as the portfile sees them,** as a git repository:

```sh
WORK=$(mktemp -d)
vcpkg install --only-downloads                     # or reuse $VCPKG_ROOT/downloads
tar -xzf "$VCPKG_ROOT/downloads/example-libfoo-v1.3.3.tar.gz" -C "$WORK"
cd "$WORK"/libfoo-1.3.3
git init -q && git config core.autocrlf false
git add -A && git commit -qm upstream
for p in /path/to/workspace/vcpkg-ports/libfoo/0*.patch; do git apply "$p"; done   # the registry's patches
git commit -qam "registry patches"
```

**4. Make the fix,** build and test it there if the library allows it, then
write the patch *(tested with zlib)*:

```sh
git diff > /path/to/workspace/vcpkg-ports/libfoo/fix-overflow.patch
git commit -qam "fix overflow"                     # the base for the next patch
```

One patch per problem ([DEP-28](../spec/dependencies.md#dep-28)). Each patch is then
reported, reviewed, upstreamed and dropped on its own.

**5. Add the patch to `PATCHES`,** after the registry's patches, with a
comment naming the problem and the upstream issue.

**6. Build and check** that the overlay is in effect and that the patch
applies:

```sh
vcpkg install --dry-run | grep libfoo              # path into vcpkg-ports/
cmake --preset dev                                 # installs through the toolchain
grep -n "Applying patch" "$VCPKG_ROOT"/buildtrees/libfoo/stdout-*.log
```

**7. Add a regression test in the project** ([DEP-29](../spec/dependencies.md#dep-29)). It
fails with the registry's port and passes with the overlay. The test is
what later shows whether an upstream release really makes the patch
unnecessary.

**8. Document** the port ([below](#documenting)) and report the bug
upstream, with the patch as a proposed fix ([DEP-31](../spec/dependencies.md#dep-31)).

### Backporting a fix that upstream already merged

If upstream fixed the bug in a commit but has not released it, the patch can
be taken from that commit. Either save it as a file:

```sh
curl -L https://github.com/example/libfoo/commit/<sha>.patch -o vcpkg-ports/libfoo/fix-overflow.patch
```

or download it in the portfile, pinned by hash, as many registry ports do:

```cmake
vcpkg_download_distfile(FIX_OVERFLOW
    URLS https://github.com/example/libfoo/commit/<sha>.patch?full_index=1
    FILENAME libfoo-fix-overflow-<sha>.patch
    SHA512 <hash of the downloaded file>
)
vcpkg_from_github(... PATCHES "${FIX_OVERFLOW}")
```

A file in the repository is easier to review, and it does not depend on
GitHub keeping that patch rendering byte-identical.

## Overlay ports that patch no source {#no-source}

Not every overlay changes the library's code:

- **A fixed helper file.** If only the port's CMake package configuration,
  `usage` or `vcpkg-cmake-wrapper.cmake` is wrong, change that file in the
  overlay and leave `PATCHES` as in the registry. One example is a config
  file that calls `set(... PARENT_SCOPE)` and therefore warns when
  `find_package()` runs at the top level of a project. Name the changed file
  and the change in the port's README. The rest of the port stays a
  byte-identical copy of the registry's.
- **A library that the registry lacks.** Write the port from scratch.
  Follow the [vcpkg maintainer guide](https://learn.microsoft.com/vcpkg/contributing/maintainer-guide):
  - Fetch with a SHA512-pinned helper.
  - Install a CMake config with `vcpkg_cmake_config_fixup`, or write one.
  - Add a `usage` file.
  - Call `vcpkg_install_copyright`.

  If the library publishes no CMake config, export the targets under an
  `unofficial::<port>::` namespace, as the registry does.
- **Prebuilt binaries.** For a library in another language (for example
  Rust with a C API), the port may download the release's prebuilt static
  libraries per platform with `vcpkg_download_distfile` and install header
  and library. The project then needs no foreign toolchain.
  - Pin every archive by SHA512 yourself; releases often publish no
    checksum.
  - Fail with a clear message on an architecture without a prebuilt library.
  - Set only the `VCPKG_POLICY_*` variables that the prebuilt files really
    need, each with a comment.

  Upstream binaries cannot be patched and are not built with your triplet's
  flags (or sanitizers). Document that.
- **Your own libraries** ([DEP-24](../spec/dependencies.md#dep-24)), fetched with `vcpkg_from_git`
  from an internal repository. Once several repositories need the same
  port, move it to a custom registry.

## What an overlay changes around the build {#around-the-build}

**Binary cache and rebuilds.** vcpkg computes a package's ABI hash from,
among other things, the hash of **every file in the port directory**. That
includes the portfile, `vcpkg.json` and the patches, and also a `README.md`
in it *(tested: `vcpkg_abi_info.txt` lists it)*. So:

- Changing a patch rebuilds the package on every machine and in CI; no stale
  binary is reused. There is no need to raise `port-version` just to defeat
  the cache.
- Editing only the documentation inside a port directory also rebuilds the
  package and its dependents once. If that is a problem, keep the per-port
  documentation in `vcpkg-ports/README.md` instead.
- A dependent package is rebuilt too, because its ABI includes the ABI of its
  dependencies.

**SBOM.** vcpkg's per-port SPDX document
(`share/<port>/vcpkg.spdx.json`) lists the port's files, patches included,
each with its SHA-256. It also records the package version with its port
version (`1.3.3#3`) and the upstream download location
(`git+https://github.com/example/libfoo@v1.3.3`) *(tested)*. The SBOM
therefore shows that a library is patched, and with what.

**Vulnerability scan.** The scan ([vcpkg
guide](vcpkg.md#scan)) looks up the upstream source and version, not the
patches. That means:

- A vulnerability **fixed by your patch** is still reported, so it becomes
  an exception in `osv-scanner.toml` with the patch as its reason
  ([DEP-32](../spec/dependencies.md#dep-32)).
- A vulnerability **in the upstream version** is reported even though the
  overlay shadows newer registry versions. That is correct: you still ship
  that version.

**CI path filters.** The Build workflow skips the jobs that build and test
for a pull request that changes only documentation, and Markdown counts as
documentation. Files under `vcpkg-ports/` count as code, Markdown included
([DEP-33](../spec/dependencies.md#dep-33)), because they change the ABI hash and the build:
add the directory to the classification of the `changes` job in
`.github/workflows/build.yml` with the first overlay port.

**Dependabot** updates the registry baseline in `vcpkg-configuration.json`,
but never an overlay port. Each overlay is pinned by hand.

## Documenting an overlay port {#documenting}

An overlay is a fork. Its documentation ([DEP-30](../spec/dependencies.md#dep-30)) answers,
for someone who meets it a year later, *why it exists, what it changes and
when it can go*:

- **The index** `vcpkg-ports/README.md`: one table row per port with
  version and port version, the reason (bug fix / config fix / not in
  registry / internal), the number of patches and a link to the decision
  record, if the project keeps such records. Below it, the maintenance
  rules.
- **Per patch:** the problem with a minimal reproducer; the cause, down to
  the file and line upstream; the fix, and what it deliberately does not
  change; how it was found (review, fuzzing, sanitizer); the regression
  test in the project; the upstream status: issue or pull request, date,
  open or merged, and the release that contains it.
- **Markers in the patched code.** A short comment such as
  `/* <project>: ... */` on each changed hunk makes the change easy to
  find in a debugger or a stack trace. Strip the markers from the copy you
  propose upstream.
- **A comment at the top of the portfile**, naming the base (the
  registry's port at the baseline) and the exit condition.

Per-patch documentation inside the port directory feeds the ABI hash
([above](#around-the-build)); keep it in `vcpkg-ports/README.md` if a
rebuild on every documentation change is a problem.

## Maintenance {#maintenance}

**Moving the baseline** ([DEP-34](../spec/dependencies.md#dep-34)). For every overlay port:

1. Compare the overlay's files with the registry port at the **new**
   baseline:

   ```sh
   git -C "$VCPKG_ROOT" diff <old-baseline> <new-baseline> -- ports/libfoo
   ```

   Carry over the registry's changes (new options, fixed install steps, new
   features, its own new patches) into the overlay.
2. If the registry moved to a newer upstream version: has upstream fixed
   the problem?
   - If yes, the patch goes (see *Exit*).
   - If no, rebase the patch onto the new version as in steps 3 and 4
     above. Update `version` and `SHA512`, and reset `port-version` above
     the registry's.
3. Build every preset and run the regression tests.

**Updating the upstream version by hand.** Change `version` (or `REF`), set
`SHA512` to `0` and build. vcpkg fails with "unexpected hash" and prints
the actual one *(tested)*. Put that in,
then check that each patch still applies. An offset in the hunk headers is
harmless. A conflict means rebasing the patch.

**Exit** ([DEP-35](../spec/dependencies.md#dep-35)). Once an upstream release makes every patch of a port unnecessary
*and* the baseline contains that release, delete the port's directory and its
README section. The registry port takes over automatically. The regression
tests prove that the fix is still there. Before that, a single patch that
became unnecessary is dropped on its own: remove it from `PATCHES`, delete
the file and raise `port-version`.

**Upstreaming** ([DEP-31](../spec/dependencies.md#dep-31)). An overlay that is never
upstreamed lives forever: the report, linked from the README and checked
on every baseline move, is what lets it go.

## Review checklist {#checklist}

- [ ] An overlay is really needed ([DEP-26](../spec/dependencies.md#dep-26)).
- [ ] The port started as a copy of the registry's at the configured
      baseline, with every helper file and the registry's patches;
      `version`, `port-version` and `description` as in
      [DEP-27](../spec/dependencies.md#dep-27); `license` set ([DEP-24](../spec/dependencies.md#dep-24)).
- [ ] One problem per patch, after the registry's patches, each with a
      comment in `PATCHES` ([DEP-28](../spec/dependencies.md#dep-28)).
- [ ] `vcpkg install --dry-run` shows the overlay path; the build log shows
      every patch applied.
- [ ] A regression test per patch ([DEP-29](../spec/dependencies.md#dep-29)).
- [ ] The documentation of [DEP-30](../spec/dependencies.md#dep-30); the upstream report of
      [DEP-31](../spec/dependencies.md#dep-31).
- [ ] Scan exceptions for vulnerabilities the patch fixes
      ([DEP-32](../spec/dependencies.md#dep-32)).
- [ ] `vcpkg-ports/` counts as code in the Build workflow
      ([DEP-33](../spec/dependencies.md#dep-33)).

## Troubleshooting {#troubleshooting}

| Symptom | Cause and fix |
| --- | --- |
| The registry version is still built | Overlay not found: check the path in `vcpkg-configuration.json` (relative to that file), that the directory has a `vcpkg.json`, and that its `name` matches. A higher-priority overlay (`--overlay-ports`, `VCPKG_OVERLAY_PORTS` CMake variable) may shadow it. |
| `Applying patch failed: corrupt patch at line N` | The patch file is malformed: edited by hand, truncated, or rewritten by an editor (trailing whitespace, final newline). Generate it again with `git diff`. |
| `Applying patch failed: patch does not apply` | The patch does not match the sources: wrong version, wrong order, CRLF/LF mismatch, or made against unpatched sources. Read `patch-<triplet>-<n>-err.log` in the buildtrees. |
| `error: <port>@<version> does not have required feature ...` | The overlay lacks a feature that the manifest asks for. Copy the feature (and its handling in the portfile) from the registry port. |
| Every build rebuilds the port | Something in the port directory changes between builds (a generated file, an editor backup). Keep the directory clean. |
| `error: existing downloaded file had an unexpected hash` | `REF` or `version` changed without updating `SHA512`, or upstream re-tagged the release. Verify the upstream tag before accepting a new hash. |

## References {#references}

- [vcpkg: overlay ports](https://learn.microsoft.com/vcpkg/concepts/overlay-ports)
- [vcpkg: vcpkg-configuration.json](https://learn.microsoft.com/vcpkg/reference/vcpkg-configuration-json)
- [vcpkg: versioning and overlays](https://learn.microsoft.com/vcpkg/users/versioning)
- [vcpkg: binary caching and ABI hash](https://learn.microsoft.com/vcpkg/reference/binarycaching)
- [vcpkg_from_github](https://learn.microsoft.com/vcpkg/maintainers/functions/vcpkg_from_github)
- [vcpkg_download_distfile](https://learn.microsoft.com/vcpkg/maintainers/functions/vcpkg_download_distfile)
- [vcpkg maintainer guide](https://learn.microsoft.com/vcpkg/contributing/maintainer-guide)
- [Overlay triplets](https://learn.microsoft.com/vcpkg/users/examples/overlay-triplets-linux-dynamic)
