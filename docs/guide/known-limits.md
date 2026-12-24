# Known limits and untested points

What the structure does not solve, and what was not tested. Each limit has
a defined handling.

| Limit | Effect | Handling |
| --- | --- | --- |
| Private headers reachable in the workspace | A neighboring package compiles with `<libcrash_report/private/…>`; only the installation fails | [Standalone build](../spec/enforcement.md#standalone) against the installation; a staging workaround only if needed ([structure guide](structure.md#workspace)) |
| Unit tests of libraries only in the static build | Internals of a shared library stay untested in the shared build | Functional tests in both variants; for pure shared libraries the `OBJECT` pattern ([testing guide](testing.md#unit-tests)) |
| A missing export macro shows only in the shared build | `dev` and `ci` build static; a public function without `LIBCRASH_REPORT_EXPORT` links there | Preset `shared` in CI; what is marked: [CODE-25](../spec/code.md#code-25) |
| Static libraries pass `PRIVATE` dependencies on, shared ones do not | A program that uses a dependency of the library without linking it links statically, not shared | Every target links what it uses itself; preset `shared` in CI shows a link that only worked statically (tested) |
| Preset warnings and clang-tidy hit embedded dependencies | Foreign code breaks the build under `-Werror` and in the preset `tidy` | `SYSTEM` + `block()` with `-w` and an empty `CMAKE_CXX_CLANG_TIDY` ([DEP-9](../spec/dependencies.md#dep-9)) |
| The in-source guard leaves files behind | `CMakeCache.txt` and `CMakeFiles/` remain in the source tree | The error message names them for deletion ([CMK-2](../spec/cmake.md#cmk-2)) |
| `compile_commands.json` duplicated in the multi-config tree | Tools see every file twice | `.clangd` points to the single-config tree `build/dev` |
| Presets only in workspaces | Single packages have no presets | Command line with `-B build/<package>`, or `.github/scripts/standalone-build.sh` for all of them |
| vcpkg dependencies without sanitizers | ASan finds no errors in their code | Own triplet with `-fsanitize`, not tested |
| Public vcpkg registry not tested | The proxy of the test environment blocks release archives from GitHub | Tested through an overlay port that fetches via Git |
| The layout checks of LAY-6 and LAY-13 are heuristics | Some violations pass, a `#` in a string can hide or invent a finding | The standalone builds are the real check ([nested workspaces](nested-workspaces.md#checks)) |
| The layout checks of PLAT-4 and PLAT-5 see preprocessor lines only | A predefined macro in C++ code (`static_assert(__GNUC__ >= 13)`) or in a block comment passes or is reported | Review; a mistyped flag and a missing include are compile errors in every build ([platform guide](platform.md#flags)) |

## The crash handler

| Limit | Effect | Handling |
| --- | --- | --- |
| The handler allocates memory and starts `addr2line`, which POSIX does not allow in a signal handler | After a crash inside `malloc()`, or with a damaged heap, it can block or crash itself | A crash inside the handler ends the program at once, a block after 60 seconds (SIGALRM); there is no log then |
| Only the thread that calls `set_signal_handler()` gets a stack for the handler | A stack overflow in another thread leaves no log | None; other crashes of every thread are logged |
| macOS does not unwind across an alternate signal stack, so none is used there | A stack overflow leaves no log on macOS | None |
| `addr2line` reads files, not memory | Functions of code generated at run time appear as `??` | None |
| The program was linked without `-g` | The log names functions, without file and line | Compile with `-g`; it does not change the optimization |

## Not tested

- **The crash handler on macOS and Windows:** `posix/` is run on Linux only,
  and `windows/` was compiled with MinGW-w64 GCC 13, but never run
  ([decision record 0006](../decisions/0006-crash-report-platforms.md)).
- **macOS and Windows:** possible, but not supported at present
  ([TOOL-2](../spec/toolset.md#tool-2)): the presets use GCC and Clang
  flags, the program's install RPATH is Linux's `$ORIGIN`, and the export
  macros are tested with hidden visibility only, not as
  `dllexport`/`dllimport`. A project built on this template that has to
  ship Windows DLLs can start from NewGUI, which builds its libraries as
  DLLs with MSVC 2022 in CI
  ([ADR-131](https://github.com/dirkjink/NewGUI/blob/main/docs/adr/131-export-macros-and-hidden-visibility.md)).
- **macOS and Windows in the platform configuration header:** it
  recognizes them, and MSVC, but nothing is built or run there. The
  test `libcrash_report.private.platform_config.targets` compiles the header with
  Clang's `--target` for them, syntax only, in the Clang builds; MSVC and
  GCC on macOS and MinGW are simulated by removing `__clang__`
  ([platform guide](platform.md#tests)). Cygwin and MSVC's `__cplusplus`
  are from the compilers' documentation, not tested, and so is the MSVC
  branch of `compiler_version`
  ([platform guide](platform.md#compiler-version)).
- **Generators when cross-compiling:** a generator that is a package of the
  workspace is built for the target and cannot run on the build machine; it
  would have to be built for the build machine first and found with
  `find_package` ([generated sources](generated-sources.md#generator)).
- **Protobuf from vcpkg:** the recipe for Protobuf is tested with Ubuntu's
  packages only ([generated sources](generated-sources.md#protobuf)).
- **Installed modules:** building and testing a module in the build tree
  is checked; consuming an installed module from another project is not.
- **`import std;`:** still experimental in CMake and therefore
  deliberately left out ([CMK-18](../spec/cmake.md#cmk-18)).
