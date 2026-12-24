# Adding code

How to add a source, a subdirectory, a package or a nested workspace. Each
step names the rule it follows; the reasons are in the
[structure guide](structure.md) and the [testing guide](testing.md).

## A source or header

List it in the package's `CMakeLists.txt`, in `target_sources()`, next to
the files of the same kind ([CMK-5](../spec/cmake.md#cmk-5)); a public
header goes into the file set `HEADERS`, a header of `private/` into the
file set `private` ([CMK-9](../spec/cmake.md#cmk-9)). Its unit test is a
`*.test.cpp` next to it, registered with `<pkg>_add_unit_test()`
([TEST-1](../spec/testing.md#test-1)), and opens with a rationale block
([TEST-7](../spec/testing.md#test-7)).

## A generated source

Put the input, such as a schema, beside the code that uses it
([LAY-3](../spec/layout.md#lay-3)) and copy the section "Sources generated
from an input" of `workspaces/greet/libgreet/CMakeLists.txt`: the command
with every file it writes in `OUTPUT` ([CMK-20](../spec/cmake.md#cmk-20)),
the output below `generated/` in a file set of its own
([CMK-19](../spec/cmake.md#cmk-19)), and the properties that keep
clang-tidy out ([QA-12](../spec/quality.md#qa-12)). The reasons, and the
same for Protobuf: [generated sources](generated-sources.md).

## A subdirectory

List its files in the package's `CMakeLists.txt`. Give it a
`CMakeLists.txt` of its own only if it is added conditionally, and let
that file add only sources, header `FILES`, unit tests and fuzz targets
([CMK-11](../spec/cmake.md#cmk-11)). Whether it opens a nested namespace:
[CODE-15 and CODE-16](../spec/code.md#code-15). If it needs dependencies, settings or consumers of its own,
make it a package instead.

## A package {#package}

The template's `libcrash_report` and `crash_report` are complete examples; copy the one
of the same kind and rename. A package is done when every step holds and
it has been built on its own and tested against its installation.

1. **Layout:** the package root with `CMakeLists.txt`, a source directory
   of the same name and `tests/` ([LAY-3](../spec/layout.md#lay-3));
   `details/` and `private/` as needed ([LAY-4](../spec/layout.md#lay-4)).
2. **Head of every `CMakeLists.txt` with `project()`**, also in `tests/`:
   the version range ([CMK-1](../spec/cmake.md#cmk-1)), the in-source
   guard ([CMK-2](../spec/cmake.md#cmk-2)), `project()` with a version in
   the package ([CMK-3](../spec/cmake.md#cmk-3)).
3. **Test switch:** `include(CTest)` only at top level,
   `option(<PKG>_BUILD_TESTS … ${PROJECT_IS_TOP_LEVEL})`
   ([TEST-4](../spec/testing.md#test-4)).
4. **A library:** the target without a type, its alias and properties, the
   export header ([CMK-7](../spec/cmake.md#cmk-7),
   [CMK-8](../spec/cmake.md#cmk-8)); file sets `HEADERS`, `generated` and,
   if needed, `private`, every file listed ([CMK-5](../spec/cmake.md#cmk-5),
   [CMK-9](../spec/cmake.md#cmk-9)); generated files into the binary dir
   ([CMK-10](../spec/cmake.md#cmk-10)).
5. **A program:** everything except `main()` in the `OBJECT` library, a
   relative `INSTALL_RPATH` ([CMK-12](../spec/cmake.md#cmk-12)); an export
   if other packages run it in their build
   ([CMK-22](../spec/cmake.md#cmk-22)).
6. **Requirements:** the language standard through
   `target_compile_features` ([CMK-6](../spec/cmake.md#cmk-6)), everything
   else through `target_*` commands ([CMK-4](../spec/cmake.md#cmk-4)); no
   warning flags, no `-Werror` and no other build policy
   ([PRE-1](../spec/presets.md#pre-1)).
7. **Includes** everywhere `<package/…>`, also internally
   ([CODE-9](../spec/code.md#code-9)); a `.clang-format` in the package
   root with its own prefix, copied from `libcrash_report/.clang-format`
   ([CODE-38](../spec/code.md#code-38)); a library's main header named
   like the package (`lib<name>/lib<name>.hpp`).
8. **Other packages** only by export name
   ([CMK-13](../spec/cmake.md#cmk-13)); in a nested workspace only
   packages of the same nested workspace ([LAY-13](../spec/layout.md#lay-13)).
9. **Paths** inside the package only: no `CMAKE_SOURCE_DIR`,
   `CMAKE_BINARY_DIR` or `..` path, no `#include "../…"`
   ([LAY-6](../spec/layout.md#lay-6)); no CMake code of the workspace or
   another package ([LAY-5](../spec/layout.md#lay-5)).
10. **Dependencies:** no manifest and no presets in the package
    ([DEP-1](../spec/dependencies.md#dep-1),
    [PRE-2](../spec/presets.md#pre-2)); its ports in the manifest of its
    workspace, and in a nested workspace also in the root's
    ([DEP-2](../spec/dependencies.md#dep-2)). Foreign code and package
    managers: [External dependencies](dependencies.md).
11. **Installation:** export, package configuration and version file
    ([CMK-14](../spec/cmake.md#cmk-14)), `find_dependency` for public
    dependencies ([CMK-15](../spec/cmake.md#cmk-15)).
12. **Tests:** unit tests next to the code ([TEST-1](../spec/testing.md#test-1),
    [TEST-2](../spec/testing.md#test-2)), functional tests in `tests/`
    ([TEST-3](../spec/testing.md#test-3)), every test with its rationale
    block ([TEST-7](../spec/testing.md#test-7)); fuzz targets for code that
    processes outside data ([TEST-8](../spec/testing.md#test-8)).
13. **A library's API reference:** `cmake/<pkg>-api-docs.cmake`,
    `docs/<pkg>.dox` and the option, switched on in the preset `docs`
    ([CMK-16](../spec/cmake.md#cmk-16)).
14. **Into the workspace:** one `add_subdirectory()` after its producers
    ([LAY-10](../spec/layout.md#lay-10), [LAY-11](../spec/layout.md#lay-11)),
    its test switch set ([TEST-4](../spec/testing.md#test-4)).
15. **Check:** built on its own, installed, and `tests/` green against the
    installation, static and shared (`.github/scripts/standalone-build.sh`
    does it for every package); `cmake -P .github/scripts/check-layout.cmake`
    green.

## A nested workspace

[Creating a nested workspace](nested-workspaces.md#creating).
