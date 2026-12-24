#include <libcrash_report/private/signal_code.hpp>

#include <array>
#include <csignal>
#include <string>
#include <string_view>

namespace {
struct Expected {
  int code;
  std::string_view detail;
};

constexpr std::array fpe_codes{
    Expected{.code = FPE_INTDIV, .detail = "integer divide by zero"},
    Expected{.code = FPE_INTOVF, .detail = "integer overflow"},
    Expected{.code = FPE_FLTDIV, .detail = "floating-point divide by zero"},
    Expected{.code = FPE_FLTOVF, .detail = "floating-point overflow"},
    Expected{.code = FPE_FLTUND, .detail = "floating-point underflow"},
    Expected{.code = FPE_FLTRES, .detail = "floating-point inexact result"},
    Expected{.code = FPE_FLTINV, .detail = "floating-point invalid operation"},
    Expected{.code = FPE_FLTSUB, .detail = "subscript out of range"}};

constexpr std::array ill_codes{
    Expected{.code = ILL_ILLOPC, .detail = "illegal opcode"},
    Expected{.code = ILL_ILLOPN, .detail = "illegal operand"},
    Expected{.code = ILL_ILLADR, .detail = "illegal addressing mode"},
    Expected{.code = ILL_ILLTRP, .detail = "illegal trap"},
    Expected{.code = ILL_PRVOPC, .detail = "privileged opcode"},
    Expected{.code = ILL_PRVREG, .detail = "privileged register"},
    Expected{.code = ILL_COPROC, .detail = "coprocessor error"},
    Expected{.code = ILL_BADSTK, .detail = "internal stack error"}};
}  // namespace

int main() {
  // What is tested: the reason for a signal with a code of siginfo_t, for
  //   every code POSIX defines for SIGFPE and SIGILL.
  // Success criteria: each code names its detail; a code without one, and a
  //   signal that has none, give the signal's general text.
  // Why it matters: the codes overlap between signals (FPE_INTDIV and
  //   ILL_ILLOPC are both 1 on Linux), so a detail looked up without the
  //   signal would describe a different crash.
  using crash_report::details::describe_signal_code;
  for (const auto& [code, detail] : fpe_codes) {
    if (describe_signal_code(SIGFPE, code) !=
        "Caught SIGFPE: (" + std::string(detail) + ")") {
      return 1;
    }
  }
  for (const auto& [code, detail] : ill_codes) {
    if (describe_signal_code(SIGILL, code) !=
        "Caught SIGILL: (" + std::string(detail) + ")") {
      return 2;
    }
  }
  if (describe_signal_code(SIGFPE, SI_USER) !=
      "Caught SIGFPE: Arithmetic Exception") {
    return 3;
  }
  if (describe_signal_code(SIGILL, SI_USER) !=
      "Caught SIGILL: Illegal Instruction") {
    return 4;
  }
  if (describe_signal_code(SIGSEGV, FPE_INTDIV) !=
      "Caught SIGSEGV: Segmentation Fault") {
    return 5;
  }
  return 0;
}
