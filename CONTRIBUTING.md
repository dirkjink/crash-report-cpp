# Contributing

Changes come as pull requests against `main`. The required checks are
the job "Build" of the Build workflow, which passes only if every job of
that workflow passes, apart from the dependency scan, and the jobs "Build
site" and "Build site (MkDocs)" of the Docs workflow.

**The rules** are in the specification, each with an ID and what enforces
it: [docs/spec/](docs/spec/index.md). Cite a rule by its ID (`CODE-9`),
not by a section title. The most important ones on one page:
[CONVENTION.md](CONVENTION.md). The rules for the code are in
[docs/spec/code.md](docs/spec/code.md) and
[docs/spec/quality.md](docs/spec/quality.md).

**The reasons and procedures** are in the guide, by task:
[docs/guide/](docs/guide/index.md). Adding a source file, a directory or a
package: [docs/guide/adding-a-package.md](docs/guide/adding-a-package.md).

**Before a pull request**, run at least:

```sh
cmake --workflow --preset ci                      # build and tests, warnings as errors
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
clang-format --dry-run --Werror $(git ls-files '*.hpp' '*.cpp' '*.cppm' '*.h' '*.c')   # clang-format 19 or newer
codespell
```

The pull request template lists what a reviewer checks. Every new test
carries a rationale block ([TEST-7](docs/spec/testing.md#test-7)); a rule
that a change sets up or moves goes into the specification, and
everywhere else cites its ID.

**Security problems** are not reported as issues: [SECURITY.md](SECURITY.md).
