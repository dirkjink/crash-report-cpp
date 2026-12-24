# Nested workspaces

A nested workspace is a group of packages in `workspaces/<name>/` that
builds inside the repository and on its own, and that can later move into
a repository of its own with its history: a DSL library and its compiler
program, for example. This guide explains the rules for it
([layout](../spec/layout.md#workspaces), [DEP-1 to DEP-4](../spec/dependencies.md#manifests),
[PRE-3](../spec/presets.md#pre-3)), how they are checked, and how to
create and extract one. The decisions and the options that were rejected
are in [decision record 0001](../decisions/0001-nested-workspaces.md).

Without the container, such a group at the root could not be told from a
program package. Its dependencies would be declared only in the root, and
whether it stands on its own would be a convention, because CMake has no
sandbox. The rules make it a directory kind of its own, give it its own
markers, and a checker verifies them.

```
repository/
├── CMakeLists.txt              # adds workspaces/greet first, then its own packages
├── CMakePresets.json           # includes the policy; docs/fuzz options of every package it builds
├── CMakePresets.policy.json    # the build policy
├── vcpkg.json                  # superset of every nested manifest
├── vcpkg-configuration.json    # the registry pin
├── libcrash_report/  crash_report/           # the root's packages
└── workspaces/                 # nested workspaces, nothing else
    └── greet/                  # the name the repository gets after extraction
        ├── CMakeLists.txt      # project() and add_subdirectory(), no targets
        ├── CMakePresets.json   # includes the policy; LIBGREET_BUILD_API_DOCS
        ├── CMakePresets.policy.json   # byte-identical copy of the root's
        ├── vcpkg.json          # what greet's packages need; "name": "greet"
        ├── vcpkg-configuration.json   # the same pin as the root
        ├── phrasec/            # program package, generates code for libgreet
        ├── libgreet/           # library package, export greet::greet
        └── greet/              # program package, uses greet::greet
```

## Why the rules look this way

### The container {#container}

[LAY-7](../spec/layout.md#lay-7): the container separates a group that may
leave from a program package at the root. Packages carry no marker of
autonomy in their name: every package is self-contained by definition, and
the `lib` prefix denotes the kind of package, not its autonomy. The
container mirrors `external/`: `external/` holds self-contained units from
outside (submodules, [git submodules](submodules.md#external)), `workspaces/`
holds self-contained units from inside that may leave. A workspace that
was extracted and is included again as a submodule moves from
`workspaces/<name>/` to `external/<name>/`.

### Markers {#markers}

[LAY-8](../spec/layout.md#lay-8): the marker files decide; names and paths
are only a readable copy. `CMakePresets.json` is the one unconditional
marker that tells a workspace from a package, because a package never has
one. The other markers are conditional
([backward compatibility](#backward-compatibility)), so they cannot serve
as that distinction. A workspace must build on its own with the same
policy, and a package builds with the presets of its workspace.

### Manifests {#manifests}

[DEP-1 to DEP-4](../spec/dependencies.md#manifests): the vcpkg toolchain
reads the manifest of the top-level source directory only. A nested
manifest takes effect when that workspace is built on its own, and is
ignored in a build of the whole repository, which installs what the root
manifest requests; overrides, too, count only in the top-level manifest.
If the root lacks a port, the nested workspace builds alone but not in the
repository; if the pins differ, the two builds resolve different versions.

vcpkg does not look for `vcpkg-configuration.json` in parent directories:
without one next to the manifest, it took the ports from the `VCPKG_ROOT`
checkout instead of the pinned registry (tested). So every workspace has
both files.

The extraction unit is the workspace, not the package, so a package needs
no manifest of its own; built on its own, it finds its dependencies only
with `-DVCPKG_MANIFEST_DIR=<enclosing workspace>` (tested). A package that
must be able to leave alone goes into a nested workspace of its own.

The manifest's `name` follows the workspace's: vcpkg allows only
lowercase letters, digits and hyphens, and `"name": "lib_greet"` fails with
"is not a valid package name" (tested).

### Dependency direction {#dependency-direction}

[LAY-13](../spec/layout.md#lay-13): after the extraction, nothing else is
there. The standalone build in CI installs every workspace into a prefix of
its own, and a nested package sees only its workspace's prefix, so a
dependency on a root package fails the build. The root adds its nested
workspaces first ([LAY-11](../spec/layout.md#lay-11)), because their
packages may be producers of the root's, never consumers.

### Paths stay inside the directory {#paths}

[LAY-6](../spec/layout.md#lay-6): in a build of the whole repository,
`CMAKE_SOURCE_DIR` and `CMAKE_BINARY_DIR` point to the root, not to the
workspace or package, and a path that leaves the directory breaks when the
directory moves. `PROJECT_SOURCE_DIR`, `PROJECT_BINARY_DIR` and the
`CMAKE_CURRENT_*` variables are right in both builds.

**The root of the build tree itself** is sometimes meant, and only
`CMAKE_BINARY_DIR` names it: Ninja compiles there, so a
`-ffile-prefix-map` for the compilation directory in the debug
information needs it (GCC has no `-fdebug-compilation-dir`), and so does
a test that runs `cmake --build` on the tree. `CMAKE_CACHEFILE_DIR` is no
way around: it is empty at the first configuration, and the map
`-ffile-prefix-map==build` it gave matched every path *(tested)*.
The comment `# LAY-6: build tree root` on the line says the use is meant;
the layout checker then lets `CMAKE_BINARY_DIR` on that line pass, and
nothing else.

### One level {#one-level}

[LAY-12](../spec/layout.md#lay-12): one level covers the case; deeper
nesting would need a rule for which root's manifest and presets apply.

### Extraction {#extraction}

[LAY-14](../spec/layout.md#lay-14): the extraction unit is
`workspaces/<name>/`. Either repeatably on a branch,
`git subtree split --prefix=workspaces/<name> -b <branch>`, or once in a
fresh clone, `git filter-repo --subdirectory-filter workspaces/<name>/`.
Neither tool follows renames, which is why the workspace must exist before
code lands in it: a package moved in later loses its extractable history,
and with `git filter-repo`, the old and the new path must both be given.
The repository-wide files (`.clang-format`, `.clang-tidy`,
`.editorconfig`, `.gitignore`, the CI workflows) are copied into the new
repository by hand; the workspace's presets, manifest and pin are already
there. The steps are under [Extracting a nested
workspace](#extracting).

## Checks {#checks}

`.github/scripts/check-layout.cmake` checks the rules in CMake's script
mode, without a tool of its own; each finding names the rule it violates,
as `layout: [LAY-8] <path>: <text>`. It reads manifests with
`string(JSON)` (CMake 3.19, within the range `3.28...4.4`). Workspaces and
packages come from `.github/scripts/layout.cmake`, the one discovery that
the CI matrix, the standalone build, `tidy-changed.py`, the test-evidence
page, the SBOM, the coverage filters, the API references and the list of
fuzz targets use as well. It lists files with
`git ls-files --cached --others --exclude-standard`, so ignored build
output never counts, and it therefore needs a git checkout. Paths come
unquoted (`core.quotePath=false`), so a non-ASCII name is checked like any
other; a path that git still quotes (a control character, `"` or `\`) or
one with a `;` stops the checker with an error. git lists a submodule
(a gitlink) and a symbolic link to a directory as one entry without the
files behind it; the checker judges these entries themselves: a gitlink
outside `third_party/` and `external/` breaks
[DEP-13](../spec/dependencies.md#dep-13), a directory link at workspace
level [LAY-1](../spec/layout.md#lay-1), in `workspaces/`
[LAY-7](../spec/layout.md#lay-7), in a package to a directory outside it
[LAY-6](../spec/layout.md#lay-6).

Which rules the checker enforces, and which other checks back them, is in
[enforcement](../spec/enforcement.md#layout).

**Limits of the heuristics.** The checks of [LAY-6](../spec/layout.md#lay-6)
and [LAY-13](../spec/layout.md#lay-13) read text, not CMake's evaluation.
Comments are removed line by line (`#` to the end of the line), so a `#`
inside a quoted argument hides the rest of the line, and only the first
line of a bracket comment `#[[ … ]]` is removed. Paths built from
variables (`set(dir ..)` and then `${dir}/x`) and
`get_filename_component(… DIRECTORY)` are not followed. For LAY-6, an
`include()` is a finding when its argument is an absolute path or uses a
variable other than `CMAKE_CURRENT_LIST_DIR`, `CMAKE_CURRENT_SOURCE_DIR`
and `PROJECT_SOURCE_DIR`. For LAY-13 the checker sees only the names in `find_package()` and
`find_dependency()`: a target linked without them passes, and the names
are not mapped to vcpkg ports, which often differ (`nlohmann_json` against
the port `nlohmann-json`); that a nested workspace uses only ports of its
own manifest is shown by its own standalone build instead. Both builds in
CI are the real check of LAY-13 and DEP-1; the heuristics only report
early, with a file name.

**Tests of the checker.** `.github/scripts/check-layout-fixtures.cmake`
runs it on the trees in `.github/layout-fixtures/`. `valid-nested`,
`valid-flat` (a project without `workspaces/`), `valid-no-vcpkg` and
`valid-submodules` must pass; every other fixture describes one violation
as a change to a valid tree, is named after the rule it violates, and must
fail with exactly that rule (`expect:` in its `fixture.txt`). What a file
cannot express, `fixture.txt` adds after the tree's `git init`: a gitlink
(`gitlink: <path>`) or a symbolic link (`symlink: <path> -> <target>`). `valid-nested` and the fixtures of
DEP-2 and DEP-3 use real ports and features (`fmt`, `curl[ssl]`, `catch2`
in a feature `tests`, an override of `fmt`), resolved by vcpkg at the
pinned baseline (tested with `vcpkg install --dry-run`). The fixture tests
run in CI only, in the job "Layout": the workspace defines no tests of its
own, and the checker belongs to the repository's tooling, not to a
package.

**The fixtures are excluded explicitly.** Their trees break the rules on
purpose, so they never count as part of the repository's layout:

- The discovery drops every file below `.github/layout-fixtures/`
  (`LAYOUT_EXCLUDED_TREES` in `layout.cmake`) before it looks for
  workspaces and packages. The checker, the CI matrix, the standalone
  build, the SBOM, the coverage filters, the API references, the
  test-evidence page and the fuzz targets never see them, independent of
  the rule that `.github/` is special.
- The test-evidence check (`generate-test-catalog.py`, `FIXTURES`) and the
  list of fuzz targets in `fuzz.yml` (a pathspec) find test sources with
  `git ls-files` themselves and skip the tree: a fixture may hold a
  `*.fuzz.cpp`, which is no test.
- `tidy-changed.py` ignores a changed file there (`FIXTURES`): no build
  compiles the fixtures, and their presets, manifests and build files
  change nothing of the real build. The full clang-tidy run does not reach
  them either, because it analyzes what `compile_commands.json` lists.
- The vcpkg cache key (`.github/actions/setup-vcpkg`) and Dependabot watch
  the manifests of the root and of `workspaces/*` only, never a fixture's.
  A fixture's registry pin therefore stays where it is; the fixture tests
  need no vcpkg.
- Formatting, spelling and the documentation check do read them:
  `clang-format` checks every tracked `*.cpp` and `*.hpp`, the few fixture
  sources included, `codespell` reads every file, and `check-docs.py`
  checks the rule IDs in their `fixture.txt`. Fixtures are written in the
  repository's style like any other file.

**In CI** (`.github/workflows/build.yml`): the job "Layout" runs the
checker and its fixture tests on every pull request. The job "Standalone
against an installation" builds every package on its own, with its
workspace's manifest and a prefix per workspace. The job "Workspace
&lt;name&gt; standalone" builds every nested workspace with its own presets
(`cmake --workflow --preset ci` in its directory): the proof that its
manifest lists what it needs.

```sh
cmake -P .github/scripts/check-layout.cmake            # the rules, on this checkout
cmake -P .github/scripts/check-layout-fixtures.cmake   # the checker's own tests
(cd workspaces/greet && cmake --workflow --preset ci)  # a nested workspace on its own
```

## Backward compatibility {#backward-compatibility}

A project without `workspaces/` stays valid without any change: the layout
of this template before nested workspaces existed passes the checker
(tested on a checkout of that state, and kept so by the fixture
`valid-flat`). `CMakePresets.policy.json` is required only once
`workspaces/` exists ([PRE-3](../spec/presets.md#pre-3)); without it, a
single `CMakePresets.json` is valid, and so is the split. The vcpkg
markers of a nested workspace are required only when the root has a
manifest ([LAY-8](../spec/layout.md#lay-8)). A project that switched vcpkg
off ([vcpkg guide](vcpkg.md#enabling)) has none, and then a nested manifest is a
finding ([DEP-2](../spec/dependencies.md#dep-2)): the root would not
install what it requests.

## Adding a first nested workspace to an existing project

1. **Switch every tool that depends on the layout to the marker-based
   discovery first:** the CI matrix and the standalone build,
   `tidy-changed.py`, the SBOM, the test-evidence page, the coverage
   filters, the API reference copy and the list of fuzz targets (take
   `layout.cmake`, `discover-layout.cmake`, `layout.py` and their callers
   from the template). Copies from before the discovery assume the root
   layout and would handle a nested workspace wrongly without any error:
   its packages would be missing from the standalone build, and its
   libraries would be analyzed as programs.
2. **Extract the policy** into `CMakePresets.policy.json` and include it
   from `CMakePresets.json` ([PRE-3](../spec/presets.md#pre-3)).
3. **Move the project's options** (`<PKG>_BUILD_API_DOCS`,
   `<PKG>_FUZZING`, the API reference targets) into the presets `docs` and
   `fuzz` of `CMakePresets.json`, inheriting `docs-policy` and
   `fuzz-policy`.
4. **Create the nested workspace** as below, then let code land in it.
   Add the checker and its job to CI.

## Creating a nested workspace {#creating}

1. Create `workspaces/<name>/` before any code moves in
   ([LAY-14](../spec/layout.md#lay-14)), `<name>` the name of the future
   repository ([LAY-7](../spec/layout.md#lay-7)).
2. Write its `CMakeLists.txt` ([LAY-8](../spec/layout.md#lay-8),
   [LAY-9](../spec/layout.md#lay-9)): the in-source guard,
   `project(<name>-workspace VERSION …)`, `include(CTest)` only when top
   level and the test switches of its packages
   ([TEST-4](../spec/testing.md#test-4)), one `add_subdirectory()` per
   package, producers first ([LAY-10](../spec/layout.md#lay-10),
   [LAY-11](../spec/layout.md#lay-11)).
3. Copy the root's `CMakePresets.policy.json` byte for byte, and write a
   `CMakePresets.json` that includes it and defines `docs` and `fuzz` with
   its packages' options ([PRE-3](../spec/presets.md#pre-3)).
4. Write its `vcpkg.json` with its packages' ports, test-only ones in a
   feature, named after the workspace ([DEP-1](../spec/dependencies.md#dep-1),
   [DEP-4](../spec/dependencies.md#dep-4)); add the same ports, features and
   overrides to the root manifest ([DEP-2](../spec/dependencies.md#dep-2));
   copy the root's `vcpkg-configuration.json`
   ([DEP-3](../spec/dependencies.md#dep-3)).
5. Add it in the root's `CMakeLists.txt` before the root's own packages
   ([LAY-11](../spec/layout.md#lay-11)), and its packages' options to the
   root's presets `docs` and `fuzz`.
6. Add its packages as for any package ([adding a package](adding-a-package.md)),
   using only packages of the same nested workspace
   ([LAY-13](../spec/layout.md#lay-13)).
7. Check: `cmake --workflow --preset ci` in `workspaces/<name>/`, and
   `cmake -P .github/scripts/check-layout.cmake` in the root. CI, the
   clang-tidy selection, the SBOM and the docs site find its packages by
   themselves.

## Extracting a nested workspace {#extracting}

`git subtree split` turns the history of `workspaces/<name>/` into a
history of its own in which that directory is the root. It reads the
repository and changes nothing in it: it keeps the commits that changed
the directory and rewrites each so that the directory's content lies at
the root. Message, author and date stay; the hashes are new, because
content and parents change.

1. **Split into a branch and push it** as the main branch of the new
   repository:

    ```bash
    git subtree split --prefix=workspaces/greet -b greet-export
    git push git@github.com:<owner>/greet.git greet-export:main
    ```

    Without `-b`, the command only prints the ID of the new tip. Run again
    after further commits, it extends the same branch *(tested with Git
    2.43)*. `git subtree push --prefix=workspaces/greet <repository> main`
    does both steps at once. `--rejoin` merges the split history back into
    the repository, so that the next split walks only the commits since
    then; the price is that `git log` shows every later commit twice.
    `--annotate='[greet] '` puts a prefix in front of each new message.
2. **Copy the repository-wide files** into the new repository
   ([above](#extraction)) and replace the names in them. The workspace's
   own `CMakeLists.txt`, presets, policy file, manifest and pin are
   already at its root.
3. **Remove the workspace from the original repository:** the directory,
   its `add_subdirectory()` in the root's `CMakeLists.txt`, its packages'
   options and targets in the root's presets, and the ports in the root
   manifest that only it requested ([DEP-2](../spec/dependencies.md#dep-2)).
   If a root package uses one of its packages, it comes back as a
   submodule in `external/<name>/` ([the container](#container)) or as a
   dependency from vcpkg.

On this repository, the split of `workspaces/greet` took less than a
second and kept all six commits that changed it, and the new repository
passed `cmake --workflow --preset ci` at its newest commit and at an older
one *(tested)*. That old commits build is what the rules buy: the
workspace was self-contained from its first commit, with its own
`CMakeLists.txt`, presets and manifest and no path outside itself
([LAY-14](../spec/layout.md#lay-14), [LAY-6](../spec/layout.md#lay-6),
[DEP-1](../spec/dependencies.md#dep-1)). Without that, the extracted
history is complete but does not build at the commits before the
workspace became self-contained.

**`git subtree split` or `git filter-repo`.** `split` takes exactly one
prefix, which is all a nested workspace needs. `git filter-repo`, a tool
of its own that this repository does not use, cuts once and rewrites the
clone it runs in, so it wants a fresh one;
`--subdirectory-filter workspaces/<name>/` makes the directory the root.
It is the tool when the code to extract lies in several directories
(`--path` more than once).

| | `git subtree split` | `git filter-repo` |
| --- | --- | --- |
| Works on | the repository itself, which it leaves unchanged | a fresh clone, which it rewrites |
| Paths | exactly one prefix | any number |
| Repeatable | yes, extends the same branch; with `--rejoin` incrementally | meant as a single cut |

Neither follows renames: they select by path, so what happened to the
code before it moved into the prefix is missing from the result. With
`git filter-repo`, the old path can be given as well.
