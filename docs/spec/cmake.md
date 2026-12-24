# CMake

Rules for the `CMakeLists.txt` of packages: targets, names, file sets,
installation and export. The examples use the library package `libcrash_report`
(namespace `crash_report`, export `crash_report::crash_report`) and the program package
`crash_report`; `<pkg>` stands for a package name, `<PKG>` for it in capitals,
`<ns>` for the namespace. Keywords and the rule format:
[specification](index.md). Reasons: [structure guide](../guide/structure.md).

## Every file with `project()`

### CMK-1: A version range, not a fixed minimum {#cmk-1}

Every `CMakeLists.txt` that calls `project()` MUST begin with
`cmake_minimum_required(VERSION 3.28...<max>)`, a range whose minimum is
3.28; the template uses `3.28...4.4`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [The library's CMakeLists.txt](../guide/structure.md#library-cmakelists)

### CMK-2: An in-source guard before `project()` {#cmk-2}

Every `CMakeLists.txt` that calls `project()` MUST stop with
`message(FATAL_ERROR)` before `project()` when
`CMAKE_CURRENT_SOURCE_DIR` equals `CMAKE_CURRENT_BINARY_DIR`, and the
message MUST name `CMakeCache.txt` and `CMakeFiles/` for deletion.

- *Enforced by:* [CMake configure step](enforcement.md#configure);
  [review](enforcement.md#review)
- *Rationale:* [Transient directories](../guide/structure.md#transient-directories)

### CMK-3: Packages and workspaces have a version {#cmk-3}

The `project()` call of a package and of a workspace MUST state a
`VERSION`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [The library's CMakeLists.txt](../guide/structure.md#library-cmakelists)

## Targets

### CMK-4: CMake is target-based {#cmk-4}

Build requirements MUST be set with `target_*` commands and an explicit
`PUBLIC`, `PRIVATE` or `INTERFACE`. Directory-wide commands
(`include_directories`, `link_directories`, `link_libraries`,
`add_compile_options`, `add_compile_definitions`, `add_definitions`,
`add_link_options`) MUST NOT be used.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Principles](../guide/structure.md#principles)

### CMK-5: Every file is listed {#cmk-5}

Sources and headers MUST be listed explicitly; `file(GLOB)` and
`file(GLOB_RECURSE)` MUST NOT be used for them.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Headers and file sets](../guide/structure.md#file-sets)

### CMK-6: The language standard is a target requirement {#cmk-6}

A target MUST request its language standard with
`target_compile_features(<target> PUBLIC cxx_std_<n>)` (or `c_std_<n>`).
`CMAKE_CXX_STANDARD` and `CMAKE_C_STANDARD` MUST NOT be set.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [The library's CMakeLists.txt](../guide/structure.md#library-cmakelists)

### CMK-7: Names {#cmk-7}

The names of a library package `lib<name>` MUST follow this table:

| Element | Name | Example |
| --- | --- | --- |
| package, directory, `project()`, CMake target, `find_package` name | `lib<name>` | `libcrash_report` |
| library file | `OUTPUT_NAME <name>` | `libcrash_report.a`, `libcrash_report.so.0.1` |
| Debug library file | `DEBUG_POSTFIX d` | `libcrash_reportd.a` |
| export and alias | `<ns>::<name>`, with `EXPORT_NAME <name>` and `NAMESPACE <ns>::` | `crash_report::crash_report` |
| package configuration | `lib<name>-config.cmake`, `lib<name>-config-version.cmake` | `libcrash_report-config.cmake` |
| macros | `<PKG>_` prefix, the package name in capitals | `LIBCRASH_REPORT_EXPORT` |
| unit test targets | the source path relative to the package root, `/` replaced by `.`, `.cpp` dropped | `libcrash_report.core.text.test` |
| fuzz target targets | the same scheme | `libcrash_report.core.text.fuzz` |
| functional test targets | `<pkg>-tests.<test directory>` | `libcrash_report-tests.basics` |
| tests of a program | `<pkg>-tests.<what it checks>` | `crash_report-tests.default-name` |
| test switch | `<PKG>_BUILD_TESTS` | `LIBCRASH_REPORT_BUILD_TESTS` |

A program package carries no `lib` prefix and no `DEBUG_POSTFIX`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Naming](../guide/structure.md#naming)

### CMK-8: The library target {#cmk-8}

A library MUST be created with `add_library(<pkg>)` without a type, with
an alias `add_library(<ns>::<name> ALIAS <pkg>)`, and with the properties
`OUTPUT_NAME`, `EXPORT_NAME`, `DEBUG_POSTFIX` (CMK-7), `VERSION`
(the project version), `SOVERSION` (its major version, and while that is
0, `0.<minor>`),
`CXX_VISIBILITY_PRESET hidden` and `VISIBILITY_INLINES_HIDDEN ON`. Its
export header MUST come from `generate_export_header()` with
`BASE_NAME <pkg>`, and a static build MUST define `<PKG>_STATIC_DEFINE`
publicly.

- *Enforced by:* [unit and functional tests](enforcement.md#tests)
  (preset `shared`); [review](enforcement.md#review)
- *Rationale:* [The library's CMakeLists.txt](../guide/structure.md#library-cmakelists)

### CMK-9: File sets {#cmk-9}

A library MUST list its public headers in `PUBLIC FILE_SET HEADERS` with
`BASE_DIRS ${PROJECT_SOURCE_DIR}`, the headers it generates at configure
time in `PUBLIC FILE_SET generated TYPE HEADERS` with
`BASE_DIRS ${PROJECT_BINARY_DIR}` (written to
`${PROJECT_BINARY_DIR}/<pkg>/`), and the headers of `private/` in
`PRIVATE FILE_SET private TYPE HEADERS`. The headers the build generates
from an input have a file set of their own ([CMK-19](#cmk-19)).

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review)
- *Rationale:* [Headers and file sets](../guide/structure.md#file-sets)

### CMK-10: Generated files {#cmk-10}

Content that depends only on the configuration MUST be generated at
configure time (`configure_file`, `generate_export_header`). Content that
arises during the build MUST be generated with `add_custom_command(OUTPUT)`,
never by an `add_custom_target` that writes the file. Generated files MUST
go into the binary directory; the only exception is [CMK-21](#cmk-21).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Headers and file sets](../guide/structure.md#file-sets)

### CMK-11: Subdirectories add files, nothing else {#cmk-11}

The package's `CMakeLists.txt` MUST create the target, its file sets and
its properties, and MUST list the files of every subdirectory that is
always built. A subdirectory MUST have a `CMakeLists.txt` of its own only
if it is added conditionally, and that file MUST only add sources, header
`FILES`, unit tests and fuzz targets to the package's target. A
subdirectory that needs dependencies, settings or consumers of its own
MUST become a package.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Subdirectories](../guide/structure.md#subdirectories)

### CMK-12: The program package {#cmk-12}

A program package MUST put everything except `main()` into an `OBJECT`
library `<pkg>_objects` with a `PUBLIC` header file set, link the program
and its unit tests against it, and give the program a relative
`INSTALL_RPATH` from its `bin` to its `lib` directory, computed from
`GNUInstallDirs`.

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review)
- *Rationale:* [Program package](../guide/structure.md#program-package)

### CMK-13: Packages know each other by export name only {#cmk-13}

A package MUST use another package only through its export name, obtained
with `if(NOT TARGET <ns>::<name>) find_package(<pkg> <version> CONFIG REQUIRED) endif()`.
It MUST NOT use another package's target name, path or variables.

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review)
- *Rationale:* [The workspace](../guide/structure.md#workspace)

## Sources generated from an input

### CMK-19: Where they go {#cmk-19}

The sources a build generates from an input of the package, such as a
schema or a file in a language of our own, MUST be written below
`${PROJECT_BINARY_DIR}/generated/`, at the path of the input relative to
the package root and under its name, with the extension replaced or
extended: `libcrash_report/api/order.proto` becomes
`generated/libcrash_report/api/order.pb.h` and is included as
`<libcrash_report/api/order.pb.h>`. They MUST NOT be checked in; the only
exception is [CMK-21](#cmk-21). Their headers MUST form the file set
`tool_generated` of type `HEADERS` with
`BASE_DIRS ${PROJECT_BINARY_DIR}/generated`: `PUBLIC`, and installed with
the library, if consumers or public headers include them, otherwise
`PRIVATE`.

- *Enforced by:* [standalone build](enforcement.md#standalone) (a public
  header that is not installed); [review](enforcement.md#review)
- *Rationale:* [Where the output goes](../guide/generated-sources.md#output)

### CMK-20: Every generated file is declared {#cmk-20}

Every file a generator writes for the build MUST be named in the `OUTPUT`
of its command and listed in the target, a source as `PRIVATE`, a header
in its file set; another target of the package that includes a `PRIVATE`
header MUST list it in a file set of its own. The command's `DEPENDS` MUST
name the input and the generator, and every other file the generator reads
MUST be in `DEPENDS` or reported in a `DEPFILE`. A generator of our own
MUST derive the names of its outputs from the name of its input alone, by
appending an extension to the whole name: `texts.phrases` becomes
`texts.phrases.hpp`.

- *Enforced by:* [compiler warnings as errors](enforcement.md#compile) (a
  source that is not declared is missing at link time);
  [review](enforcement.md#review)
- *Rationale:* [How the build learns what to compile](../guide/generated-sources.md#declared)

### CMK-21: A generated source is checked in only without its generator {#cmk-21}

A generated source MAY be checked in only if the build cannot generate it,
because it has no access to the input or to the generator. It MUST then
live in `<pkg>/<pkg>/` like every other source, its generator in `tools/`,
and its first comment MUST name the generator, the input and the version
of the input, and say that the file is not edited by hand.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Generated sources that are checked in](../guide/generated-sources.md#checked-in)

### CMK-22: A generator that packages run is exported {#cmk-22}

A program package whose program another package runs in its build MUST
export it as `<ns>::<name>`: with
`add_executable(<ns>::<name> ALIAS <name>)`, and installed with
`install(TARGETS <name> EXPORT <name>-targets)`, `install(EXPORT …)`, a
package configuration and a version file as in [CMK-14](#cmk-14). The
other package MUST find it as in [CMK-13](#cmk-13) and MUST name it by its
export name in `COMMAND` and `DEPENDS`, never by a path.

- *Enforced by:* [standalone build](enforcement.md#standalone) (without
  the export, the other package does not configure);
  [review](enforcement.md#review)
- *Rationale:* [The generator](../guide/generated-sources.md#generator)

## Installation

### CMK-14: The installation is the contract {#cmk-14}

A library MUST install with `install(TARGETS … EXPORT <pkg>-targets
FILE_SET HEADERS FILE_SET generated)` and `install(EXPORT … NAMESPACE <ns>::)`,
a package configuration from `configure_package_config_file()` and a
version file from `write_basic_package_version_file()` whose
`COMPATIBILITY` matches the `SOVERSION` (`SameMinorVersion` while the
major version is 0, `SameMajorVersion` from 1.0 on), all under `${CMAKE_INSTALL_LIBDIR}/cmake/<pkg>`.
Every destination MUST come from `GNUInstallDirs`. Headers MUST be
installed only through their file sets.

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review)
- *Rationale:* [Installation and package export](../guide/structure.md#installation)

### CMK-15: Public dependencies travel with the package {#cmk-15}

The package configuration MUST call `find_dependency()` for every
dependency a library links `PUBLIC` or `INTERFACE`. Dependencies MUST be
linked as targets, never as absolute paths.

- *Enforced by:* [standalone build](enforcement.md#standalone);
  [review](enforcement.md#review)
- *Rationale:* [Installation and package export](../guide/structure.md#installation)

### CMK-16: A library has an API reference {#cmk-16}

A library package MUST provide `option(<PKG>_BUILD_API_DOCS … OFF)`,
which includes `cmake/<pkg>-api-docs.cmake`; that file MUST add the target
`<pkg>_api_docs`, built by Doxygen from the public headers, those
generated at configure time included, and `docs/<pkg>.dox`. The preset
`docs` switches the option on.

- *Enforced by:* [site build](enforcement.md#site-build)
- *Rationale:* [The library's CMakeLists.txt](../guide/structure.md#library-cmakelists)

## Generators

### CMK-17: Build through CMake, not the generator {#cmk-17}

Scripts and instructions SHOULD build, test and install with
`cmake --build`, `ctest` and `cmake --install`, not by calling `ninja` or
`make` directly.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Generators](../guide/structure.md#generators)

### CMK-18: C++ modules {#cmk-18}

A module interface unit MUST be listed in a `CXX_MODULES` file set. A
package with modules MUST build with Ninja 1.11 or newer and GCC 14,
or Clang 16 or newer ([TOOL-5](toolset.md#tool-5) lists the tested
compilers). `import std;` MUST NOT be used.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Generators](../guide/structure.md#generators)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Principle 2 | CMake structure guide, "Principles" | CMK-4 |
| Principle 4 | CMake structure guide, "Principles" | CMK-14; [TEST-3](testing.md#test-3) |
| Library package, items 1 to 8 | CMake structure guide | CMK-1, CMK-2, CMK-3, [TEST-4](testing.md#test-4), CMK-8, CMK-10, CMK-6, CMK-16 |
| V4 | `docs/VCPKG.md` | CMK-15 |
