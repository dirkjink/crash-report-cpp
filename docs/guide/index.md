# Guide

The guide explains the rules of the [specification](../spec/index.md): why
they exist, what was tested, what the alternatives cost, and how to do
things step by step. It cites rules by their ID and does not restate them;
where the guide and the specification seem to differ, the specification
applies. Why a choice was made at the time is in the
[decision records](../decisions/0002-docs-structure.md).

The guide comes from the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical). Its code
excerpts show the template's example, a library that greets by name, under
the names of this project: `core/text.hpp`, `utility.hpp`, the function
`platform_name()` as the whole platform layer and the nested workspace
`greet` are not what you find here.

## By task

| Task | Read |
| --- | --- |
| Understand the layout and why it looks this way | [The structure explained](structure.md) |
| Add a source, a subdirectory or a package | [Adding code](adding-a-package.md) |
| Add a nested workspace, or move one out | [Nested workspaces](nested-workspaces.md) |
| Generate code from a schema or a language of our own | [Generated sources explained](generated-sources.md) |
| Write tests | [Testing](testing.md) |
| Write code | [The code conventions explained](code.md) |
| Write code for one platform, or add a platform | [Platform code explained](platform.md) |
| Pass clang-tidy, the sanitizers and the other checks | [Quality checks explained](quality.md) |
| Choose a source for a dependency | [External dependencies](dependencies.md) |
| Add or update a dependency through vcpkg | [vcpkg](vcpkg.md) |
| Add, update or remove a git submodule | [Git submodules](submodules.md) |
| Patch a library, or add one the registry lacks | [Overlay ports](overlay-ports.md) |
| Set up a machine | [vcpkg](vcpkg.md#setup), section "Setup on a new machine"; the tool versions: [toolset](../spec/toolset.md) |
| Run the checks locally | [Quality checks explained](quality.md#locally) |
| Change a tool version, keep the pins current | [Maintenance](maintenance.md) |
| Understand the workflows, the settings of `main` and the Scorecard findings | [The repository explained](repository.md) |
| Make or verify a release | [Releasing](releasing.md) |
| Work with an IDE | [IDEs](ides.md) |
| Know what is not solved or not tested | [Known limits](known-limits.md) |

