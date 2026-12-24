# The code conventions explained

Why the C and C++ code of this workspace looks the way it does. The rules
are in the specification: [code](../spec/code.md) (CODE-1 to CODE-38) and,
for warnings, static analysis and spelling, [quality](../spec/quality.md);
how the checks work is in the [quality guide](quality.md). Code that
depends on the build target, and the platform configuration header, are
explained in the [platform guide](platform.md). Statements
marked *(tested)* were verified on this workspace with the tool versions
of [toolset](../spec/toolset.md).

## How the conventions were chosen {#decisions}

1. **Where a measured majority exists, follow it.** Survey data is cited
   where it exists (JetBrains Developer Ecosystem Survey 2025, see
   [References](#references)).
2. **Where practice is split, follow the standard library and the C++
   Core Guidelines.** Every C++ program reads `std::` code all day;
   looking like it costs nothing and surprises nobody.
3. **Everything mechanical is enforced by tools.** Formatting by
   clang-format, naming and most language rules by clang-tidy. Reviews
   discuss design, not whitespace.

## Principles {#principles}

- **Consistency inside a package beats any individual rule.** Code
  imported from elsewhere keeps its own style (Core Guidelines NL.8;
  [DEP-22](../spec/dependencies.md#dep-22)): mixed styles in one file cost
  more reading time than any single style choice saves.
- **The formatter is always right** ([CODE-12](../spec/code.md#code-12)).
  Formatting debates end when a tool decides, and diffs stay minimal.
- **Every deviation carries its reason in the code**
  ([QA-5](../spec/quality.md#qa-5)): a bare suppression is
  indistinguishable from a forgotten bug.

## Language standards {#standards}

**Why C++20** ([CODE-1](../spec/code.md#code-1)): in 2025, 43 % of C++
developers regularly used C++17, 34 % C++20 and 21 % C++23. C++20 is the
newest standard in broad use and brings concepts, ranges, `std::span` and
modules. C++23 features (for example `std::expected`) can be used once
every supported compiler ([toolset](../spec/toolset.md#compilers))
implements them.

**Why C17:** C99 (42 %) and C11 (36 %) dominate C practice; C17 is C11
plus defect fixes and is supported by every compiler we use. It gives
`_Static_assert`, `_Alignas` and `<stdatomic.h>` over C99.

**Why no GNU extensions** ([CODE-2](../spec/code.md#code-2),
[PRE-5](../spec/presets.md#pre-5)): code that compiles with `-std=c++20`
compiles with every conforming compiler; with extensions off, the
compiler gets `-std=c++20`, not `-std=gnu++20` *(tested)*. POSIX APIs in C
then need their feature macro, set per target. At present the
template supports only Linux with GCC and Clang
([toolset](../spec/toolset.md#tool-2)); a
builtin with a fallback keeps another compiler possible. MSVC would need
`/W4 /permissive-` in presets of its own.

## Files {#files}

| Rule | Why |
| --- | --- |
| Extensions `.hpp`, `.cpp`, `.test.cpp`; `.h` and `.c` for C ([CODE-3](../spec/code.md#code-3)) | P1204R0 convention; `.h` signals "C or C-compatible" |
| Module interface units end in `.cppm`, not in P1204R0's `.mpp` | CLion reads module information only from `.ixx`, `.cppm` and `.mxx` files; CMake recognizes `.cppm`, and [GCC 14 and Clang 18](../spec/toolset.md#compilers) build and test such a module *(tested)* |
| File names `lower_case` with `_` ([CODE-4](../spec/code.md#code-4)) | Matches identifiers; no case clashes on case-insensitive file systems |
| `#pragma once` ([CODE-5](../spec/code.md#code-5)) | Supported by GCC, Clang and MSVC; no guard names that can collide |
| Self-contained headers ([CODE-6](../spec/code.md#code-6)) | Include order must never matter |
| Include what you use ([CODE-8](../spec/code.md#code-8)), checked by `misc-include-cleaner` *(tested)* | Removing an include elsewhere must not break this file |
| `<>` with the package prefix ([CODE-9](../spec/code.md#code-9)) | `""` falls back to system paths and can pick up a foreign header (P1204R0) |
| No `using namespace` in headers ([CODE-7](../spec/code.md#code-7)) | It leaks into every file that includes the header |
| `extern "C"` guards ([CODE-11](../spec/code.md#code-11)) *(tested)* | C++ name mangling otherwise breaks linking |

## Include order {#include-order}

The own header comes first ([CODE-10](../spec/code.md#code-10)), which
proves that it is self-contained. That is the one place of the order that
matters; the order of the other groups, from near to far (LLVM, Lakos),
is a convention, as is Google's opposite one.

clang-format sorts and groups the includes (`IncludeBlocks: Regroup`), so
the format check enforces the order and no review has to *(tested: with
the includes of six sources shuffled, clang-format 19 to 22 restored
each)*:

- **The own header** is found by its name: `libcrash_report.cpp`,
  `libcrash_report.test.cpp` and `text.fuzz.cpp` include it as
  `<…/libcrash_report.hpp>` and `<…/text.hpp>` (`IncludeIsMainRegex: "$"`,
  `MainIncludeChar: AngleBracket`, since clang-format 19). Not by its
  directory: a header of another package with the file's name would be
  taken for its own, so a library's main header is named like the
  package ([structure guide](structure.md#package-layout)).
- **The headers of the same package** are known only to the package: its
  `.clang-format` repeats the workspace's list with its own prefix as
  priority 1 (a child's `IncludeCategories` replaces the parent's); the
  layout checker fails a package without it
  ([CODE-38](../spec/code.md#code-38)). The workspace's own list,
  without that entry, keeps the other groups apart for a package that
  lacks its file.
- **The standard library** is every `<name>` without an extension, **C and
  system headers** are `<name.h>` and `<sys/…>`, `<arpa/…>`, `<net/…>`,
  `<netinet/…>`, `<linux/…>`; the rest are other packages and third-party
  libraries.
- **A header that must come before another one** (`<winsock2.h>` before
  `<windows.h>`, both before `<ole2.h>`) gets a category of its own with
  the `Priority` of its group and a lower `SortPriority`: it stays in the
  group and sorts first. A lower `Priority` would give it a group of its
  own, with a blank line *(tested with clang-format 20)*.

**What the patterns do not know.** The template's list knows only its own
dependencies. A project adds a category for each header it puts in the
wrong group:

- **Third-party headers without a directory of their own** (`<png.h>`,
  `<lunasvg.h>`, `<hb.h>`) look like C headers and land among the system
  headers: a category with priority 2 above the system pattern.
- **Platform headers in a directory** (`<X11/Xlib.h>`, `<AppKit/AppKit.h>`)
  look like third-party ones: their directories join the system pattern.
  For X11 the place matters: Xlib defines `Bool`, `Status` and `None` as
  macros, so it must come after every other header.

**The list in a package's `.clang-format` inherits field by field.** With
`BasedOnStyle: InheritParentConfig`, a category of the package's list
takes every field it does not set from the workspace's category at the
same position: a `SortPriority` the workspace's list sets for its second
entry lands on the package's second entry, whatever that is, and its
headers sort into another group *(tested with clang-format 20)*. Once
one entry of the list sets `SortPriority`, set it on every entry, in the
workspace's file and in every package's.

**Between `#if` or `#define` lines** clang-format sorts each section on
its own and moves nothing across them, and no check reports a section
that is out of order. Keep the unconditional includes in the first
section; after it come the conditional ones and the headers that need a
definition first (`NOMINMAX` and `WIN32_LEAN_AND_MEAN` before
`<windows.h>`).

## Formatting {#formatting}

`.clang-format` in the workspace root defines the formatting
([CODE-12](../spec/code.md#code-12)): the Google preset with a few
changes. `.editorconfig` sets editors up the same way before the
formatter runs (indentation, UTF-8, LF, final newline), and for the files
clang-format does not touch. In practice:

- 2 spaces indentation, no tabs, 80 columns;
- opening braces on the same line (functions, classes, control
  statements);
- braces around every `if`, `else`, `for` and `while` body, inserted by
  the formatter;
- `T* p` and `T& r` in C++, `T *p` in C packages;
- namespace bodies are not indented; the closing brace gets
  `// namespace name`;
- a preprocessor directive inside `#if` is indented after the `#`
  (`#  define`), the `#` stays in the first column.

**Why the Google preset:** the Google C++ Style Guide is the most
followed named guideline (31 % of C++ developers in 2025), and
ClangFormat is the most used code-quality tool (29 %). Its preset is
therefore the closest thing to a measured majority layout.

**What `.clang-format` changes, and why:**

| Option | Google | Here | Why |
| --- | --- | --- | --- |
| `DerivePointerAlignment` | `true` | `false` | One rule for all files instead of a per-file guess; `T*` as in Core Guidelines NL.18 |
| `IncludeCategories`, `IncludeIsMainRegex`, `MainIncludeChar` | Google's own list | the groups of CODE-10 | Google sorts the standard library before other libraries and finds an own header only among `""` includes ([include order](#include-order)) |
| `IndentPPDirectives` | `None` | `AfterHash` | Nested `#if`, `#define` and `#include` lines show which branch they belong to, as indented code does; a header that tests the build target is a stack of such branches (`private/platform_config.hpp`, [platform guide](platform.md#platform-config)). The `#` stays in the first column, as the Google C++ Style Guide asks of every directive, and `grep '^#'` still finds them all; `BeforeHash` would indent the `#` itself *(tested: only that header and the layout checker's fixtures change)* |
| `InsertBraces` | `false` | `true` | A body without braces invites the "second statement" bug (SEI CERT EXP19-C); the formatter adds them, so the rule costs nothing |
| `PointerAlignment` (C only) | `Left` | `Right` | `char *p` is how C is written (K&R, Linux kernel, POSIX); set in the C package's own `.clang-format`, which inherits the rest (`BasedOnStyle: InheritParentConfig`) *(tested)* |

## Naming {#naming}

Naming is where practice is most divided: Google uses `PascalCase`
functions and `kConstant`, LLVM and Qt use `camelBack` functions, the
standard library and Boost use `snake_case`. No survey measures naming
directly. The table of [CODE-13](../spec/code.md#code-13) follows the
standard library for everything except types, which are capitalized as
the Core Guidelines recommend (NL.10, NL.17).

User code sits next to `std::` calls on every line; functions and
variables that look like the standard library read as one language.
Capitalized types stay distinguishable from standard types (`TextBuffer`
and `std::string`). `readability-identifier-naming` in `.clang-tidy`
checks the table; it flagged all 13 deliberately wrong names in a test
file *(tested)*.

Where Google differs, for comparison:

| Entity | Here | Google |
| --- | --- | --- |
| Internal namespace | `details` (`crash_report::details`) | `internal_<file>`, e.g. `gshoe::internal_widget` |
| Function, method | `pick_name()` | `PickName()` |
| Enumerator | `Color::dark_red` (like `std::errc::invalid_argument`) | `kDarkRed` |
| Constant | `max_items` (like `std::dynamic_extent`) | `kMaxItems` |

Reserved names ([CODE-21](../spec/code.md#code-21)): identifiers that
begin with `_` and a capital letter or contain `__` belong to the
implementation. A name grows with its scope: `i` in a three-line loop,
`pending_requests` for a member (NL.7).

## Namespaces and directories {#namespaces}

The rules run from namespace to directory: every namespace has one place
in the tree, but not every directory opens a namespace. No tool checks
them; they are review rules.

- **The package namespace** ([CODE-14](../spec/code.md#code-14)): P1204R0
  asks that a library's namespaces, public and implementation detail,
  start with the library name without the `lib` prefix.
- **One nested level, in the directory of the same name**
  ([CODE-15](../spec/code.md#code-15)): the include then shows where a
  declaration lives (`crash_report::core` in `<libcrash_report/core/text.hpp>`). One
  level is the limit because unqualified lookup searches every enclosing
  namespace, so each level adds names that a later header can capture
  (Abseil, Tip of the Week #130).
- **Directories that only sort open no namespace**
  ([CODE-16](../spec/code.md#code-16)): they separate by visibility or
  platform, not by API. `private` cannot be mirrored anyway: it is a
  keyword, and `namespace crash_report::private` does not compile *(tested)*.
  P1204R0 names the `details/` and `private/` directories
  ([LAY-4](../spec/layout.md#lay-4)), but no namespace for them; the
  namespace `details` is this convention's choice.
- **`details` and `extension` below an area**
  ([CODE-17](../spec/code.md#code-17)), in a library with several areas:
  `crash_report::core::details` holds the internals of `crash_report::core`, in
  `libcrash_report/core/details/` and `libcrash_report/core/private/`; it is no API, as
  `crash_report::details` is not. `crash_report::core::extension` holds the API for
  those who **implement** instead of call: the abstract interfaces of a
  backend, a platform or a plugin. Its headers are public and documented,
  and it may get a weaker stability promise than the rest of the API,
  which the package then states. One `details` for a library with a dozen
  areas would mix their internals in one namespace, and interfaces meant
  to be implemented would look no different from those meant to be
  called. Two fixed names keep the captures of nested levels predictable.
  Relative lookup stops at the nearer namespace of the same name: inside
  `crash_report::core`, `details::helper()` finds `crash_report::core::details` and does
  not go on to `crash_report::details::helper()`. GCC and Clang stop with "no
  member named 'helper' in namespace 'crash_report::core::details'" *(tested)*;
  only a function with the same name and a matching signature in the
  nearer namespace would be called silently instead. Hence the fully
  qualified name for another area's `details`.
- **No well-known names** ([CODE-18](../spec/code.md#code-18)): inside
  `crash_report`, unqualified `testing::` finds `crash_report::testing` first and stops
  there *(tested)* (Google C++ Style Guide, Namespace Names).
- **Programs have a namespace of their own**
  ([CODE-19](../spec/code.md#code-19)): P1204R0 would allow `crash_report`, but
  a function that the program and a shared library both define in one
  namespace silently replaces the library's own: in the test, the
  library's `greet()` called the program's `crash_report::helper()`. A static
  build stops with "multiple definition" instead *(both tested)*.

## C names {#c-names}

C has no namespaces; every external name shares one global space with
every library linked in, hence the package prefix
([CODE-20](../spec/code.md#code-20)). POSIX reserves names ending in
`_t`. C enumerators live in the global scope like macros, and `UPPER_CASE`
is how C libraries and POSIX spell constants. A C package's `.clang-tidy`
inherits the workspace's (`InheritParentConfig: true`) and switches the
naming options for structs, unions, enums and typedefs to `lower_case`
and for enumerators to `UPPER_CASE` *(tested)*.

## C++ language rules {#cpp-rules}

Rules with a Core Guidelines ID are checked by clang-tidy's
`cppcoreguidelines-*`, `modernize-*`, `bugprone-*` or `performance-*`
checks where such a check exists; the rest is review.

- **RAII** ([CODE-22](../spec/code.md#code-22)): a destructor runs on every
  exit path, exceptions included.
- **Rule of zero** ([CODE-23](../spec/code.md#code-23)): the
  compiler-generated operations are correct and stay correct when members
  change.
- **Views** ([CODE-24](../spec/code.md#code-24)): the size travels with
  the pointer, and `cppcoreguidelines-pro-bounds-*` stops flagging every
  index *(tested: the template's `argv` handling uses `std::span`)*.
- **Literals** ([CODE-27](../spec/code.md#code-27)): the clang-tidy
  magic-number checks are off because they also flag obvious values such
  as `2` in `x / 2`; ES.45 is applied in review.
- **Errors** ([CODE-28](../spec/code.md#code-28)): expected failure with a
  reason becomes `std::expected` once C++23 is available. Move operations
  are `noexcept` because standard containers fall back to copying if
  moving might throw.
- **Threads** ([CODE-29](../spec/code.md#code-29)): `std::jthread` joins
  in its destructor, so a forgotten `join()` cannot terminate the program.

## Exports {#exports}

A library builds with hidden visibility ([CMK-8](../spec/cmake.md#cmk-8)),
so only symbols marked with its export macro (`LIBCRASH_REPORT_EXPORT` from
`<libcrash_report/export.hpp>`) are ABI ([CODE-25](../spec/code.md#code-25)):
`LIBCRASH_REPORT_EXPORT std::string greet(...);` for a function,
`class LIBCRASH_REPORT_EXPORT Parser` for a class as a whole. A polymorphic class
is marked so that its vtable and type information come from the library
alone; with libstdc++, `dynamic_cast` and `catch` still work across the
boundary without the mark *(tested)*, but that depends on the standard
library. A missing mark shows only in a shared build: the preset `shared`
links the functional tests against the shared library *(tested;
[known limits](known-limits.md))*.

## C language rules {#c-rules}

- **Owner and release function** ([CODE-30](../spec/code.md#code-30)):
  memory crosses module boundaries only with a documented owner.
- **No variable-length arrays** ([CODE-32](../spec/code.md#code-32)): the
  stack size is unchecked, and VLAs are optional since C11. GCC and Clang
  warn about them with `-Wvla`, which is among the warning flags of every
  preset ([QA-1](../spec/quality.md#qa-1)). The template has no C
  package, so the presets set no `CMAKE_C_FLAGS` yet; the first C package
  adds them ([quality guide](quality.md#warnings)), and from then on `ci`
  stops at a VLA.
- **`bool`** from `<stdbool.h>` ([CODE-33](../spec/code.md#code-33)) is a
  keyword since C23.

## Comments and documentation {#comments}

**US English** ([CODE-34](../spec/code.md#code-34)): the C and C++
standards and the standard library already spell this way
(`std::initializer_list`, "undefined behavior"); a code base that mixes
both spellings cannot be searched reliably.

**Comments say why** ([CODE-35](../spec/code.md#code-35)), NL.1 and NL.2.
`///` comments are Doxygen-compatible.

**TODOs** ([CODE-37](../spec/code.md#code-37)): a TODO without a reference
or a concrete next step is not accepted.

## Spelling {#spelling}

codespell ([2.3 or newer](../spec/toolset.md#code-quality-tools)) checks every
file with the workspace's `.codespellrc`
([QA-8](../spec/quality.md#qa-8)). It flags British spellings in
comments, documentation and standalone identifiers (`colour`), <!-- codespell:ignore colour -->
but not inside compound identifiers such as `text_colour` or `textColour`
*(tested)*; those remain a review item. What `.codespellrc` sets, and
why:

- the dictionaries `clear`, `rare` and `en-GB_to_en-US`: misspellings,
  rare words that are usually misspellings, and British spellings;
- `check-hidden`: codespell skips dot files such as `.clang-tidy`
  otherwise *(tested)*;
- `skip`: `./third_party`, because third-party code keeps its upstream
  spelling and codespell does not stop at submodule boundaries
  *(tested)*; `./external`, because its own repository checks it
  *(tested)*; `./site`, the locally built docs site, whose bundled
  JavaScript is not ours; and the build and cache directories;
- `ignore-words-list = intoto`: the file suffix of in-toto attestations,
  the format of the SLSA provenance ([releasing guide](releasing.md)).

## API reference {#api-reference}

Doxygen (target `<pkg>_api_docs`, preset `docs`,
[CMK-16](../spec/cmake.md#cmk-16)) fails on an undocumented element, and
on a documented function that lacks `\param` for a parameter or `\return`
for its value (`WARN_NO_PARAMDOC`), so the reference on the docs site
stays complete ([CODE-36](../spec/code.md#code-36)) *(tested: without the
`\param` of `crash_report::greet()` the target fails)*. A reference that
silently skips what nobody documented looks complete and is not. The
internal headers and the `details` namespaces are not part of the
supported API, so they stay out.

## References {#references}

- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines),
  Stroustrup and Sutter: sections NL (naming and layout), SF (source
  files), R, F, C, ES, E, CP
- [The State of C++ 2025](https://lp.jetbrains.com/the-state-of-cpp-2025/),
  JetBrains: standards, tools, guidelines, test frameworks (about 1,800
  respondents; may be skewed towards JetBrains users)
- [The State of C 2025](https://lp.jetbrains.com/the-state-of-c-2025/),
  JetBrains: C standards, tools, test frameworks (almost 900 respondents)
- [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html):
  formatting preset, the naming comparison above, namespace names
- [LLVM Coding Standards](https://llvm.org/docs/CodingStandards.html):
  `camelBack` alternative
- [P1204R0 Canonical Project Structure](https://open-std.org/JTC1/SC22/WG21/docs/papers/2018/p1204r0.html):
  file extensions, include prefix, macro prefix, namespace prefix
- [Abseil Tip of the Week #130: Namespace Naming](https://abseil.io/tips/130):
  why namespaces should not mirror deep directory hierarchies
- [CLion: Support for C++20 Modules](https://www.jetbrains.com/help/clion/support-for-c-20-modules.html):
  module file extensions recognized by the IDE
- [codespell](https://github.com/codespell-project/codespell): spelling
  check, dictionary `en-GB_to_en-US` for American spelling
- [clang-format style options](https://clang.llvm.org/docs/ClangFormatStyleOptions.html),
  [clang-tidy checks](https://clang.llvm.org/extra/clang-tidy/checks/list.html)
