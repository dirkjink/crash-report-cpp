# External dependencies

Where third-party libraries come from, and how a dependency that is built
from source stays out of the way of the workspace's build policy. The rules
are [DEP-7 to DEP-12](../spec/dependencies.md#using-a-dependency); git
submodules, vcpkg and overlay ports have guides of their own:
[git submodules](submodules.md), [vcpkg](vcpkg.md),
[overlay ports](overlay-ports.md).

## Choosing a source {#sources}

| Source | Use when | Guide |
| --- | --- | --- |
| Installed packages (distribution, SDK) | The platforms are known and their package versions fit | None: `find_package` finds them |
| vcpkg (enabled) | Several dependencies, transitive ones, several platforms, or exact versions | [vcpkg](vcpkg.md) |
| Git submodule | Few dependencies that already have install rules, or code that must be built from a reviewed commit | [Git submodules](submodules.md) |
| FetchContent | Only where neither of the above fits | [FetchContent](#fetchcontent), below |

Prebuilt comes first ([DEP-8](../spec/dependencies.md#dep-8)): a
prebuilt dependency is not compiled with the workspace's warnings. CMake
treats the include directories of imported targets as system directories,
so their headers produce no warnings in our code, and the dependency is not
built again in every build tree.

The structure needs no package manager: packages only see `find_package`,
wherever the dependency comes from. vcpkg pays off with several or
transitive dependencies, several platforms or exactly pinned versions. In
the JetBrains survey 2025, 36 % of C++ developers used a system package
manager, 35 % built library sources along with their own, 11 % used vcpkg
and 6 % Conan. In the ISO C++ survey 2024, 68.54 % stated that library
source code is part of their own build; the survey does not tell
submodules from other ways.

## Export names {#export-names}

A package refers to a dependency only through its export name
([DEP-7](../spec/dependencies.md#dep-7)), exactly as it refers to a
sibling package:

```cmake
if(NOT TARGET warny::warny)
  find_package(warny 1.2 CONFIG REQUIRED)
endif()
target_link_libraries(libcrash_report PRIVATE warny::warny)
```

That form works with every source in the table, so the choice is a
workspace decision and can change without touching a package *(tested with
a submodule and with vcpkg)*. Built on its own, `libcrash_report` finds an
installed `warny` through `find_package` *(tested)*; the package stays
self-contained. Enabling vcpkg changed no package file; adding a
dependency changed only `find_package`, `target_link_libraries` and
`find_dependency` *(tested)*.

An exported library that links a dependency publicly lists it in its
package configuration, one `find_dependency()` per dependency
([CMK-15](../spec/cmake.md#cmk-15)); without it, `find_package(libcrash_report)`
fails at the consumer ([structure guide](structure.md#installation)).

## Source builds and the build policy {#source-builds}

A dependency built from source in the workspace, as a submodule or with
FetchContent, is added as `SYSTEM` inside a `block()` that switches the
build policy off for it ([DEP-9](../spec/dependencies.md#dep-9)):

```cmake
include(FetchContent)
FetchContent_Declare(warny
  URL https://example.org/warny-1.0.tar.gz
  URL_HASH SHA256=<hash of the archive>
  SYSTEM)
block()
  set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)   # the dependency may warn ...
  string(APPEND CMAKE_CXX_FLAGS " -w")      # ... and stays silent; other flags kept
  set(CMAKE_CXX_CLANG_TIDY "")              # the tidy preset skips its sources
  FetchContent_MakeAvailable(warny)
endblock()
```

The warnings of the presets apply to every target in the tree, embedded
dependencies included. The test used a dependency with warnings in a
source and a header, built with the preset `ci` (`-Werror`):

| Inclusion | What fails under `-Werror` |
| --- | --- |
| no measure | our own translation unit (through the dependency's header) and the dependency's |
| only `SYSTEM` | the dependency's translation unit |
| only `block()` | our own translation unit |
| `SYSTEM` and `block()` | nothing; our own code with a warning still fails, as intended |

`SYSTEM` makes the dependency's headers system headers for its users. The
`block()` applies to every target created inside it, and none of its
settings reach our packages. `-w` is appended instead of clearing
`CMAKE_CXX_FLAGS`, so ABI-relevant flags such as the sanitizers are kept:
the `asan` preset still compiles the dependency with `-fsanitize`
*(tested)*. `-w` applies to GCC and Clang.

**clang-tidy.** The preset `tidy` sets `CMAKE_CXX_CLANG_TIDY` for the
whole tree, and CMake copies it into every target it creates, the
dependency's included. Without the empty value in the `block()`, the build
fails on clang-tidy's findings in the dependency's sources, and without
`SYSTEM` on one of its headers while compiling our own code. With both,
the build passes; clang-tidy still runs on every translation unit of our
own and on none of the dependency's *(tested with FetchContent and with a
submodule)*.

A dependency from vcpkg needs none of this: it arrives prebuilt, as an
imported target with system include directories. `ci` with `-Werror`,
`tidy`, `asan`, `shared` and `multi` pass with it *(tested)*.

## FetchContent {#fetchcontent}

FetchContent is the CMake-level alternative to a submodule: the same
`block()`, `SYSTEM` in `FetchContent_Declare`, and a pin
([DEP-10](../spec/dependencies.md#dep-10)): a commit SHA as `GIT_TAG`, or
a URL with `URL_HASH`. Its price is network access at configure time and a
`_deps/` of its own in every build tree, where vcpkg restores a dependency
from its binary cache.

**Never share `_deps/` between build trees.** Every preset keeps the
default `${CMAKE_BINARY_DIR}/_deps`. That directory also holds the
dependencies' build directories; if a GCC and a Clang tree shared one,
both would write the same object files *(tested)*:

- With Ninja, every switch between the trees compiled the dependency
  again, five times in a row.
- With Makefiles, the GCC tree did not compile again after the Clang
  build. It linked a `libwarny.a` that Clang had built, as its `.comment`
  section showed.

## Dependencies of exported libraries {#install-rules}

An exported library links only dependencies that have install rules of
their own, `install(EXPORT)` and a version file
([DEP-11](../spec/dependencies.md#dep-11)); its package configuration
calls `find_dependency(<name> <version>)`. Without `install(EXPORT)` in
the dependency, configuring fails in static and shared builds ("requires
target "warny" that is not in any export set"); without a version file,
`find_dependency(warny 1.2)` fails at the consumer *(both tested)*. If a
dependency has no install rules, only programs and tests use it, or a fork
of our own adds them.

## Vendoring {#vendoring}

Copying the sources of a library into the repository is not one of the
sources above ([DEP-12](../spec/dependencies.md#dep-12)). The library then
leaves vcpkg's SBOM and the vulnerability scan, and nothing records which
upstream version the copy came from. To change a library, use an
[overlay port](overlay-ports.md) or a fork as a submodule.

## When not to use a submodule {#when-not-submodule}

- A package manager provides the dependency: use `find_package`, with
  distribution packages or vcpkg.
- An exported library needs a dependency without install rules
  ([DEP-11](../spec/dependencies.md#dep-11)).
- A repository of our own that is developed together with this one: it is
  a package of the workspace ([DEP-14](../spec/dependencies.md#dep-14)).
- FetchContent fits better only where a submodule cannot be used and no
  package manager has the dependency.
