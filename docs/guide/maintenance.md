# Maintenance

How the workspace's tools and pins are kept current: tool versions,
Dependabot, the pins it does not move, and the template a project came
from. The supported versions are in the specification:
[toolset](../spec/toolset.md) (TOOL-1 to TOOL-7).

## Tool versions {#tool-versions}

*Supported* means that the workspace configures, builds, tests and
passes every check with that version
([TOOL-1](../spec/toolset.md#tool-1)); the *Tested* columns list the
versions that were run. A lower bound comes with what showed it: a test
that failed below it, or a documented fact where no test was possible.
CI runs one version of each tool, the one its workflows name; the other
versions in the tables were run by hand at the date the specification
gives.

Linux is the preferred platform ([TOOL-2](../spec/toolset.md#tool-2)) and
at present the only supported one: the presets use GCC and Clang flags, and
no job runs on another platform. Other platforms can be added
([platform guide](platform.md#adding-a-platform)).
IDE support comes from the vendors' documentation and is not tested here
([IDEs guide](ides.md#versions)).

**Changing a version.** Run every check of the
[quality guide](quality.md#locally) (the presets `ci`, `multi`, `dev`,
`shared`, `asan`, `tidy`, `docs`, `fuzz`, the formatting check and
`codespell`) and the standalone build against an installation with the
new version, then update the tables of the
[toolset](../spec/toolset.md). For Git, also run the recipes of the
[submodules guide](submodules.md#recipes) against a test server; for
vcpkg, the recipes of the [vcpkg guide](vcpkg.md#recipes). A version the
workflows name (a compiler of the matrix, `clang-tidy-20`, `gcov-13`)
changes there in the same pull request.

## Git {#git}

Recursive clones had a critical vulnerability (CVE-2024-32002), fixed
upstream in 2.39.4, 2.40.2, 2.41.1, 2.42.2, 2.43.4, 2.44.1 and 2.45.1.
Distributions backport such fixes without changing the upstream version
(Ubuntu 24.04: from package 1:2.43.0-1ubuntu7.1), so check the package
version, not only `git --version`
([TOOL-4](../spec/toolset.md#tool-4)). The source archive script needs
Git 2.19 because it uses `$displaypath` of `git submodule foreach`,
documented in 2.19 and not yet in 2.14; the versions in between were not
checked, and only 2.43 was tested. It also needs GNU tar for
`--concatenate` and `realpath -m` from GNU coreutils; Ubuntu, the tested
platform, ships both. Rules and recipes for submodules: the
[submodules guide](submodules.md).

## Dependabot {#dependabot}

`.github/dependabot.yml` proposes a pull request each week for:

- **the vcpkg registry baseline** in `vcpkg-configuration.json`, of the
  root and of every nested workspace, grouped into one pull request,
  because every workspace pins the same baseline
  ([DEP-3](../spec/dependencies.md#dep-3)). Should the pull requests come
  one per directory, the layout check fails them, and the pins are moved
  together by hand. The baseline is a commit of the registry's default
  branch, which Dependabot takes for older than any release tag; the
  configuration therefore ignores every tag up to the newest one older
  than the baseline. When the baseline moves past a newer tag by hand,
  raise that bound;
- **the actions** of the workflows and of the composite actions under
  `.github/actions/`, pinned by commit SHA. The steps of
  `github/codeql-action` (init, analyze, upload-sarif) come grouped in one
  pull request: merged one at a time, they ran in different versions, and
  CodeQL failed on `main` *(observed twice)*;
- **the Python tools**, pinned by hash: codespell
  (`.github/requirements.txt`), Zensical and MkDocs Material
  (`.github/docs-requirements.txt`, `.github/mkdocs-requirements.txt`).
  Pinning keeps a compromised release out; Dependabot keeps the pins from
  going stale. The docs requirements are generated with
  `pip-compile --generate-hashes`; the command is at the top of each
  file.

A Dependabot pull request runs every check like any other. Besides the
weekly updates, Dependabot's security updates open a pull request as
soon as an advisory affects a pinned action or Python tool
(`.github/scripts/configure-repository.sh` turns them on).

## Pins that Dependabot does not move {#pins}

- **Overlay ports** follow the baseline by hand
  ([DEP-34](../spec/dependencies.md#dep-34),
  [overlay ports guide](overlay-ports.md#maintenance)).
- **Submodules** are updated to a new release tag by hand
  ([DEP-15](../spec/dependencies.md#dep-15), recipe *Update* in the
  [submodules guide](submodules.md#recipes)).
- **Tools installed from the Ubuntu archive** in the workflows (compilers,
  clang-format, clang-tidy, Doxygen) follow the runner image; a new
  version is a version change as described [above](#tool-versions).

## Keeping up with the template {#template}

A project made from the template has no link back to it. Improvements to
the template reach a project by hand: compare the template's history
(`git log` on GitHub) with the project and take over what fits, as the
template itself was set up from an existing project.
