#include <libcrash_report/private/platform.hpp>

int main() {
  // What is tested: the generic implementation of the internal platform layer
  //   reports its own name.
  // Success criteria: crash_report::details::platform_name() returns
  //   "generic".
  // Why it matters: LIBCRASH_REPORT_PLATFORM selects one implementation at
  //   configure time; this shows that the selected one was built in. That it
  //   writes a log is tested by the functional tests of the program.
  return crash_report::details::platform_name() == "generic" ? 0 : 1;
}
