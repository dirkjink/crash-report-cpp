# 0005: Sources generated from an input

**Status:** accepted and implemented on 2026-12-21.

## Context

The template generated two headers, both at configure time: the export
header and `version.hpp`. For code generated during the build from a file
in the repository, such as a Protobuf schema or a file in a language of our
own, the rules said how the command is written (CMK-10), but not

- where the input lives: LAY-3 knew sources, `data/` for what is no source
  and `tools/` for scripts;
- how the output is kept apart: CMK-9 put every generated header into
  `<build>/<pkg>/`. A trial with `protoc` failed there in the preset
  `tidy`, with more than 200 findings in one header and its source;
- how a package runs a generator that is a package itself: CMK-13 asks for
  the export name, but a program package exports nothing (CMK-12);
- whether a generated source may be checked in: CMK-10 forbade it, while
  LAY-3 gave generators of such sources a place.

In a pull request that changed only an input, `tidy-changed.py` analyzed
nothing, against QA-4.

## Decision

- An input that is translated is a source and lives in `<pkg>/<pkg>/`
  (LAY-3).
- The output goes to `<build>/generated/`, at the path of its input, into a
  file set of its own (CMK-19). It is not checked in, unless the build
  cannot generate it (CMK-21).
- Every generated file is declared, and a generator of our own derives its
  names from the input's name (CMK-20).
- A generator that packages run is exported like a library (CMK-22).
- Generated code is not checked against our conventions (QA-12):
  `SKIP_LINTING` for its sources, a `SYSTEM` include directory for its
  headers.
- `tidy-changed.py` asks Ninja's build graph which generated headers depend
  on a changed file.

LAY-3, CMK-9, CMK-10 and CMK-16 keep their IDs: what they said about the
template's own files stays as it was, and they refer to the new rules for
the rest.

## Consequences

- `workspaces/greet/` has a third package, the generator `phrasec`, so that
  CI builds, installs and analyzes a generated source with every change.
- A project that generates headers during the build no longer builds them
  itself before `tidy-changed.py` runs; the script does.
- A project with such headers in `<build>/<pkg>/` moves them to
  `<build>/generated/`. The include lines stay the same.

## Rejected options

| Option | Reason |
| --- | --- |
| Output in `<build>/<pkg>/`, as CMK-9 had it | An include directory is `SYSTEM` as a whole: the generated headers would be analyzed, or `export.hpp` and `version.hpp` would not |
| Output in the source tree, ignored by git | LAY-15; a single file is found in two states, and switching branches leaves stale ones behind |
| Inputs in `proto/` or `schemas/` at the package root | A new directory for every kind of input, and a path that does not match the include |
| Leaving generated headers out through `HeaderFilterRegex` | It also matches below `greet/greet/` and in a checkout such as `widget/widget/`; excluding a directory needs `ExcludeHeaderFilterRegex`, which clang-tidy has only since 19 (TOOL-6: 17 or newer) |
| Finding the affected sources in `tidy-changed.py` by the name of the input | It misses the generator's own sources and what an input imports |
| Analyzing every file when an input changes | About an hour and a half in the largest project on this template |
