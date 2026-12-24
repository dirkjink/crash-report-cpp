# Known limits

What the crash handler does not solve, and what was not tested. The limits of
the workspace layout and its tools are in the
[template's guide](https://dirkjink.github.io/cmake-canonical/guide/known-limits/).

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
  ([decision record 0006](decisions/0006-crash-report-platforms.md)).
