# The structure explained

This guide explains the structure of this repository: a CMake workspace of
self-contained packages in the layout of P1204R0 (Canonical Project
Structure), and how it resolves the friction between that layout and
CMake. The rules themselves are in the specification:
[layout](../spec/layout.md), [CMake](../spec/cmake.md) and
[presets](../spec/presets.md). Every statement here that rests on a test
of our own says "tested"; where it rests on the CMake documentation, the
page is linked.

**Reference implementation:** the template `crash-report-cpp`, a workspace
with the library `libcrash_report` and the program `crash_report`, and the nested
workspace `workspaces/greet/` with the library `libgreet` and the program
`greet` ([nested workspaces](nested-workspaces.md)). All code excerpts
come from it.

**Test basis:** the structure was worked out with CMake 4.4.5 and the
generators Ninja, Ninja Multi-Config and Unix Makefiles, on Linux, at
present the only supported platform
([TOOL-2](../spec/toolset.md#tool-2)). The versions
the template supports and tests today are listed in
[toolset](../spec/toolset.md).

**Why CMake 3.28 as the minimum** ([CMK-1](../spec/cmake.md#cmk-1)): the
structure uses file sets (3.23), `PROJECT_IS_TOP_LEVEL` (3.21),
`CMAKE_COMPILE_WARNING_AS_ERROR` (3.24), `block()` and presets from
version 6 on (3.25). C++20 modules are no longer experimental from 3.28
on. The preset `tidy` needs CMake 3.30 ([toolset](../spec/toolset.md#build-tools)).

## Principles {#principles}

Five principles carry the rules. Where a rule leaves a case open, the
principle decides.

1. **The package is the unit** ([LAY-2](../spec/layout.md#lay-2),
   [LAY-5](../spec/layout.md#lay-5)). P1204R0 asks for exactly that. A
   self-contained package can later move into a repository of its own
   without restructuring, and tests against the installation require that
   it builds on its own. Shared CMake helpers would tie every package to
   the workspace; cross-cutting concerns go through presets instead.
2. **CMake is target-based** ([CMK-4](../spec/cmake.md#cmk-4)). Usage
   requirements then travel to the consumers in a controlled way.
   Directory-wide commands also hit neighboring targets and embedded
   third-party projects.
3. **Build policy lives outside the packages**
   ([PRE-1](../spec/presets.md#pre-1)). Warnings, `-Werror`, static or
   shared and compiler caches are decided by whoever builds, not by whoever
   writes the package. The packages thus need no shared `cmake/`
   directory, and whoever embeds a package does not inherit `-Werror`.
4. **The installation is the contract** ([CMK-14](../spec/cmake.md#cmk-14),
   [TEST-3](../spec/testing.md#test-3)). What is not installed is not part
   of the API. Only the installation enforces visibility boundaries: in the
   build tree, private headers are reachable too (tested). Functional tests
   therefore also run against the installation.
5. **Prove, don't assume.** Every rule is covered by the CMake
   documentation or by a test in the template; what could not be checked is
   listed under [known limits](known-limits.md). Several obvious
   assumptions turned out to be wrong or incomplete in testing, for example
   `CMAKE_DISABLE_IN_SOURCE_BUILD` and the role of `BYPRODUCTS` with Ninja.
   The specification states for each rule what enforces it
   ([enforcement](../spec/enforcement.md)).

## The directory structure at a glance

The workspace contains self-contained packages, a shared
`CMakePresets.json` with the policy file it includes, and a single
transient directory `build/`. Groups of packages that may later leave the
repository live in nested workspaces below `workspaces/`. Between the
packages there is exactly one kind of connection: the export name. The
program package uses the library only through `crash_report::crash_report`, a name that
is the same in the workspace and after installation.

```
workspace/
├── CMakeLists.txt            # superbuild: add_subdirectory per package, test switches
├── CMakePresets.json         # the workspace's presets: includes the policy, adds package options
├── CMakePresets.policy.json  # build policy; every preset inherits the vcpkg toolchain; same in every workspace
├── vcpkg.json                # vcpkg manifest: the workspace's dependencies
├── vcpkg-configuration.json  # vcpkg registry, pinned to a commit; overlay ports
├── libcrash_report/                 # library package
├── crash_report/                    # program package
├── workspaces/               # nested workspaces only
│   └── greet/                # a workspace of its own: phrasec/, libgreet/, greet/, its presets and manifest
├── third_party/              # only with submodules: one directory per foreign dependency
├── external/                 # only with submodules: one directory per own repository used at a release
├── docs/                     # this documentation
└── build/                    # transient, ignored
```

### Kinds of directory {#kinds-of-directory}

Every directory has exactly one kind ([LAY-1](../spec/layout.md#lay-1);
the kinds are defined under [Terms](../spec/layout.md#terms)): workspace,
package, sub-area or special. So tools can find the packages by rule
instead of by a list kept by hand. A single CMake script
(`.github/scripts/layout.cmake`) finds them from the marker files, and the
CI matrix, the standalone build, `tidy-changed.py`, the test-evidence page,
the SBOM, the coverage filters, the API references and the list of fuzz
targets all use it ([nested workspaces](nested-workspaces.md#checks)).

## Package layout {#package-layout}

Every package follows the layout of
[P1204R0](https://open-std.org/JTC1/SC22/WG21/docs/papers/2018/p1204r0.html)
unchanged: headers and sources sit side by side in a subdirectory named
like the package ([LAY-3](../spec/layout.md#lay-3)). Functional tests live
in `tests/`.

```
libcrash_report/                       # package root: only build and project metadata
├── .clang-format               # the package's include category (CODE-38)
├── CMakeLists.txt
├── cmake/
│   ├── libcrash_report-config.cmake.in
│   └── libcrash_report-api-docs.cmake # API reference with Doxygen
├── data/                       # when needed: icons, fonts, translations
├── docs/
│   └── libcrash_report.dox            # main page and namespaces of the API reference
├── fuzz/
│   ├── regression_main.cpp     # replays a fuzz target's corpus in every static test run
│   └── corpus/<target>/
├── libcrash_report/                   # source directory = include prefix
│   ├── libcrash_report.hpp            # #include <libcrash_report/libcrash_report.hpp>
│   ├── libcrash_report.cpp
│   ├── libcrash_report.test.cpp       # unit test, its own executable
│   ├── version.hpp.in          # generated into the binary dir
│   ├── core/                   # see "Subdirectories"
│   ├── details/                # publicly visible details, installed
│   │   ├── format.hpp
│   │   ├── format.cpp
│   │   └── format.test.cpp
│   └── private/                # never installed
├── tests/                      # functional tests, own project()
│   ├── CMakeLists.txt
│   └── basics/
│       └── driver.cpp
└── tools/                      # when needed: generators, maintenance scripts
```

**Why the source directory is named like the package:** the include
prefix `<libcrash_report/…>` then follows directly from the directory structure.
The package root stays free for metadata, and tools find the sources in a
fixed place.

**Why `data/` and `tools/`:** a package often brings files that are neither
sources nor metadata: icons, fonts and translations it embeds, installs or
reads at run time, and a script that generates a source. In the source
directory they would sit under the include prefix among the headers, and at
the package root every project would name them differently; `data/` and
`tools/` give them a fixed place. Tests keep their data in their own
directory below `tests/`. CMake code stays in `cmake/`, also when it runs a
tool.

**`.clang-format` and `.clang-tidy`** in the package root hold what the
package sets differently from the workspace: its include category
([CODE-38](../spec/code.md#code-38)), and for a C package the C style.

**Why the main header is named like the package** (`libcrash_report.hpp`, not
`crash_report.hpp`): the program `crash_report/crash_report/crash_report.cpp` includes
`<libcrash_report/libcrash_report.hpp>`, and the formatter tells a file's own header
only by its name ([include order](code.md#include-order)). A library
header `crash_report.hpp` would have the name of the program's source and be
taken for its own header *(tested)*. Package, source directory, include
prefix and main header then share one name. The main header is a header
like the others, not one that includes the whole library.

**Why no split into `include/` and `src/`:** P1204R0 gives four reasons.
The split makes navigation harder, costs a nesting level and complicates
generated code. Moreover, it does not cleanly separate public from
private, and it does not fit modules. In CMake, the file set decides what
is public anyway, not the directory ([CMK-9](../spec/cmake.md#cmk-9)).

**Why `details/` and `private/`** ([LAY-4](../spec/layout.md#lay-4)):
public headers often need helper types, which must therefore be installed
as well; the directory name `details/` tells consumers not to rely on
them. Proprietary or platform-specific code in `private/` must not leak
out; a `PRIVATE` file set is not installed even when `install()` names it
(tested).

**File extensions, file names, `#pragma once` and includes with the
package prefix** are rules for the code: [CODE-3 to CODE-9](../spec/code.md#files),
explained in the [code guide](code.md#files). Two reasons concern the structure. `""` includes fall back to
the system paths and can find a foreign header of the same name there,
while the prefix keeps names apart after installation (`utility.hpp`) and
lets the build tree and the installation use the same include lines.
Module interfaces end in `.cppm`, not in P1204R0's `.mpp`, because CLion
reads module information only from `.ixx`, `.cppm` and `.mxx`
([CLion documentation](https://www.jetbrains.com/help/clion/support-for-c-20-modules.html));
CMake 4.4.5 lists `.cppm` in `CMAKE_CXX_SOURCE_FILE_EXTENSIONS`, so no
`LANGUAGE` property is needed, and GCC 14 and Clang 18 build and test
such a module (tested). The pattern `*.test.cpp` is unambiguous;
`*-test.cpp` would also match `midterm-test.cpp`.

## Subdirectories {#subdirectories}

A package's sources may live in subdirectories. A subdirectory gets a
`CMakeLists.txt` of its own only if it is added conditionally; the
package's `CMakeLists.txt` lists all others
([CMK-11](../spec/cmake.md#cmk-11)).

```
libcrash_report/libcrash_report/
├── libcrash_report.hpp  libcrash_report.cpp  libcrash_report.test.cpp
├── core/                   # sub-namespace crash_report::core, listed centrally
│   ├── text.hpp            # #include <libcrash_report/core/text.hpp>
│   ├── text.cpp
│   └── text.test.cpp
├── details/
├── private/
│   ├── platform_config.hpp # the one file that tests the build target (PLAT-4)
│   └── platform.hpp        # internal, never installed
├── posix/                  # added conditionally: own CMakeLists.txt
│   ├── CMakeLists.txt
│   ├── platform.cpp
│   └── platform.test.cpp
└── generic/                # alternative to posix/
    ├── CMakeLists.txt
    ├── platform.cpp
    └── platform.test.cpp
```

**Includes with the full path.** `core/` gives `<libcrash_report/core/text.hpp>`
and the namespace `crash_report::core`. P1204R0 keeps subdirectories on
installation: with the package root as `BASE_DIRS`, `text.hpp` ends up
under `include/libcrash_report/core/` (tested). When directory and namespace run
in parallel, every include reveals where the file lives.

**Namespaces and directories.** The namespace determines the directory,
not the other way round: every namespace has exactly one place in the
tree, but not every directory opens a namespace. The rules are
[CODE-14 to CODE-19](../spec/code.md#code-14), explained in the
[code guide](code.md#namespaces). Their reasons for the structure:

- P1204R0 only requires that a library's namespaces, public and internal
  alike, start with the library name without `lib`. The paper says nothing
  about mapping subdirectories to nested namespaces. It names the
  directories `details/` and `private/`, but no namespace for them;
  `details` as a namespace is this convention's choice.
- The depth is limited because unqualified name lookup searches all
  enclosing namespaces from the inside out and stops at the first hit.
  Abseil (Tip of the Week #130) therefore considers it a mistake to mirror
  package paths in namespaces. Counter-check (tested): with an empty
  `crash_report::testing`, code in `crash_report` no longer finds the type
  `::testing::Fixture` ("'Fixture' is not a member of 'crash_report::testing'").
- `private/` cannot be mirrored at all: `namespace crash_report::private` fails
  with "namespace name required before 'private'" (tested), because
  `private` is a keyword.
- Programs use a namespace of their own (`crash_report_app`), deliberately
  deviating from P1204R0, which allows programs a namespace named after
  the project, here also `crash_report`. Test: library and program both define
  `crash_report::helper()`, and the library calls it in `greet()`. In the shared
  build, `greet()` called the program's function (symbol interposition),
  without a warning; in the static build, the linker stops with "multiple
  definition" (both tested).
- An area's second level `details` or `extension` keeps the internals of a
  large library apart by area and marks the interfaces that are
  implemented rather than called. Its cost is the same capture that limits
  the depth, so only two fixed names are allowed, and relative lookup fails
  loudly: inside `crash_report::core`, `details::helper()` finds
  `crash_report::core::details` and stops ("no member named 'helper' in namespace
  'crash_report::core::details'", GCC and Clang, tested).
- Practice is divided (from our own knowledge, not verified): Boost
  mirrors directories (`boost/asio/ip/tcp.hpp` → `boost::asio::ip::tcp`),
  Abseil and LLVM do not (`absl/strings/str_cat.h` → `absl::StrCat`). The
  rule lies in between: directories may be deeper than namespaces,
  namespaces never deeper than one level, apart from an area's `details`
  and `extension`.

**The package lists the files of its subdirectories:**

```cmake
target_sources(libcrash_report
  PRIVATE
    libcrash_report/libcrash_report.cpp
    libcrash_report/core/text.cpp
    libcrash_report/details/format.cpp
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libcrash_report/libcrash_report.hpp
      libcrash_report/core/text.hpp
      libcrash_report/details/format.hpp
  ...)
```

What belongs to the library is in one place; one file suffices for an API
review, and none of the three traps below can occur.

**A conditionally added directory has its own `CMakeLists.txt`,** such as
platform code or an optional feature:

```cmake
# package root
set(LIBCRASH_REPORT_PLATFORM "auto" CACHE STRING "Platform implementation: auto, posix or generic")
set_property(CACHE LIBCRASH_REPORT_PLATFORM PROPERTY STRINGS auto posix generic)
if(LIBCRASH_REPORT_PLATFORM STREQUAL "auto")
  if(UNIX)
    set(libcrash_report_platform posix)
  else()
    set(libcrash_report_platform generic)
  endif()
elseif(LIBCRASH_REPORT_PLATFORM MATCHES "^(posix|generic)$")
  set(libcrash_report_platform ${LIBCRASH_REPORT_PLATFORM})
else()
  message(FATAL_ERROR "LIBCRASH_REPORT_PLATFORM must be auto, posix or generic, not '${LIBCRASH_REPORT_PLATFORM}'")
endif()
add_subdirectory(libcrash_report/${libcrash_report_platform})
```

```cmake
# libcrash_report/libcrash_report/posix/CMakeLists.txt
target_sources(libcrash_report PRIVATE platform.cpp)
libcrash_report_add_unit_test(platform.test.cpp)
```

An `add_subdirectory` behind a condition switches the directory's sources
and unit tests on or off together. In the template, `LIBCRASH_REPORT_PLATFORM`
chooses between `posix/` and `generic/`. With `generic`, its test runs
instead of the POSIX test, and an invalid value stops with a clear message
(tested). The `CMakeLists.txt` in the subdirectory is not installed,
because only listed headers are installed (tested). The rules for the
switch, the platform directories and the platform configuration header,
which `#if` reads where a file cannot be split by platform, are
[PLAT-1 to PLAT-6](../spec/platform.md#plat-1), explained in the
[platform guide](platform.md).

**Why the package root owns target, file sets and properties** (tested):
whoever deviates runs into one of three traps.

- **Base directory of the file set:** according to
  [target\_sources](https://cmake.org/cmake/help/latest/command/target_sources.html),
  CMake takes the current source directory if no `BASE_DIRS` are given
  when a file set is first created. If a subdirectory creates the file set
  first and the package adds the root afterwards, configuring stops because
  base dirs are nested. If there is only the file set from the
  subdirectory, it is worse: everything builds without a message, but the
  header is installed as `include/core.hpp`, without the prefix.
- **Source file properties:** `set_source_files_properties(… PROPERTIES …)`
  in the subdirectory does not reach the target from the package root.
  Only with `TARGET_DIRECTORY libcrash_report` does it take effect.
- **Directory-wide commands:** `add_compile_definitions()` in the
  subdirectory only applies to targets created there, so not to
  `libcrash_report`. Under principle 2, such commands do not belong there anyway.

**Unit tests are registered through a function of the package:**

```cmake
function(libcrash_report_add_unit_test source)
  if(NOT libcrash_report_unit_tests)
    return()
  endif()
  file(RELATIVE_PATH test_name ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/${source})
  string(REGEX REPLACE "\\.cpp$" "" test_name "${test_name}")
  string(REPLACE "/" "." test_name "${test_name}")
  add_executable(${test_name} ${source})
  target_link_libraries(${test_name} PRIVATE libcrash_report)
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()
```

The path is relative to the calling directory, the target name relative
to the package root. This gives `libcrash_report.posix.platform.test`, with the
same scheme as in the package root. The function checks the condition
"only in the static build" in one place; in the shared build, `posix/`
registers no unit test either (tested). It belongs to the package and is
not a shared helper, so principle 1 holds.

**Why a subdirectory with dependencies of its own becomes a package:** a
second target in the package would have to be taken into account in
export and installation. As a package in the workspace, the existing rules
apply unchanged.

## Naming {#naming}

A package carries the `lib` prefix in its package, target and macro
names, but not in the file name, the export or the namespace
([CMK-7](../spec/cmake.md#cmk-7)). Consumers therefore always see
`crash_report::crash_report`, in the workspace as well as after installation.

| Element | Example | Why |
| --- | --- | --- |
| Package, directory, `project()` | `libcrash_report` | The prefix shows the package type and leaves room for a program `crash_report` (P1204R0) |
| CMake target | `libcrash_report` | Unique in the workspace, does not collide with the program target `crash_report` |
| Library file | `libcrash_report.a`, `libcrash_report.so.0.1` | Without `OUTPUT_NAME crash_report`, `liblibcrash_report.a` results (tested) |
| Debug library | `libcrash_reportd.a` | Without `DEBUG_POSTFIX`, Release overwrites Debug in a multi-config installation (tested) |
| Export and alias | `crash_report::crash_report` | The same name in the build tree and after installation; consumer code does not change |
| `find_package` name | `libcrash_report` | Matches the package name |
| Macros | `LIBCRASH_REPORT_EXPORT`, `LIBCRASH_REPORT_VERSION_STR` | P1204R0: macros start with the full package name, free of collisions |
| Namespace, modules | `crash_report`, `crash_report.core` | P1204R0: without `lib`, as consumers call the package |
| Unit test targets | `libcrash_report.details.format.test` | Unique and filterable with `ctest -R` |
| Functional test targets | `libcrash_report-tests.basics` | Clearly distinguishable from unit tests |
| Test switch | `LIBCRASH_REPORT_BUILD_TESTS` | Switchable per package, the name starts with the package name |

**Programs carry no prefix and no `DEBUG_POSTFIX`:** a program is invoked
by its name, and an installation usually contains only one variant of it.

## Headers and file sets {#file-sets}

A library has up to three file sets ([CMK-9](../spec/cmake.md#cmk-9)):
`HEADERS` for public headers from the source tree, `generated` for
headers generated at configure time and `private` for internals. The
first two are installed, the third never. Headers generated from an input
during the build add a fourth
([generated sources](generated-sources.md#output)).

```cmake
target_sources(libcrash_report
  PRIVATE
    libcrash_report/libcrash_report.cpp
    libcrash_report/details/format.cpp
  PUBLIC FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
      libcrash_report/libcrash_report.hpp
      libcrash_report/details/format.hpp
  PUBLIC FILE_SET generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}
    FILES
      ${PROJECT_BINARY_DIR}/libcrash_report/export.hpp
      ${PROJECT_BINARY_DIR}/libcrash_report/version.hpp)
# headers under libcrash_report/private/ would go into:
#   PRIVATE FILE_SET private TYPE HEADERS BASE_DIRS ${PROJECT_SOURCE_DIR} FILES ...
```

**Public headers with the package root as base:** `BASE_DIRS` determines
two things, the include path in the build tree and the relative path on
installation. With the package root as base, `<libcrash_report/libcrash_report.hpp>` works
in both cases, and `install(TARGETS … FILE_SET HEADERS)` installs the
headers without an additional `install(FILES)`.

**Generated headers in a second file set:** according to
[target\_sources](https://cmake.org/cmake/help/latest/command/target_sources.html),
the base dirs of a file set must not be nested. If `build/` lies below the
source tree, a shared file set for source and binary dir stops at
configure time (tested). Two file sets work, and the subfolder
`libcrash_report/` in the binary dir keeps the prefix.

**Private headers in a `PRIVATE` file set:** the headers then visibly
belong to the target, for IDEs and for dependencies, and are not
installed, even if `install()` names them (tested). A neighboring package
in the workspace still reaches them ([known limits](known-limits.md)).

**Why every file is listed** ([CMK-5](../spec/cmake.md#cmk-5)): a new
public header is an API decision and should be visible in the diff. With
explicit lists, CMake regenerates reliably.

**When content is generated** ([CMK-10](../spec/cmake.md#cmk-10)). Content
that depends only on the configuration is generated at configure time: the
file then exists from the first configure on, for IDEs and clangd, and
needs no rule in the build graph. Content that only arises during the
build is generated with `add_custom_command(OUTPUT …)`; code generated
from a schema or a language of our own has a
[page of its own](generated-sources.md). Tested:

- `add_custom_command(OUTPUT)` generates the file only when needed. A
  second build without changes reports "no work to do".
- An `add_custom_target` that writes the file runs on every build. With
  and without `BYPRODUCTS`, it recompiles every including file.
- Without `BYPRODUCTS`, Ninja fails as soon as another rule points to the
  file via `DEPENDS`: "missing and no known rule to make it". Makefiles
  build through in this case. According to
  [add\_custom\_target](https://cmake.org/cmake/help/latest/command/add_custom_target.html),
  Ninja requires a build rule of its own for every generated file another
  rule depends on.
- A header that is only included does not fail even without a
  declaration. CMake then does not add it to the dependency graph at all.

## The library's CMakeLists.txt {#library-cmakelists}

A library's `CMakeLists.txt` has a fixed order: version, in-source guard,
`project()`, test switch and options, target, generated files, sources,
requirements, unit tests, fuzz targets, conditional subdirectories, API
reference, installation, functional tests.

**1. A version range** ([CMK-1](../spec/cmake.md#cmk-1)):

```cmake
cmake_minimum_required(VERSION 3.28...4.4)
```

The syntax `<min>...<max>` only requires 3.28, but in newer versions sets
all policies up to 4.4 to NEW. CMake 4.0 removed compatibility with
versions before 3.5; a version range avoids such breaks in the future.

**2. The in-source guard before `project()`**
([CMK-2](../spec/cmake.md#cmk-2)):

```cmake
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
  message(FATAL_ERROR "In-source builds are not supported. Remove CMakeCache.txt "
                      "and CMakeFiles/, then configure with -B <dir> or a preset.")
endif()
```

In this layout, an in-source build puts `export.hpp` and `version.hpp`
right next to the real headers (tested). There they are hard to tell apart
and easily end up in a commit. Before `project()`, the run fails before
CMake looks for the compiler. `CMAKE_CURRENT_*` instead of `CMAKE_*` also
works when the package is added with `add_subdirectory`.

**3. `project()` with a version** ([CMK-3](../spec/cmake.md#cmk-3)):

```cmake
project(libcrash_report VERSION 0.1.0 LANGUAGES CXX)
```

The one version feeds `SOVERSION`, `version.hpp` and the package version
for `find_package`.

**4. The test switch** ([TEST-4](../spec/testing.md#test-4)); see the
[testing guide](testing.md#switches).

**5. The target without a type** ([CMK-8](../spec/cmake.md#cmk-8)):

```cmake
add_library(libcrash_report)
add_library(crash_report::crash_report ALIAS libcrash_report)
set_target_properties(libcrash_report PROPERTIES
  OUTPUT_NAME               crash_report
  EXPORT_NAME               crash_report
  DEBUG_POSTFIX             d
  VERSION                   ${PROJECT_VERSION}
  SOVERSION                 ${libcrash_report_soversion}
  CXX_VISIBILITY_PRESET     hidden
  VISIBILITY_INLINES_HIDDEN ON)
```

- Without a type, `BUILD_SHARED_LIBS` from the preset decides whether a
  static or a shared library results; the package does not fix this.
- `hidden` exports only symbols marked `LIBCRASH_REPORT_EXPORT`. On Linux, the
  same visibility then applies as with Windows DLLs, and accidental ABI
  promises disappear.
- `SOVERSION` is the major version, during 0.x `0.<minor>`
  (`libcrash_report_soversion`, set next to `libcrash_report_compatibility` from the
  version), matching the package compatibility below.
- The naming properties are explained under [Naming](#naming).

**6. Generated files into the binary dir:**

```cmake
generate_export_header(libcrash_report
  BASE_NAME        libcrash_report
  EXPORT_FILE_NAME ${PROJECT_BINARY_DIR}/libcrash_report/export.hpp)
configure_file(libcrash_report/version.hpp.in ${PROJECT_BINARY_DIR}/libcrash_report/version.hpp @ONLY)
```

Generated files do not belong in the source tree. The subfolder
`libcrash_report/` keeps the include prefix.

**7. The language standard as a requirement**
([CMK-6](../spec/cmake.md#cmk-6)):

```cmake
target_compile_features(libcrash_report PUBLIC cxx_std_20)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(libcrash_report PUBLIC LIBCRASH_REPORT_STATIC_DEFINE)
endif()
```

`cxx_std_20` as a `PUBLIC` requirement travels to every consumer, also
after installation; `CMAKE_CXX_STANDARD` would only apply in the package's
own build. `LIBCRASH_REPORT_STATIC_DEFINE` empties the export macro in a static
build; on Linux it only drops the visibility attribute, and it is what
would keep consumers of a static library from `dllimport` on Windows, a
platform the template does not support at present
([TOOL-2](../spec/toolset.md#tool-2)).

**8. The API reference as an option of the package**
([CMK-16](../spec/cmake.md#cmk-16)):

```cmake
option(LIBCRASH_REPORT_BUILD_API_DOCS "Add the target libcrash_report_api_docs (requires Doxygen)" OFF)
...
if(LIBCRASH_REPORT_BUILD_API_DOCS)
  include(cmake/libcrash_report-api-docs.cmake)
endif()
```

Doxygen is needed only for the docs site; the preset `docs` switches the
option on. The file belongs to the package (principle 1). It reads the
public headers, the generated ones included, and `docs/libcrash_report.dox`, and
fails on every undocumented element of the public API
([CODE-36](../spec/code.md#code-36)).

## Program package {#program-package}

A program package separates `main()` from the rest
([CMK-12](../spec/cmake.md#cmk-12)): everything else lives in an `OBJECT`
library that the program and its unit tests link against. Layout, include
rules and in-source guard apply as for the library.

```cmake
if(NOT TARGET crash_report::crash_report)
  find_package(libcrash_report 0.1 CONFIG REQUIRED)
endif()

add_library(crash_report_objects OBJECT)
target_sources(crash_report_objects
  PRIVATE crash_report/utility.cpp
  PUBLIC FILE_SET HEADERS BASE_DIRS ${PROJECT_SOURCE_DIR} FILES crash_report/utility.hpp)
target_compile_features(crash_report_objects PUBLIC cxx_std_20)
target_link_libraries(crash_report_objects PUBLIC crash_report::crash_report)

add_executable(crash_report crash_report/crash_report.cpp)
target_link_libraries(crash_report PRIVATE crash_report_objects)

file(RELATIVE_PATH crash_report_bin_to_lib
  ${CMAKE_INSTALL_FULL_BINDIR} ${CMAKE_INSTALL_FULL_LIBDIR})
set_target_properties(crash_report PROPERTIES
  INSTALL_RPATH $ORIGIN/${crash_report_bin_to_lib})
install(TARGETS crash_report)
```

**Why an `OBJECT` library:** a test executable cannot link against
another executable; unit tests would otherwise need a second compilation
of the same sources. The object library delivers the object files directly
to the program and the tests. A program has no API, so there are no
export costs. Its target is exported only if other packages run it in
their build ([generators](generated-sources.md#generator)).

**Why its header file set is `PUBLIC`:** `main()` and the unit tests both
need the include path `<crash_report/…>`. The headers are not installed, because
only the program is installed.

**Why `if(NOT TARGET …)`** ([CMK-13](../spec/cmake.md#cmk-13)): in the
workspace, the alias already exists; built on its own, the target comes
from the installation via `find_package`. The consumer code is identical
in both cases (tested).

**Why a relative `INSTALL_RPATH`:** CMake removes the build RPATH on
installation. The installed program therefore did not find
`libcrash_report.so.0.1`; this only showed up in the test against the installation.
With `$ORIGIN/../lib` it runs, even after moving the whole installation
(tested). `file(RELATIVE_PATH)` takes differing `CMAKE_INSTALL_LIBDIR`
values such as `lib64` into account. `$ORIGIN` is the Linux form, at
present the only supported platform ([TOOL-2](../spec/toolset.md#tool-2)).

## Installation and package export {#installation}

An installed library provides a CMake package that
`find_package(libcrash_report)` finds and that provides the imported target
`crash_report::crash_report` with all usage requirements
([CMK-14](../spec/cmake.md#cmk-14), [CMK-15](../spec/cmake.md#cmk-15)).
The installation is relocatable and can hold Debug and Release side by
side.

```cmake
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS libcrash_report EXPORT libcrash_report-targets
  FILE_SET HEADERS
  FILE_SET generated)
install(EXPORT libcrash_report-targets
  NAMESPACE   crash_report::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcrash_report)
configure_package_config_file(cmake/libcrash_report-config.cmake.in
  ${PROJECT_BINARY_DIR}/libcrash_report-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcrash_report)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/libcrash_report-config-version.cmake
  COMPATIBILITY ${libcrash_report_compatibility})
install(FILES
    ${PROJECT_BINARY_DIR}/libcrash_report-config.cmake
    ${PROJECT_BINARY_DIR}/libcrash_report-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libcrash_report)
```

The template of the package configuration:

```cmake
@PACKAGE_INIT@
include(CMakeFindDependencyMacro)
# public dependencies of libcrash_report, e.g. find_dependency(fmt 10)
include("${CMAKE_CURRENT_LIST_DIR}/libcrash_report-targets.cmake")
check_required_components(libcrash_report)
```

- **Export instead of handwritten find modules:** `install(EXPORT)` writes
  include paths, language standard, definitions and dependencies from the
  target properties. None of it has to be maintained twice.
- **Headers through the file sets:** the structure under `include/`
  follows the base dirs automatically. A separate `install(DIRECTORY)`
  could accidentally take `private/` or source files along.
- **`SameMajorVersion`, during 0.x `SameMinorVersion`:** this matches the
  `SOVERSION`. Semantic versioning lets a new major version break the API
  and ABI, and every new minor version while the major version is 0. With
  `SOVERSION 0` and `SameMajorVersion`, a program built against 0.1 would
  load a breaking 0.2 at run time, and `find_package(libcrash_report 0.1)` would
  accept 0.9.
- **`find_dependency` for public dependencies:** the exported target
  refers to their targets. Without `find_dependency`,
  `find_package(libcrash_report)` fails at the consumer on unknown targets.
- **`GNUInstallDirs` for every destination:** distributions use different
  paths, such as `lib` or `lib64`. The variables follow the platform, and
  the RPATH computation in the program package uses the same values.
- **`DEBUG_POSTFIX d`** (tested): without a postfix, Debug and Release
  install the same `lib/libcrash_report.a`. Afterwards,
  `libcrash_report-targets-debug.cmake` and `-release.cmake` pointed to the same
  Release file, and a Debug consumer silently linked against Release. With
  the postfix, Debug links against `libcrash_reportd.a` and Release against
  `libcrash_report.a`.
- **No absolute paths in the link interface:** according to
  [target\_link\_libraries](https://cmake.org/cmake/help/latest/command/target_link_libraries.html),
  populating `INTERFACE_LINK_LIBRARIES` with absolute paths is not
  advisable. Given as targets, dependencies keep the installation
  relocatable.
- **Install staging per preset** ([PRE-5](../spec/presets.md#pre-5)):
  `cmake --install build/dev` then needs no `--prefix`. The tests against
  the installation find their target in a fixed place, and nothing ends up
  in `/usr/local` by accident.

## The workspace {#workspace}

The workspace is a pure superbuild: it combines the packages and switches
on their tests, nothing more ([LAY-9](../spec/layout.md#lay-9),
[LAY-10](../spec/layout.md#lay-10)). No package depends on the
workspace; each can be built on its own (tested).

```cmake
cmake_minimum_required(VERSION 3.28...4.4)
# in-source guard as in every project() file
project(crash_report-workspace VERSION 0.1.0 LANGUAGES CXX)   # the release version

include(CTest)

set(LIBCRASH_REPORT_BUILD_TESTS ON)
set(CRASH_REPORT_BUILD_TESTS ON)

add_subdirectory(workspaces/greet)   # nested workspaces first
add_subdirectory(libcrash_report)           # producers before consumers
add_subdirectory(crash_report)
```

- **The workspace version is the release version:** see
  [releasing guide](releasing.md); the packages keep their own versions.
- **Why no targets in the workspace:** a target there would be part of no
  package and would be lost when a package is split off.
- **Why producers come first** ([LAY-11](../spec/layout.md#lay-11)):
  `if(NOT TARGET crash_report::crash_report)` only takes effect if `libcrash_report` has
  already been processed. Otherwise `crash_report` looks for an installation via
  `find_package` and finds none or an outdated one. Nested workspaces come
  before the root's own packages: their packages may be producers of the
  root's, never consumers ([LAY-13](../spec/layout.md#lay-13)).
- **Why packages know each other only by export name**
  ([CMK-13](../spec/cmake.md#cmk-13)): only the export name exists in the
  workspace and after installation alike. Anything else ties the package
  to the workspace.
- **Why no shared CMake helpers** ([LAY-5](../spec/layout.md#lay-5)): an
  `include(../cmake/…)` would make every package depend on the workspace.
- **Private headers stay reachable in the workspace:** a package's include
  path is its root, so a neighboring package also reaches
  `<libcrash_report/private/…>` (tested). Only the standalone build against the
  installation fails, which is why CI runs it
  ([standalone build](../spec/enforcement.md#standalone)). A workaround is
  possible: copy public headers with `configure_file(COPYONLY)` into a
  staging directory and export only that. It works (tested), but costs a
  CMake rerun on every header change, and consumers compile against
  copies. The template therefore does not use it.

## Presets {#presets}

The build policy lives in presets ([PRE-1](../spec/presets.md#pre-1)), in
one file, `CMakePresets.policy.json`, which every workspace's
`CMakePresets.json` includes and which is the same, byte for byte, in
every workspace ([PRE-3](../spec/presets.md#pre-3)). Three hidden building
blocks provide what is shared: `base` (generator, directories,
`CMAKE_CXX_EXTENSIONS=OFF`), `vcpkg` (toolchain, inherited by `base`) and
`flags` (warnings). The visible presets
([PRE-4](../spec/presets.md#pre-4)) combine them into concrete builds:
`dev` for daily work and clangd, `shared` to check exports and RPATH, `ci`
with `-Werror` and no absolute paths in the objects, `multi` with both
configurations in one tree, `tidy` with clang-tidy on every compiled file
(in a pull request only on the affected files,
[QA-4](../spec/quality.md#qa-4)), `asan` with the
sanitizers, `docs` for the docs site and `fuzz` for the fuzz targets.

```json
{
  "name": "base", "hidden": true,
  "inherits": ["vcpkg"],
  "generator": "Ninja",
  "binaryDir": "${sourceDir}/build/${presetName}",
  "installDir": "${sourceDir}/build/${presetName}-install",
  "cacheVariables": { "CMAKE_EXPORT_COMPILE_COMMANDS": "ON", "CMAKE_CXX_EXTENSIONS": "OFF" }
},
{
  "name": "flags", "hidden": true,
  "environment": { "WARNING_FLAGS": "-Wall -Wextra -Wpedantic -Wconversion -Wdate-time -Wvla" },
  "cacheVariables": { "CMAKE_CXX_FLAGS": "$env{WARNING_FLAGS}" }
},
{
  "name": "ci", "inherits": ["base", "flags"],
  "cacheVariables": {
    "CMAKE_CXX_FLAGS": "$env{WARNING_FLAGS} -ffile-prefix-map=${sourceDir}/=",
    "CMAKE_BUILD_TYPE": "Release",
    "BUILD_SHARED_LIBS": "OFF",
    "CMAKE_COMPILE_WARNING_AS_ERROR": "ON"
  }
}
```

The warning flags are written once, as the variable `WARNING_FLAGS` in the
environment of `flags`. A preset cannot append to `CMAKE_CXX_FLAGS`, only
replace it, so `ci`, `asan`, `docs` and `fuzz` begin theirs with
`$env{WARNING_FLAGS}`: CMake expands it from the preset's inherited
environment, which wins over a variable of the same name in the shell
*(tested with CMake 3.28 and 4.5)*. A flag added to `flags` reaches every
preset. `fuzz` is enabled only when `CXX` names Clang (a `condition` in
`fuzz-policy`): with GCC, the libFuzzer flags would already fail CMake's
compiler check, with a message that does not say why.
`ci` adds the prefix map for reproducible builds
([QA-2](../spec/quality.md#qa-2)). `asan` adds
`-fno-sanitize-recover=undefined`, so that undefined behavior fails the
test instead of only printing. `fuzz` instruments all code for libFuzzer
(`fuzzer-no-link`); only the fuzz targets link libFuzzer's `main`
(`-fsanitize=fuzzer`, in `<pkg>_add_fuzz_target()`). `docs` is the
coverage build of the docs site: `-fprofile-update=atomic` keeps the
counters exact when tests run code on several threads, and its test preset
writes the JUnit report (`build/docs/test-results.xml`) the test-evidence
page is generated from. The flags themselves are in
`CMakePresets.policy.json`.

- **Shared settings in hidden presets:** generator, directories and
  warnings are stated once. A new preset inherits them and names only what
  differs.
- **Why warnings belong to the presets, not the packages:** the warning
  level is chosen by whoever builds. Packages without warning logic of
  their own stay self-contained, and consumers inherit no warnings. The
  downside: the flags also hit dependencies built from source (FetchContent,
  submodules); see
  [External dependencies](dependencies.md#source-builds).
- **Why `-Werror` in `ci` and `docs`, and in CI** ([PRE-6](../spec/presets.md#pre-6)):
  `dev`, `shared`, `multi` and `asan` stay buildable locally when a new
  compiler brings new warnings; CI configures them with
  `-DCMAKE_COMPILE_WARNING_AS_ERROR=ON`, so a warning that only one of
  them shows (a shared build's, a sanitizer's, a Debug configuration's)
  still fails the pull request. `multi` is configured that way first; its
  workflow preset keeps the cached value. `ci` and `docs` set it
  themselves: they are what CI and the docs site build, the same locally.
  `CMAKE_COMPILE_WARNING_AS_ERROR` is a CMake mechanism instead of a raw
  flag, with the escape hatch `cmake --compile-no-warning-as-error`.
- **Static and shared as separate presets:** `BUILD_SHARED_LIBS` decides
  the library type at configure time, so only a tree of its own per
  variant tests both. The RPATH error only became visible with a shared
  build against the installation.
- **CI through workflow presets:** `cmake --workflow --preset ci`
  configures, builds and tests in one call; `multi` and `docs` work the
  same way. CI needs no script of its own for these steps, and exactly the
  same runs locally.
- **Why presets only in workspaces** ([PRE-2](../spec/presets.md#pre-2)):
  presets of their own per package would duplicate the build policy.
  Single packages are built from the command line with
  `-B build/<package>`, or all of them with
  `.github/scripts/standalone-build.sh`. A nested workspace has presets,
  because it must build with them on its own before it moves out.
- **Why one policy file copied byte for byte**
  ([PRE-3](../spec/presets.md#pre-3)): a nested workspace needs the same
  policy as the root; one file copied byte for byte is checked exactly,
  while a copy of the whole presets file could only be compared by telling
  package variables apart by name. `docs` and `fuzz` cannot live in the
  policy file: a preset may refer only to presets of its own file or of
  files it includes, and CMake stops with "is not reachable from the
  preset's file" when a test preset `docs` there names the configure preset
  `docs` of the including file (tested, CMake 4.5.1). The root builds the
  nested workspaces too, so its file also names their packages' options. A
  project without `workspaces/` may keep a single `CMakePresets.json`
  ([backward compatibility](nested-workspaces.md#backward-compatibility)).

```json
{
  "version": 6,
  "include": ["CMakePresets.policy.json"],
  "configurePresets": [
    { "name": "docs", "inherits": ["docs-policy"],
      "cacheVariables": { "LIBCRASH_REPORT_BUILD_API_DOCS": "ON", "LIBGREET_BUILD_API_DOCS": "ON" } },
    { "name": "fuzz", "inherits": ["fuzz-policy"],
      "cacheVariables": { "LIBCRASH_REPORT_FUZZING": "ON" } }
  ],
  "buildPresets": [
    { "name": "docs", "configurePreset": "docs", "targets": ["all", "libcrash_report_api_docs", "libgreet_api_docs"] },
    { "name": "fuzz", "configurePreset": "fuzz" }
  ]
}
```

**Personal settings** ([PRE-7](../spec/presets.md#pre-7)) are decisions
of individual developers: compiler caches, build paths, local toolchains.
A user preset inherits from `CMakePresets.json`; for ccache:

```json
{ "version": 6,
  "configurePresets": [ { "name": "dev-ccache", "inherits": "dev",
      "cacheVariables": { "CMAKE_CXX_COMPILER_LAUNCHER": "ccache" } } ] }
```

Tested: the second build gives 8 of 8 cache hits; the cache is under
`~/.cache/ccache`. Ninja job pools go there too, for example
`CMAKE_JOB_POOLS=link=1` and `CMAKE_JOB_POOL_LINK=link` to limit parallel
link steps with LTO or scarce RAM, which depends on the machine. Tested:
all 6 link steps land in the pool; Makefiles ignore the variables with a
warning.

Common commands:

```sh
export VCPKG_ROOT=~/vcpkg
cmake --workflow --preset ci
cmake --preset tidy && cmake --build --preset tidy
# only what the branch changes, as in a pull request:
python3 .github/scripts/tidy-changed.py --build-dir build/tidy --base origin/main --head HEAD
```

## Generators and C++ modules {#generators}

The directory structure is independent of the generator: the template
builds with Ninja, Ninja Multi-Config and Unix Makefiles without changes
(tested). The default is Ninja with one configuration per tree; modules
require Ninja or Visual Studio.

| Generator | Configurations per tree | C++ modules | `compile_commands.json` | Status |
| --- | --- | --- | --- | --- |
| Ninja | one (`CMAKE_BUILD_TYPE`) | yes | yes | default, tested |
| Ninja Multi-Config | several, chosen at build time | yes | yes, every file once per configuration | preset `multi`, tested |
| Unix Makefiles | one | no, stops at configure time | yes | tested |
| Visual Studio 17 2022 / 18 2026 | several | yes | no | according to the documentation, not tested |

- **Ninja as the default:** one tree corresponds to exactly one
  configuration, and `compile_commands.json` contains every file once.
  Ninja compares command lines, not just timestamps, and reliably
  rebuilds after flag changes.
- **Ninja Multi-Config for frequent switches between Debug and Release:**
  both configurations share one configured tree. Tested along the way:
  `CMAKE_BUILD_TYPE` is ignored, and CMake warns with "unused";
  `build-Debug.ninja` and `build-Release.ninja` are created, and the
  artifacts are under `<target-dir>/Debug/` or `Release/`; `ctest` without
  `-C` does not run the tests, so the test presets set `"configuration"`;
  `compile_commands.json` lists every file twice, so `.clangd` points to
  `build/dev`.
- **The generator is fixed in the preset**
  ([PRE-5](../spec/presets.md#pre-5)): an existing tree cannot be switched
  over; CMake stops with "Does not match the generator used previously"
  (tested).
- **Why `cmake --build`, `ctest` and `cmake --install`**
  ([CMK-17](../spec/cmake.md#cmk-17)), tested: a bare `ninja` builds only
  Debug in the multi-config tree and finds no `build.ninja` in a Makefiles
  tree. `cmake --build` works in every tree and takes `--config`.
- **`compile_commands.json` exists only with Makefile and Ninja
  generators:** according to
  [CMAKE\_EXPORT\_COMPILE\_COMMANDS](https://cmake.org/cmake/help/latest/variable/CMAKE_EXPORT_COMPILE_COMMANDS.html),
  other generators ignore the option. With Visual Studio, clangd would get
  no database.
- **C++ modules** ([CMK-18](../spec/cmake.md#cmk-18)): according to
  [cmake-cxxmodules](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html),
  they need Ninja 1.11 or newer and the MSVC toolset 14.34+, Clang 16+ or
  GCC 14+. Tested: GCC 13.3 is rejected, because the compiler cannot
  determine the import graph; GCC 14.2 and Clang 18.1 build and test a
  module in a `CXX_MODULES` file set; Unix Makefiles reject modules at
  configure time.

```cmake
target_sources(libmod
  PRIVATE libmod/core.cpp
  PUBLIC  FILE_SET CXX_MODULES BASE_DIRS ${PROJECT_SOURCE_DIR} FILES libmod/core.cppm)
```

- **Why not `import std;` yet:** the CMake documentation on modules
  describes the support as experimental even in version 4.4, enabled
  through `CMAKE_EXPERIMENTAL_CXX_IMPORT_STD`. No project structure should
  build on it.

## Transient directories {#transient-directories}

Everything a build creates lives under one ignored directory `build/` in
the workspace root ([LAY-15](../spec/layout.md#lay-15)); nothing is
created in the package directories. After all builds of the tests, no new
file existed outside `build/` (tested). The docs site is the exception: it
is built into `site/`, from pages generated into `docs/tests/` and
`docs/project/`, all three ignored and never checked in.

```
build/
├── dev/              # binaryDir: CMakeCache.txt, CMakeFiles/, generated headers,
│                     #   Testing/, _deps/, vcpkg_installed/, compile_commands.json
├── dev-install/      # installDir: target of the tests against the installation
├── shared/  shared-install/
├── ci/      ci-install/
├── multi/            # build-Debug.ninja, build-Release.ninja, …/Debug/, …/Release/
├── multi-install/    # both configurations; libraries carry DEBUG_POSTFIX "d"
├── tidy/  asan/  docs/  fuzz/   # and their *-install/ directories
├── libcrash_report/ …       # builds of single packages: cmake -S libcrash_report -B build/libcrash_report
├── standalone/       # .github/scripts/standalone-build.sh: every package on its own
└── layout-fixtures/  # the layout checker's fixture trees, put together for its tests

workspaces/greet/build/<preset>/   # a nested workspace built on its own with its presets
```

- **One `build/` in the workspace instead of next to the source tree:**
  presets, IDEs and clangd find everything without additional
  configuration, and `.gitignore` needs one line. A dev container or Docker
  volume that mounts only the workspace also contains the builds. The
  downside: tools that do not respect `.gitignore` see the artifacts;
  Docker needs a `.dockerignore`.
- **Build trees elsewhere only through a user preset**, for example with
  `"binaryDir": "${sourceParentDir}/${sourceDirName}-build/${presetName}"`
  (tested): a personal preference, so not in the shared presets.
- **Why an in-source guard in every file with `project()`**
  ([CMK-2](../spec/cmake.md#cmk-2)): the workspace, the packages and the
  `tests/` projects, twelve files in the template (five in the root
  workspace, seven in `workspaces/greet/`). An in-source build
  otherwise runs through without a warning and puts generated headers next
  to the real ones (tested). `CMAKE_DISABLE_IN_SOURCE_BUILD` is no
  alternative: the variable is missing from the CMake 4.4.5 documentation,
  and it has no effect, neither in the `CMakeLists.txt` nor through `-D`
  (tested). When the run stops, `CMakeCache.txt` and `CMakeFiles/` already
  exist, which is why the message names them.
- **Single packages build into `build/<package>`:** then the one
  `.gitignore` line covers them too. A build tree below the package root
  would work thanks to the second file set, but would lie in the public
  include path.
- **clangd through a committed `.clangd`** with
  `CompileFlags: CompilationDatabase: build/dev` (tested): clangd loads
  `build/dev/compile_commands.json` and reports 0 errors; without
  `.clangd`, it falls back to a default command and reports 3 errors. A
  symlink in the source tree is not needed. The index ends up in
  `.cache/clangd/`, which is ignored.
- **Compiler caches keep their default location outside the tree:** the
  cache benefits all workspaces and build trees on the machine. Tested:
  `~/.cache/ccache`; nothing was created in the workspace. They are
  switched on with `CMAKE_CXX_COMPILER_LAUNCHER` in a user preset.
- **vcpkg dependencies per preset under `build/`:** every preset installs
  into `build/<preset>/vcpkg_installed/`; binary and registry cache stay
  in `~/.cache/vcpkg/` (tested). `/vcpkg_installed/` is still in
  `.gitignore`, because a manually run `vcpkg install` in the workspace
  root creates it there.
- **CTest output stays in the build tree:** `Testing/` is created in the
  respective `binaryDir`, so test results belong to exactly one build and
  disappear with it.

The ignored paths are listed in `.gitignore`.

## Sources

- [P1204R0: Canonical Project Structure](https://open-std.org/JTC1/SC22/WG21/docs/papers/2018/p1204r0.html), Boris Kolpackov, 2018
- [CMake: target\_sources](https://cmake.org/cmake/help/latest/command/target_sources.html)
- [CMake: target\_link\_libraries](https://cmake.org/cmake/help/latest/command/target_link_libraries.html)
- [CMake: add\_custom\_target](https://cmake.org/cmake/help/latest/command/add_custom_target.html)
- [CMake: CMAKE\_EXPORT\_COMPILE\_COMMANDS](https://cmake.org/cmake/help/latest/variable/CMAKE_EXPORT_COMPILE_COMMANDS.html)
- [CMake: cmake-cxxmodules(7)](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html)
- [Effective Modern CMake](https://gist.github.com/mbinna/c61dbb39bca0e4fb7d1f73b0d66a4fd1), summary by Manuel Binna, around 2017
- [HSF Training: Project Structure](https://hsf-training.github.io/hsf-training-cmake-webpage/06-projectstructure/index.html)
- [Abseil Tip of the Week #130: Namespace Naming](https://abseil.io/tips/130), against deeply mirrored namespaces
- [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html), section Namespace Names
- Own tests with the template `crash-report-cpp` (CMake 4.4.5, GCC 13.3 and 14.2, Clang 18.1, Linux)
