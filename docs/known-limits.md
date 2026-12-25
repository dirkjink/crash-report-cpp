# Known limits

What the crash handler does not solve, and what was not tested. The limits of
the workspace layout and its tools are in the
[template's guide](https://dirkjink.github.io/cmake-canonical/guide/known-limits/).

| Limit | Effect | Handling |
| --- | --- | --- |
| The handler allocates memory, and on macOS and Windows it starts a program (`atos`, `addr2line`); POSIX allows neither in a signal handler | After a crash inside `malloc()`, or with a damaged heap, it can block or crash itself | A crash inside the handler ends the program at once, a block after 60 seconds (SIGALRM); there is no log then |
| Only the thread that calls `set_signal_handler()` gets a stack for the handler | A stack overflow in another thread leaves no log | None; other crashes of every thread are logged |
| macOS does not unwind across an alternate signal stack, so none is used there | A stack overflow leaves no log on macOS | None |
| On macOS with ARM processors, the unwinder does not mark the frame that the signal interrupted | The trace starts with two frames of the handler, `capture_stack()` and `handle_signal`; the name in the third can be wrong | Read the trace from the fourth frame on |
| libbacktrace, `atos` and `addr2line` read files, not memory | Functions of code generated at run time appear as `??` | None |
| On Linux, the crashed program itself reads its debug information | Damaged debug information can crash the handler | A crash inside the handler ends the program at once, without a log |
| The program was linked without `-g` | The log names functions, without file and line | Compile with `-g`; it does not change the optimization |

## Not tested

- **The crash handler on Windows:** `windows/` was compiled with MinGW-w64
  GCC 13, but never run
  ([decision record 0006](decisions/0006-crash-report-platforms.md)).
- **The crash handler on macOS 15 with ARM processors:** the macOS workflow has
  a job for it, but GitHub had no free runner since the last fix for these
  processors. The tests passed on macOS 26 with an ARM processor and on
  macOS 15 with an Intel processor.
