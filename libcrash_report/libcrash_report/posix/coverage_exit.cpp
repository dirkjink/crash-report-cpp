// Built with LIBCRASH_REPORT_COVERAGE only (preset docs), never shipped. The
// crash handler ends the program with _exit(), which skips gcov's exit
// handler: everything that ran in a program that crashed would count as not
// executed. The linker sends every call of _exit() here (--wrap=_exit).

// The names are those of libgcov, whose header <gcov.h> does not declare them
// for C++, and of the linker.
// NOLINTBEGIN(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)
extern "C" void __gcov_dump();
extern "C" [[noreturn]] void __real__exit(int status);
extern "C" [[noreturn]] void __wrap__exit(int status);

// Not counted itself: its counters are written before it ends.
// GCOV_EXCL_START
extern "C" void __wrap__exit(int status) {
  __gcov_dump();
  __real__exit(status);
}
// GCOV_EXCL_STOP
// NOLINTEND(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)
