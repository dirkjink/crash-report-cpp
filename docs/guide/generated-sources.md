# Generated sources explained

How a package holds files from which source code is generated, such as a
Protobuf schema, a grammar or a file in a language of our own, and how the
generated code gets into the build. The rules are in the specification:
[LAY-3](../spec/layout.md#lay-3),
[CMK-19 to CMK-22](../spec/cmake.md#cmk-19) and
[QA-12](../spec/quality.md#qa-12). Statements marked *(tested)* were
verified on this workspace with the tool versions of
[toolset](../spec/toolset.md).

The example is `libgreet` in `workspaces/greet/`. Its texts are in
`libgreet/private/texts.phrases`, and the program `phrasec` of the same
workspace translates them into C++ during the build.

## What goes where

| File | Place | Rule |
| --- | --- | --- |
| Input that is translated: schema, grammar, own language | `<pkg>/<pkg>/`, beside the code that uses it | [LAY-3](../spec/layout.md#lay-3) |
| Input whose bytes are embedded: icon, font | `<pkg>/data/` | [LAY-3](../spec/layout.md#lay-3) |
| Template that depends only on the configuration: `version.hpp.in` | `<pkg>/<pkg>/`, output at configure time in `<build>/<pkg>/` | [CMK-10](../spec/cmake.md#cmk-10) |
| Sources generated during the build | `<build>/generated/`, never checked in | [CMK-19](../spec/cmake.md#cmk-19) |
| Generated sources the build cannot generate | `<pkg>/<pkg>/`, checked in | [CMK-21](../spec/cmake.md#cmk-21) |
| Generator that is a script of one package | `<pkg>/tools/`, a CMake script in `<pkg>/cmake/` | [LAY-3](../spec/layout.md#lay-3) |
| Generator that is a program of ours | a program package of its own | [LAY-2](../spec/layout.md#lay-2), [CMK-22](../spec/cmake.md#cmk-22) |
| Generator of somebody else: `protoc` | not in the repository, found with `find_package` | [DEP-8](../spec/dependencies.md#dep-8) |

`<build>` is the package's `PROJECT_BINARY_DIR`.

**Why an input is a source:** a person writes it, reviews it and breaks
the build with it, and the header generated from it is included with its
path. In a `proto/` or `schemas/` directory at the package root it would be
the only source without the package prefix; the layout checker reports such
a directory. `data/` is for files that are carried along unread: nobody
includes a header named after an icon.

## Where the output goes {#output}

```
libgreet/libgreet/private/texts.phrases                                 # checked in
build/dev/workspaces/greet/libgreet/libgreet/export.hpp                 # configure time
build/dev/workspaces/greet/libgreet/generated/libgreet/private/texts.phrases.hpp
build/dev/workspaces/greet/libgreet/generated/libgreet/private/texts.phrases.cpp
```

- **Not checked in:** a checked-in copy can differ from its input without
  anybody noticing. Below `build/` it is ignored already; `.gitignore`
  needs no entry.
- **The path of the input:** the include `<libgreet/private/texts.phrases.hpp>`
  shows which file to edit, has the package prefix like every other include
  ([CODE-9](../spec/code.md#code-9)), and is the same after installation.
  Two inputs of the same name in different directories do not collide.
- **A directory of its own, `generated/`:** the checks treat what is in it
  differently ([below](#checks)), and CMake can say so only for a whole
  include directory. Beside `export.hpp` and `version.hpp`, the generated
  headers would take those along.
- **A file set of its own, `tool_generated`:** the base directories of one
  file set must not be nested ([file sets](structure.md#file-sets)), and
  `generated/` lies inside the base directory of the file set `generated`.

## How the build learns what to compile {#declared}

It does not find out: it is told. The names of all files are fixed when
CMake configures, before the generator runs for the first time.

```cmake
set(libgreet_input libgreet/private/texts.phrases)
set(libgreet_output ${PROJECT_BINARY_DIR}/generated/${libgreet_input})
add_custom_command(
  OUTPUT  ${libgreet_output}.hpp ${libgreet_output}.cpp
  COMMAND greet::phrasec ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR}/generated ${libgreet_input}
  DEPENDS greet::phrasec ${PROJECT_SOURCE_DIR}/${libgreet_input}
  VERBATIM)
set_source_files_properties(${libgreet_output}.cpp PROPERTIES SKIP_LINTING ON)
target_include_directories(libgreet SYSTEM PRIVATE ${PROJECT_BINARY_DIR}/generated)
target_sources(libgreet
  PRIVATE ${libgreet_input} ${libgreet_output}.cpp
  PRIVATE FILE_SET tool_generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}/generated
    FILES ${libgreet_output}.hpp)
```

`OUTPUT` says which command writes a file, `target_sources()` that the
library needs it; CMake joins the two by the path. Ninja then generates the
header before it compiles any source of the target, and learns from the
compiler which sources include it. A changed input or a changed generator
runs the command again, and an unchanged tree has no work to do *(tested)*.

What a mistake looks like *(tested)*:

| Mistake | Effect |
| --- | --- |
| The generator writes a source that nobody declared | It is not compiled, without a message; the linker reports an undefined reference |
| A declared file is not written | The compiler does not find it |
| A file is in the target, but in no `OUTPUT` | CMake stops with "Cannot find source file" |
| A header is in `OUTPUT`, but in no file set | The command does not run, and the `#include` fails |
| `DEPENDS` leaves out the generator | It is built before the command runs, but a new version of it does not run the command again |

**Names that follow from the input's name** make the list possible: one
input gives the same files whatever it contains. `phrasec` appends to the
whole name, so that a generated `texts.phrases.hpp` cannot be taken for,
or collide with, a `texts.hpp` written by hand. A generator of somebody
else that names its files by their content leaves two ways: let it write
everything into one file, or ask it for the names at configure time with
`execute_process()` and add the input to the directory property
`CMAKE_CONFIGURE_DEPENDS`, so that CMake runs again when it changes
*(tested)*. The second needs a generator that exists at configure time,
which one built by the same build does not. A `file(GLOB)` over the output
directory finds nothing: at the first configure it is empty.

**A unit test that includes a `PRIVATE` header** lists it in a file set of
its own. With the include directory alone, the test may be compiled before
the header exists; whether it is depends on the timing of the build
*(tested)*:

```cmake
target_sources(libgreet.libgreet.test PRIVATE
  FILE_SET tool_generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}/generated
    FILES ${libgreet_output}.hpp)
```

## The generator {#generator}

A generator of our own is a program like any other, so it is a program
package, with its own tests. One thing is added: other packages run it, so
they need a name for it that is the same in the workspace and after
installation. A program package normally exports nothing; with
`install(TARGETS)` alone, `libgreet` builds in the workspace and fails on
its own, because `find_package(phrasec)` finds nothing *(tested)*.
`phrasec/CMakeLists.txt` therefore has an alias, an export and a package
configuration, as a library does, and `libgreet` finds it the way it would
find a library:

```cmake
if(NOT TARGET greet::phrasec)
  find_package(phrasec 0.1 CONFIG REQUIRED)
endif()
```

The workspace adds the generator before the packages that run it
([LAY-11](../spec/layout.md#lay-11)). A script that only one package uses
stays in that package. As soon as a second package needs it, it becomes a
package too: no package reaches into the directory of another.

A generator writes nothing when its input is wrong, and names the file and
the line. A half-written output is newer than its input, and the next build
would take it for complete.

## Checks on generated sources {#checks}

[QA-12](../spec/quality.md#qa-12): a finding in generated code can only be
fixed in the generator, and for `protoc` not even there. In a header and a
source that `protoc` generated from one message, clang-tidy 18 had more
than 200 findings *(tested)*.

- **Sources:** `SKIP_LINTING` leaves out one file.
- **Headers:** they are analyzed with the sources that include them, so
  the property does not help. As a `SYSTEM` include directory, `generated/`
  is passed with `-isystem`: clang-tidy and the compilers then report
  nothing in its headers. `HeaderFilterRegex` alone is not enough. It looks
  for `<pkg>/<pkg>/` anywhere in the path, and finds it in
  `greet/greet/generated/` and in a checkout such as
  `/home/runner/work/widget/widget/` *(tested)*.
- **Compiler warnings** in a source generated by a foreign program break
  the preset `ci`. `-w` for that file switches them off; a generator of
  our own is fixed instead.
- **A pull request that changes only an input:** `tidy-changed.py` asks
  Ninja which generated headers depend on the changed file, and analyzes
  the sources that include them
  ([clang-tidy in a pull request](quality.md#tidy-in-pr)).

## Protobuf {#protobuf}

`protobuf_generate()` writes the custom command and returns the names in
`OUT_VAR`:

```cmake
if(NOT TARGET protobuf::libprotobuf)
  find_package(Protobuf REQUIRED)
endif()
protobuf_generate(
  LANGUAGE       cpp
  PROTOS         ${PROJECT_SOURCE_DIR}/libmsg/schema/greeting.proto
  IMPORT_DIRS    ${PROJECT_SOURCE_DIR}
  PROTOC_OUT_DIR ${PROJECT_BINARY_DIR}/generated
  OUT_VAR        libmsg_generated)
set(libmsg_pb_headers ${libmsg_generated})
list(FILTER libmsg_pb_headers INCLUDE REGEX "\\.pb\\.h$")
set(libmsg_pb_sources ${libmsg_generated})
list(FILTER libmsg_pb_sources INCLUDE REGEX "\\.pb\\.cc$")
set_source_files_properties(${libmsg_pb_sources} PROPERTIES SKIP_LINTING ON)
target_include_directories(libmsg SYSTEM PUBLIC
  $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>)
target_sources(libmsg
  PRIVATE libmsg/schema/greeting.proto ${libmsg_pb_sources}
  PUBLIC FILE_SET tool_generated TYPE HEADERS
    BASE_DIRS ${PROJECT_BINARY_DIR}/generated
    FILES ${libmsg_pb_headers})
target_link_libraries(libmsg PUBLIC protobuf::libprotobuf)

install(TARGETS libmsg EXPORT libmsg-targets
  FILE_SET HEADERS FILE_SET generated FILE_SET tool_generated)
```

*(Tested with Protobuf 3.21.12 of Ubuntu 24.04, static and shared, in the
build tree and from the installation; not tested with the port of vcpkg.)*

- **`IMPORT_DIRS` is the package root.** The path of the schema below it is
  the path of the header; with `libmsg/schema/` the prefix would be lost.
- **A schema that imports another** names it in `DEPENDENCIES`:
  `protobuf_generate()` depends on the schema itself only, and a changed
  import does not run `protoc` again *(tested)*.
- **Messages in the API of a shared library:** libraries hide every symbol
  that is not marked ([CMK-8](../spec/cmake.md#cmk-8)), and a consumer
  fails to link with "undefined reference to `Greeting::~Greeting()`".
  `EXPORT_MACRO` marks the classes, but the generated header does not
  include the header that defines the macro. `COMPILE_OPTIONS
  -fvisibility=default` on the `.pb.cc` files makes the messages visible
  with GCC and Clang *(tested)*. If the messages are no part of the API, a
  `PRIVATE` file set avoids the question.
- **The dependency is public** with a public header: `find_dependency()` in
  the package configuration ([CMK-15](../spec/cmake.md#cmk-15)), and the
  port in the manifest of the workspace ([DEP-1](../spec/dependencies.md#dep-1)).

## Generated sources that are checked in {#checked-in}

Sometimes the build cannot generate a source: the input is the database of
another project, or the generator does not run on a build machine. A table
of MIME types taken from an operating system's sources is an example. Only
then is the output checked in ([CMK-21](../spec/cmake.md#cmk-21)). It is a
source like the others from then on, formatted and analyzed, and it stays
that way until somebody runs the generator again. The first comment
therefore says which version of the input it shows:

```cpp
// Generated by tools/mime/generate-mime-table.py from the MIME database of
// Haiku (src/data/mime_db, commit b1d497bb69); do not edit.
```
