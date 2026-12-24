# Code

Rules for the C and C++ code of the workspace's packages. Keywords and the
rule format: [specification](index.md). The reasons, the survey data
behind the choices and what the configuration files do are in the
[code guide](../guide/code.md). Code under `third_party/` and `external/`
keeps its own style ([DEP-22](dependencies.md#dep-22)). Code that depends
on the build target follows the rules of [platform code](platform.md) as
well.

A Core Guidelines identifier in brackets, such as (R.11), names the
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
rule that a rule here follows.

## Language standards

### CODE-1: C++20 and C17 {#code-1}

A C++ target MUST require C++20, a C target C17, as a target requirement
([CMK-6](cmake.md#cmk-6)). A feature of a newer standard MAY be used only
once every supported compiler implements it.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Language standards](../guide/code.md#standards)

### CODE-2: Standard code, no extensions {#code-2}

Code MUST compile without compiler extensions
([PRE-5](presets.md#pre-5)). A target that uses POSIX APIs from C MUST
define the feature macro itself
(`target_compile_definitions(<t> PRIVATE _POSIX_C_SOURCE=200809L)`). A
compiler-specific builtin MUST have a portable fallback.

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile);
  [review](enforcement.md#review)
- *Rationale:* [Language standards](../guide/code.md#standards)

## Files

### CODE-3: File extensions {#code-3}

C++ sources MUST end in `.cpp`, headers in `.hpp`, unit tests in
`.test.cpp` and module interface units in `.cppm`; C sources in `.c`, C
headers in `.h`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-4: File names {#code-4}

File names MUST be `lower_case`, words separated by `_`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-5: `#pragma once` {#code-5}

Every header MUST use `#pragma once`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-6: Self-contained headers {#code-6}

Every header MUST compile on its own (SF.11).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-7: No `using namespace` in headers {#code-7}

A header MUST NOT contain `using namespace` at file scope (SF.7).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-8: Include what you use {#code-8}

Every file MUST include the headers of what it uses, and nothing it does
not use (SF.10).

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-9: Includes with the package prefix {#code-9}

Every `#include` of a header of the workspace MUST use `<>` and the path
with the package prefix (`<libcrash_report/core/text.hpp>`); `""` MUST NOT be
used.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

### CODE-10: Include order {#code-10}

Includes MUST come in these groups, in this order, separated by one blank
line:

1. the header this file implements;
2. other headers of the same package;
3. headers of other packages and third-party libraries;
4. the C++ standard library;
5. C and system headers.

- *Enforced by:* [formatting](enforcement.md#clang-format), with the
  package's `.clang-format` of [CODE-38](#code-38)
- *Rationale:* [Include order](../guide/code.md#include-order)

### CODE-11: C headers in C++ {#code-11}

A C header that C++ code includes MUST wrap its declarations in
`extern "C"` guards.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Files](../guide/code.md#files)

## Formatting

### CODE-12: The formatter decides {#code-12}

Every C and C++ file MUST be formatted as the workspace's `.clang-format`
requires. A C package MUST have a `.clang-format` of its own that inherits
the workspace's and sets `PointerAlignment: Right`.

- *Enforced by:* [formatting](enforcement.md#clang-format)
- *Rationale:* [Formatting](../guide/code.md#formatting)

### CODE-38: Every package names its headers to the formatter {#code-38}

Every package MUST have a `.clang-format` of its own that inherits the
workspace's and gives the package's include prefix, `'^<<name>/'`,
priority 1 in `IncludeCategories`, so that the formatter can keep the
include order of [CODE-10](#code-10).

- *Enforced by:* [layout checker](enforcement.md#layout)
- *Rationale:* [Include order](../guide/code.md#include-order)

## Naming

### CODE-13: C++ names {#code-13}

C++ names MUST follow this table:

| Entity | Convention | Example |
| --- | --- | --- |
| Namespace | `lower_case` | `crash_report`, `crash_report::core` |
| Class, struct, enum, union, type alias | `PascalCase` | `TextBuffer` |
| Type template parameter | `PascalCase` | `T`, `Allocator` |
| Concept | `lower_case` | `sortable_range` |
| Function, method | `lower_case` | `pick_name()` |
| Variable, parameter | `lower_case` | `line_count` |
| Private or protected data member | `lower_case_` | `size_` |
| Public data member | `lower_case` | `point.x` |
| Enumerator (`enum class`) | `lower_case` | `Color::dark_red` |
| Constant (`constexpr`, `const` global) | `lower_case` | `max_items` |
| Macro | `UPPER_CASE` with the package prefix ([CMK-7](cmake.md#cmk-7)) | `LIBCRASH_REPORT_EXPORT` |

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy)
- *Rationale:* [Naming](../guide/code.md#naming)

### CODE-14: The package namespace {#code-14}

The top-level namespace of a library package `lib<name>` MUST be `<name>`,
for public and internal names alike.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Namespaces and directories](../guide/code.md#namespaces)

### CODE-15: One nested level, one directory {#code-15}

A nested namespace MUST exist only for a public part of the API, MUST be
one level deep and MUST live in the subdirectory of the same name
(`crash_report::core` in `libcrash_report/core/`).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Namespaces and directories](../guide/code.md#namespaces)

### CODE-16: Directories that only sort open no namespace {#code-16}

`details/`, `private/` and platform directories (such as `posix/` and
`generic/`) MUST NOT open a namespace of their own; their code MUST use
the namespace `details` of the package (`crash_report::details`).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Namespaces and directories](../guide/code.md#namespaces)

### CODE-17: `details` and `extension` below an area {#code-17}

Below a nested namespace, the only namespaces allowed MUST be `details`
(its internals, in its `details/` and `private/` directories) and
`extension` (the API for implementing a backend, a platform or a plugin).
An `extension` namespace is API: its headers are public. Code MUST name
the `details` or `extension` of another area fully qualified from the
package namespace (`crash_report::details::x` inside `crash_report::core`).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Namespaces and directories](../guide/code.md#namespaces)

### CODE-18: No well-known namespace names {#code-18}

A nested namespace MUST NOT take the name of a well-known top-level
namespace, such as `std`, `testing`, `util` or `fmt`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Namespaces and directories](../guide/code.md#namespaces)

### CODE-19: Programs have a namespace of their own {#code-19}

A program package MUST use the top-level namespace `<name>_app`, and MUST
NOT define names in the namespace of a library it links.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Namespaces and directories](../guide/code.md#namespaces)

### CODE-20: C names {#code-20}

C names MUST follow this table:

| Entity | Convention | Example |
| --- | --- | --- |
| Function | `lower_case` with the package prefix | `cfoo_buffer_size()` |
| Struct, union, enum tag | `lower_case` with the package prefix, no `_t` suffix | `struct cfoo_buffer` |
| Enumerator, macro | `UPPER_CASE` with the package prefix | `CFOO_MODE_READ` |
| File-local function | `static`, no prefix | `static int parse_line(...)` |

A C package's `.clang-tidy` MUST inherit the workspace's and set the
naming options for C.

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [C names](../guide/code.md#c-names)

### CODE-21: Names in both languages {#code-21}

An identifier MUST NOT begin with `_` and a capital letter, contain `__`,
or carry its type in its name (`str_name`, `p_buffer`; NL.5). The length
of a name SHOULD grow with its scope (NL.7).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Naming](../guide/code.md#naming)

## C++ language rules

### CODE-22: Ownership {#code-22}

Every resource MUST be held by an object that releases it (RAII);
application code MUST NOT use `new` and `delete` (R.11). Raw pointers and
references MUST NOT own (R.3). Ownership MUST be `std::unique_ptr`, or
`std::shared_ptr` where it is really shared (R.20, R.21), created with
`std::make_unique` or `std::make_shared` (R.23).

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

### CODE-23: Rule of zero {#code-23}

A class that manages no resource directly MUST NOT define a copy or move
operation or a destructor (C.20).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

### CODE-24: Interfaces {#code-24}

Cheap input parameters SHOULD be passed by value, others by `const&`
(F.16); results SHOULD be returned instead of written to output
parameters (F.20). A non-owning view MUST be `std::string_view` or
`std::span`, not a pointer and a length (F.24, SL.str.2). A function whose
result must not be ignored (an error code, a factory) MUST be
`[[nodiscard]]`.

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

### CODE-25: What a library exports {#code-25}

The shared variant of a library exports only what carries its export
macro ([CMK-8](cmake.md#cmk-8)). The macro MUST mark every function of a
public header that is defined in a source file, and every class of a
public header, as a whole, that has members defined in a source file or
virtual functions. Templates, inline and `constexpr` functions, and
classes defined entirely in the header MUST NOT be marked.

- *Enforced by:* [unit and functional tests](enforcement.md#tests)
  (preset `shared`); [review](enforcement.md#review)
- *Rationale:* [Exports](../guide/code.md#exports)

### CODE-26: Classes {#code-26}

A constructor callable with one argument MUST be `explicit` (C.46). An
overriding function MUST say `override` or `final` and not `virtual`
(C.128). A base class destructor MUST be public and virtual, or protected
and non-virtual (C.35). Members SHOULD be ordered types, constructors and
destructor, functions, data, and `public` before `protected` before
`private` (NL.16).

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

### CODE-27: Values and types {#code-27}

Values SHOULD be `const` by default (Con.1), and `constexpr` where they
are known at compile time (Con.5). The null pointer MUST be `nullptr`
(ES.47), and enumerations MUST be `enum class` (Enum.3). Initialization
SHOULD use `{}` (ES.23), and `auto` where the type is obvious from the
right-hand side or irrelevant (ES.11). C-style casts MUST NOT be used,
named casts only where unavoidable (ES.48, ES.49). A literal whose meaning
is not obvious MUST be named (ES.45). Binary interfaces and data formats
MUST use fixed-width integers (`std::uint32_t`); sizes and indices MUST
use `std::size_t`.

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

### CODE-28: Errors {#code-28}

An exception MUST signal that a function cannot do its job (E.2); expected
absence MUST be `std::optional`. Destructors, deallocation and `swap` MUST
NOT fail (E.16); move operations MUST be `noexcept` (C.66). `assert` MUST
check internal invariants only, never input.

- *Enforced by:* [clang-tidy](enforcement.md#clang-tidy);
  [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

### CODE-29: Concurrency {#code-29}

Code MUST NOT have data races; shared mutable state MUST be guarded or
atomic (CP.2). Locks MUST be held through RAII (`std::scoped_lock`,
`std::unique_lock`; CP.20). Threads MUST be `std::jthread`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [C++ language rules](../guide/code.md#cpp-rules)

## C language rules

### CODE-30: Ownership in C {#code-30}

Every allocating function MUST have a documented owner and a matching
release function (`cfoo_buffer_create()`, `cfoo_buffer_destroy()`).
Memory MUST be freed by the module that allocated it.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [C language rules](../guide/code.md#c-rules)

### CODE-31: Checked return values {#code-31}

The return value of every allocation and I/O function MUST be checked.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [C language rules](../guide/code.md#c-rules)

### CODE-32: No variable-length arrays {#code-32}

C code MUST NOT use variable-length arrays.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [C language rules](../guide/code.md#c-rules)

### CODE-33: C interfaces {#code-33}

A pointer parameter MUST be `const` unless the function writes through
it. Interfaces MUST use the fixed-width types of `<stdint.h>` and `bool`
from `<stdbool.h>`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [C language rules](../guide/code.md#c-rules)

## Comments and documentation

### CODE-34: US English {#code-34}

Identifiers, comments, documentation and commit messages MUST be in US
English. A deliberate word in another spelling MUST be exempted on its
line with a `codespell:ignore <word>` comment.

- *Enforced by:* [spelling](enforcement.md#codespell);
  [review](enforcement.md#review)
- *Rationale:* [Comments and documentation](../guide/code.md#comments)

### CODE-35: Comments {#code-35}

Comments SHOULD say why, not what (NL.1, NL.2). The public API in headers
MUST be documented with `///` comments; implementation comments MUST use
`//`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Comments and documentation](../guide/code.md#comments)

### CODE-36: A complete API reference {#code-36}

Every element of a library package's public headers MUST have a `///`
comment: the header itself (`/// \file` with `\brief`), functions with
`\param` and `\return`, macros, types and their members. Namespaces and
the main page MUST be documented in `<pkg>/docs/<pkg>.dox`. Internal
headers (`private/`) and the `details` namespaces are left out of the
reference; an `extension` namespace is documented like the rest.

- *Enforced by:* [site build](enforcement.md#site-build)
- *Rationale:* [API reference](../guide/code.md#api-reference)

### CODE-37: TODOs {#code-37}

A TODO MUST read `TODO(<issue or phase>): <next action>`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Comments and documentation](../guide/code.md#comments)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Section 1 | `CONVENTION.md` | [QA-5](quality.md#qa-5) (suppressions), CODE-12; the principles are in the code guide |
| Section 2 | `CONVENTION.md` | CODE-1, CODE-2; [QA-1](quality.md#qa-1), [QA-2](quality.md#qa-2); [PRE-5](presets.md#pre-5), [PRE-6](presets.md#pre-6) |
| Section 3 | `CONVENTION.md` | CODE-3 to CODE-11 |
| Section 4 | `CONVENTION.md` | CODE-12 |
| Section 5 | `CONVENTION.md` | CODE-13 to CODE-21 |
| Section 6 | `CONVENTION.md` | CODE-22 to CODE-29 |
| Section 7 | `CONVENTION.md` | CODE-30 to CODE-33, CODE-11 |
| Section 8 | `CONVENTION.md` | CODE-34 to CODE-37, [QA-5](quality.md#qa-5), [QA-8](quality.md#qa-8) |
| Appendices A, B, D | `CONVENTION.md` | none: the files `.clang-format`, `.clang-tidy` and `.codespellrc` themselves |
