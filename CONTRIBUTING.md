# Contributing

Changes come as pull requests against `main`. The required checks are
the job "Build" of the Build workflow, which passes only if every job of
that workflow passes, apart from the dependency scan, and the jobs "Build
site" and "Build site (MkDocs)" of the Docs workflow. The macOS workflow is
not required, because GitHub's macOS runners can be unavailable for hours:
look at its result before merging.

**The rules** are those of the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical), summed up in
[CONVENTION.md](CONVENTION.md). Its [specification](https://dirkjink.github.io/cmake-canonical/spec/)
states them, each with an ID; cite a rule by its ID (`CODE-9`), not by a
section title.

**The reasons and procedures** are in the template's
[guide](https://dirkjink.github.io/cmake-canonical/guide/), by task. Adding a
source file, a directory or a package:
[adding code](https://dirkjink.github.io/cmake-canonical/guide/adding-a-package/).

**Before a pull request**, run at least:

```sh
cmake --workflow --preset ci                      # build and tests, warnings as errors
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
clang-format --dry-run --Werror $(git ls-files '*.hpp' '*.cpp' '*.cppm' '*.h' '*.c')   # clang-format 19 or newer
codespell
```

The pull request template lists what a reviewer checks. Every new test
carries a rationale block
([TEST-7](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-7)). A new or
changed rule goes into the template, not into this repository.

**Security problems** are not reported as issues: [SECURITY.md](SECURITY.md).
