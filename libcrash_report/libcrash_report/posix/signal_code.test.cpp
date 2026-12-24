#include <libcrash_report/private/signal_code.hpp>

#include <csignal>

int main() {
  // What is tested: the reason for a signal with a code of siginfo_t.
  // Success criteria: SIGFPE with FPE_INTDIV and SIGILL with ILL_ILLOPC name
  //   the detail; a code without one, and a signal that has none, give the
  //   signal's general text.
  // Why it matters: the codes overlap between signals (FPE_INTDIV and
  //   ILL_ILLOPC are both 1 on Linux), so a detail looked up without the
  //   signal would describe a different crash.
  using crash_report::details::describe_signal_code;
  if (describe_signal_code(SIGFPE, FPE_INTDIV) !=
      "Caught SIGFPE: (integer divide by zero)") {
    return 1;
  }
  if (describe_signal_code(SIGILL, ILL_ILLOPC) !=
      "Caught SIGILL: (illegal opcode)") {
    return 2;
  }
  if (describe_signal_code(SIGFPE, SI_USER) !=
      "Caught SIGFPE: Arithmetic Exception") {
    return 3;
  }
  if (describe_signal_code(SIGSEGV, FPE_INTDIV) !=
      "Caught SIGSEGV: Segmentation Fault") {
    return 4;
  }
  return 0;
}
