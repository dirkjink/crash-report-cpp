# 0004: An area of its own for platform code

**Status:** accepted and implemented on 2026-12-21. Amends decision
record [0002](0002-docs-structure.md), D2 (the areas) and D6 (the target
structure). The header, first `build_config.hpp`, was renamed
`platform_config.hpp` the same day and also recognizes macOS and Windows;
PLAT-4 and PLAT-6 were changed in place, as no project used them yet.

## Context

Code that depends on the build target was covered in pieces. `libcrash_report`
chooses between `posix/` and `generic/` with the cache variable
`LIBCRASH_REPORT_PLATFORM`, but that switch was an example in the structure
guide, with no rule. How a conditionally added directory is built is
CMK-11, the POSIX feature macro and the fallback of a compiler builtin
are in CODE-2, and the supported platforms are TOOL-2. Where a file
cannot be split by platform, nothing governed the `#if` that remains,
although its usual forms fail silently: a mistyped flag or a forgotten
include compiles and takes the wrong branch.

The first draft of the platform configuration header put its rules into the
code area. They would have joined the switch and the directories, which
are CMake, and their tests, in a third place; a reader who wants to write
code for one platform, or to add a platform, would still have found no
page for it.

## Decision

A specification area **Platform code**, prefix `PLAT`, in
`docs/spec/platform.md`, explained in `docs/guide/platform.md`. It covers:

- the platform directories (PLAT-1), the switch `<PKG>_PLATFORM` between
  them (PLAT-2), and the declaration in `private/` with one definition and
  one unit test per directory (PLAT-3): the template's practice, now
  rules;
- the platform configuration header, `<pkg>/<pkg>/private/platform_config.hpp`,
  the only file that tests the macros a compiler or platform predefines
  (PLAT-4), its flags, read through `<PKG>_IS()` so that a mistake does
  not compile (PLAT-5), and its tests (PLAT-6);
- in the guide, the procedure for adding a platform.

The area cites and does not take over:

- TOOL-2: which platforms are supported is a property of the toolset;
- CMK-11: how a conditionally added subdirectory is built is CMake;
- CODE-2: its POSIX feature macro and builtin fallback belong to the
  topic, but moving them would withdraw CODE-2 and give the rest a new ID
  (D2 of 0002). That is left to a decision of its own.

The area is registered where the documentation lists its areas: the table
of `docs/spec/index.md`, which the documentation check reads, the
navigation in `mkdocs.yml`, the guide's index, and a section of
`CONVENTION.md`.

## Consequences

- `docs/spec/code.md` and the code guide point to the area for code that
  depends on the build target.
- The layout checker reports PLAT-4 and PLAT-5; the compiler stops at a
  mistyped flag or a missing include (PLAT-5); `libcrash_report` carries the
  header and its tests as the example (PLAT-6).
- A project made from the template inherits the area. One that does not
  branch on the build target removes the header and its tests
  (`docs/guide/migration.md`); the rules stay, since they apply only to
  code that does.

## Rejected options

| Option | Reason |
| --- | --- |
| The rules in the code area | The switch and the directories are CMake and the tests are testing: the topic would stay split over three areas, without a page of its own |
| The rules in the CMake area | The header and its flags are C and C++ code |
| Taking over TOOL-2 | Which platforms are supported belongs with the tool versions they are tested with |
| Taking over CODE-2's platform sentences now | It withdraws CODE-2 for two sentences; a decision of its own can do that with the rest of CODE-2 in view |
