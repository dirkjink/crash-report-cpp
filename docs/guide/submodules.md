# Git submodules

How this workspace builds code of other repositories from source as git
submodules: code of other projects under `third_party/`, repositories of
our own under `external/`. The rules are
[DEP-13 to DEP-23](../spec/dependencies.md#git-submodules); the
submodules themselves are listed in the
[register](../spec/dependencies.md#register).

A submodule is a reference from this repository to one commit of another.
The rules work on two levels: how git refers to the other repository, and
how CMake adds it to the build. The second decides whether the principles
of the [structure](structure.md#principles) still hold: self-contained
packages, the installation as the contract.

**Tests.** Every statement marked *(tested)* was verified with Git 2.43 and
CMake 4.4.5 on copies of this workspace
([toolset](../spec/toolset.md#build-tools)). The dependency was a test
repository `warny` with compiler warnings and clang-tidy findings in a
source and a header, on a local server reached through `file://` URLs. A
plain path does not work as a server URL for such tests: git then ignores
`--depth` ("--depth is ignored in local clones"), and `shallow` cannot be
checked.

## What the superproject stores {#gitlink}

For a submodule, git records a *gitlink*: a tree entry of mode `160000`
with a commit SHA, nothing else. The commit itself lives only in the
submodule's own repository. Every git command that does not explicitly
descend into submodules sees only that SHA:

| Situation | Without care | Covered by |
| --- | --- | --- |
| Clone without `--recurse-submodules`, new `git worktree` | `third_party/<name>` is empty | [Cloning](#clone), the check of [DEP-20](../spec/dependencies.md#dep-20), recipe *Worktree* |
| `git switch`, `git pull` | The old commit stays checked out and is built; only `git status` shows ` M third_party/<name>` | [Cloning](#clone), the warning of [DEP-20](../spec/dependencies.md#dep-20) |
| `git ls-files` | Lists the submodule's path only | Wanted: the formatting check skips third-party code |
| `git archive`, GitHub's download archives | The submodule is an empty directory | The check of [DEP-20](../spec/dependencies.md#dep-20), recipe *Source archive* |
| `git diff`, the diff of a pull request | `Subproject commit <old>` and `<new>`, no commits | Recipe *Update* |
| Merge of two branches with different pins | A submodule conflict, if the submodule is shallow | Recipe *Merge*, the warning of [DEP-20](../spec/dependencies.md#dep-20) |
| A repository cloned into `third_party/` or `external/` and committed | Not a submodule; clones stay empty without an error | [DEP-13](../spec/dependencies.md#dep-13) |

Each row was tested.

## Own repositories: `external/` {#external}

A repository of our own organization that this workspace uses at a
released version, but does not develop, goes to `external/<name>`, not to
`third_party/<name>`. The name follows the
[Pitchfork layout](https://github.com/vector-of-bool/pitchfork), whose
`external/` holds embedded projects that are "used by the project, but not
edited as part of the project"; P1204R0 says nothing about either
directory. Every rule applies to both directories; only this differs:

| | `third_party/<name>` | `external/<name>` |
| --- | --- | --- |
| Maintained by | another project | our organization, in its own repository |
| Conventions | the upstream style | the [code rules](../spec/code.md), checked by the CI of its own repository |
| Register, *License* | the upstream license | the license of the own repository |
| URL ([DEP-16](../spec/dependencies.md#dep-16)) | usually absolute, HTTPS | usually relative: same server |
| A fix ([DEP-19](../spec/dependencies.md#dep-19)) | upstream, or into a fork | in its own repository, then an update here |

**Not a submodule: a repository developed together with this one**
([DEP-14](../spec/dependencies.md#dep-14)). If changes regularly go into
both repositories at once, the other one is not an external dependency but
a package of this workspace. As a submodule, each of these changes means a
commit and push there and a pin update here, and
[DEP-19](../spec/dependencies.md#dep-19) forbids changing it here at all.
Move such a package into this repository next to the others
(`lib<name>/`), or give it releases and use it from `external/`.

## The git level

The entry in `.gitmodules`:

```ini
[submodule "third_party/warny"]
	path = third_party/warny
	url = ../warny.git
	shallow = true
```

### One directory per dependency {#directories}

[DEP-13](../spec/dependencies.md#dep-13): the workspace builds exactly
one version of each dependency, and no package needs to know the path
([DEP-7](../spec/dependencies.md#dep-7)). A repository cloned into
`third_party/` and committed becomes a gitlink without an entry in
`.gitmodules`: git only warns ("adding embedded git repository"), and a
clone with `--recurse-submodules` leaves its directory empty and still
exits with 0 *(tested)*. `.github/scripts/check-gitlinks.sh` compares the
gitlinks with `.gitmodules` and fails the build check on a gitlink without
an entry, an entry without a URL and an entry without a gitlink *(each
tested)*.

### Pinning {#pin}

[DEP-15](../spec/dependencies.md#dep-15): the superproject records a
commit SHA anyway; `branch` only matters for
`git submodule update --remote`, which would move the version without a
review. Tagged commits also keep [shallow clones](#shallow) working with
every server.

### URLs {#url}

[DEP-16](../spec/dependencies.md#dep-16): git resolves a relative URL
against the superproject's own remote *(tested)*, so forks, mirrors and
SSH or HTTPS clones need no change to `.gitmodules`.

### Shallow clones {#shallow}

[DEP-17](../spec/dependencies.md#dep-17): a clone fetches the pinned
commit only, at depth 1 *(tested, also with a pin that is neither the
first commit nor the branch tip)*. This relies on the release tag of
[DEP-15](../spec/dependencies.md#dep-15): a server always hands out the
commit a tag points to, lightweight or annotated *(both tested with
protocol v0)*. An untagged pin fails with servers that speak only git
protocol v0 ("Server does not allow request for unadvertised object") and
leaves the submodule at the branch tip *(tested)*; with protocol v2 the
clone works, but at depth 2.

*Price:* the submodule holds a single commit and no history.
`git diff --submodule=log` then lists the old pin as removed instead of
the commits added since, and a merge of two branches with different pins
stops with a submodule conflict even when one pin descends from the other
*(both tested)*. With the full history, git lists the commits and takes
the descending pin itself. Whoever updates or merges therefore fetches the
history first (recipes *Update* and *Merge*); clones and CI stay shallow.

### Cloning and switching {#clone}

Clone with `git clone --recurse-submodules`, and once per clone run
`git config submodule.recurse true`, so that `git pull`, `git switch` and
other commands that change the work tree also move the submodules to the
recorded commit *(both tested)*. Otherwise `third_party/<name>` stays
empty after a clone, and the configure step stops with the message of
[DEP-20](../spec/dependencies.md#dep-20) *(tested)*. After a switch, the
old commit stays checked out and is built; only `git status` shows
` M third_party/<name>` *(tested)*. Two cases stay manual: a new
`git worktree` needs `git submodule update --init --recursive`, and so
does a merge in which git fast-forwards the pin, even with
`submodule.recurse`.

CI checks out with submodules
([DEP-18](../spec/dependencies.md#dep-18)): together with the first
submodule, add `submodules: recursive` to each `actions/checkout` step in
`.github/workflows/` that configures or archives the workspace.

### No changes inside {#no-changes}

[DEP-19](../spec/dependencies.md#dep-19): the superproject records only
a commit; local changes inside the submodule would be lost on the next
update. With `ignore` unset, they show up in `git status` as
`m third_party/<name>` *(tested)*.

## The CMake level

### Adding a submodule to the build {#root}

Only the workspace root adds a submodule, before the packages
([DEP-20](../spec/dependencies.md#dep-20)):

```cmake
# Once for all submodules: "+" in front means checked out at another
# commit than this checkout records, "U" a merge conflict. A warning, not
# an error: during an update (docs/guide/submodules.md) that is intended.
find_package(Git QUIET)
if(Git_FOUND AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/.git)
  execute_process(COMMAND ${GIT_EXECUTABLE} submodule status --recursive
                  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
                  OUTPUT_VARIABLE submodule_status ERROR_QUIET)
  if(submodule_status MATCHES "(^|\n)[+U]")
    message(WARNING "A submodule is not at the recorded commit:\n"
                    "${submodule_status}Unless you are updating it, run: "
                    "git submodule update --init --recursive")
  endif()
endif()
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/warny/CMakeLists.txt)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/.git)
    message(FATAL_ERROR "Submodule third_party/warny is missing. "
                        "Run: git submodule update --init --recursive")
  else()
    message(FATAL_ERROR "third_party/warny is empty: this source tree is no git "
                        "checkout but an archive made without submodules. Use "
                        "a clone or a complete archive (docs/guide/submodules.md).")
  endif()
endif()
block()
  set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)
  set(CMAKE_CXX_CLANG_TIDY "")
  string(APPEND CMAKE_CXX_FLAGS " -w")
  add_subdirectory(third_party/warny EXCLUDE_FROM_ALL SYSTEM)
endblock()
if(NOT TARGET warny::warny)  # only if the dependency defines no such alias
  add_library(warny::warny ALIAS warny)
endif()
```

*Why, line by line (each tested with a dependency that warns in its
sources and headers):*

- The warning: configuring builds what is checked out, not what the commit
  records; after `git switch` without `submodule.recurse`, a submodule
  moved by hand or a merge conflict, that is a different commit *(each
  tested)*. It only reports and changes nothing: a configure step that ran
  `git submodule update` would silently undo an update before `git add`
  *(tested)*. It needs no network, but it runs only when CMake configures,
  not on every build: a switch alone does not configure again *(tested)*.
  `submodule.recurse` ([Cloning](#clone)) stays the actual fix.
- The check for a missing submodule: `.git`, a directory in a clone and a
  file in a worktree, tells a checkout without submodules from a source
  archive made without them, where `git submodule update` cannot help
  *(all three tested)*.
- The `block()` is that of [DEP-9](../spec/dependencies.md#dep-9),
  explained in the [dependencies guide](dependencies.md#source-builds):
  `ci` with `-Werror` and `tidy` pass, and `asan` still compiles the
  dependency with `-fsanitize`.
- `SYSTEM`: its headers are system headers for our targets, so neither the
  compiler nor clang-tidy reports findings in them while compiling our
  code; without it, `tidy` fails on a header of the dependency.
- `EXCLUDE_FROM_ALL`: it is built only when a target links it, and its
  install rules are not part of the workspace install ([Installing](#install)).
- The alias: the export name of
  [DEP-7](../spec/dependencies.md#dep-7), created only if the dependency
  defines none. It also works for a target from another directory, and the
  headers stay system headers.

### Installing {#install}

[DEP-21](../spec/dependencies.md#dep-21): the dependency is installed
separately, into the same prefix:

```sh
cmake --install build/ci --prefix /opt/crash_report
cmake --install build/ci/third_party/warny --prefix /opt/crash_report
```

`EXCLUDE_FROM_ALL` keeps it out of the workspace install; without the
second command, `find_package(libcrash_report)` against that prefix fails at
`find_dependency(warny)`; with it, the functional tests against the
installation pass *(tested)*.

## The workspace's tools {#tools}

This workspace does not check `third_party/` and `external/` against
its [code rules](../spec/code.md)
([DEP-22](../spec/dependencies.md#dep-22)): code that is not edited here
must not fail this build when a new compiler warns about it. Foreign code
keeps its upstream style; our own code is checked by the CI of its own
repository. Compiler warnings and clang-tidy skip both directories (the
`block()` of [DEP-9](../spec/dependencies.md#dep-9)), codespell through
the `skip` entries of `.codespellrc` (without them, it reports British
spellings in the foreign code), and the formatting check because
`git ls-files` does not list files inside submodules *(all tested)*. The
test rationale check (`generate-test-catalog.py`) and `tidy-changed.py`
skip both directories through their own lists. Sanitizers still instrument
the code there: the `asan` preset compiles its sources with `-fsanitize`
*(tested)*.

## The register {#register}

The [register](../spec/dependencies.md#register) lists path, version,
commit SHA, license, upstream URL and the linking packages of every
submodule ([DEP-23](../spec/dependencies.md#dep-23)). `git submodule
status` shows commit and tag, but neither the license nor where the
dependency is used; the column of linking packages shows where
[DEP-11](../spec/dependencies.md#dep-11) applies. A dependency that brings
submodules of its own is listed with them, because their licenses apply
as well.

## Source archives {#source-archive}

`git archive`, and with it GitHub's download archives, leaves each
submodule an empty directory. `.github/scripts/source-archive.sh` archives
the superproject and every submodule at its recorded commit under one
prefix (`git archive` of each, appended with `tar --concatenate`), and
stops if a submodule is missing or at another commit. The archive is
reproducible, and `cmake --workflow --preset ci` passes from it *(both
tested)*. Without submodules, its bytes equal those of `git archive`
*(tested)*. The release workflow builds its source archive this way
([releasing guide](releasing.md)).

## Git version {#git-version}

`shallow` in `.gitmodules` exists since Git 2.10, `submodule.recurse`
since 2.14 (according to the release notes, not tested). The patch level
matters more: recursive clones had a critical vulnerability
(CVE-2024-32002), whose fix distributions backport without changing the
upstream version. [toolset](../spec/toolset.md) therefore gives the package
version.

## Recipes {#recipes}

Each recipe was run against a test server with Git 2.43
([toolset](../spec/toolset.md#build-tools)). Update the
[register](../spec/dependencies.md#register) in the same commit. For
`external/<name>`, use that path; nothing else changes.

**Add** (`../warny.git` resolves against this repository's `origin`):

```sh
git submodule add ../warny.git third_party/warny
git -C third_party/warny checkout --detach v1.2.0
git config --file .gitmodules submodule.third_party/warny.shallow true
git add .gitmodules third_party/warny
git commit -m "build: add warny v1.2.0 as submodule"
```

**Update.** A shallow submodule has neither the new tag nor the history
between the pins. `--depth=2147483647` fetches the whole history; unlike
`--unshallow`, it also works when the history is already complete
*(tested)*. The commit message carries the commits since the old pin,
because the diff of a pull request shows only the two SHAs:

```sh
git -C third_party/warny fetch --depth=2147483647 origin tag v1.3.0
git -C third_party/warny checkout --detach v1.3.0
git add third_party/warny
git commit -m "build: update warny to v1.3.0" \
  -m "$(git diff --cached --submodule=log third_party/warny)"
```

**Merge** of two branches that pin different commits. With the history,
git takes the pin that descends from the other ("Fast-forwarding
submodule"), but even with `submodule.recurse` the work tree keeps the old
commit until `git submodule update` *(tested)*:

```sh
git -C third_party/warny fetch --depth=2147483647 origin
git merge <branch>
git submodule update --init --recursive
```

If the merge has already stopped with a submodule conflict, or neither pin
descends from the other, check out the wanted tag and mark it resolved
*(tested)*:

```sh
git -C third_party/warny fetch --depth=2147483647 origin tag v1.3.0
git -C third_party/warny checkout --detach v1.3.0
git add third_party/warny
git commit --no-edit
```

**Remove** (`git rm` also removes the section from `.gitmodules`):

```sh
git rm third_party/warny
rm -rf .git/modules/third_party/warny
git commit -m "build: remove warny"
```

**Clone:**

```sh
git clone --recurse-submodules <url>
git config submodule.recurse true
```

**Worktree** (a new worktree has no submodules; the check of
[DEP-20](../spec/dependencies.md#dep-20) reports it, *tested*):

```sh
git worktree add ../crash_report-fix fix-branch
git -C ../crash_report-fix submodule update --init --recursive
```

**Source archive** ([above](#source-archive)):

```sh
.github/scripts/source-archive.sh crash_report-0.1.0 crash_report-0.1.0.tar.gz
```
