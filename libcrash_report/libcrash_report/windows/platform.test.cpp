#include <libcrash_report/private/platform.hpp>

int main() {
  // What is tested: the windows implementation of the internal platform layer
  //   reports its own name.
  // Success criteria: crash_report::details::platform_name() returns
  //   "windows".
  // Why it matters: LIBCRASH_REPORT_PLATFORM selects one implementation at
  //   configure time; this shows that the selected one was built in.
  return crash_report::details::platform_name() == "windows" ? 0 : 1;
}
