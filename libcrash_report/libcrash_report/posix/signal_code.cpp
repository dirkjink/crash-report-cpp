#include <libcrash_report/private/signal_code.hpp>

#include <libcrash_report/private/signal_text.hpp>

#include <csignal>
#include <string>
#include <string_view>

namespace crash_report::details {
namespace {
std::string_view fpe_detail(int code) {
  switch (code) {
    case FPE_INTDIV:
      return "integer divide by zero";
    case FPE_INTOVF:
      return "integer overflow";
    case FPE_FLTDIV:
      return "floating-point divide by zero";
    case FPE_FLTOVF:
      return "floating-point overflow";
    case FPE_FLTUND:
      return "floating-point underflow";
    case FPE_FLTRES:
      return "floating-point inexact result";
    case FPE_FLTINV:
      return "floating-point invalid operation";
    case FPE_FLTSUB:
      return "subscript out of range";
    default:
      return {};
  }
}

std::string_view ill_detail(int code) {
  switch (code) {
    case ILL_ILLOPC:
      return "illegal opcode";
    case ILL_ILLOPN:
      return "illegal operand";
    case ILL_ILLADR:
      return "illegal addressing mode";
    case ILL_ILLTRP:
      return "illegal trap";
    case ILL_PRVOPC:
      return "privileged opcode";
    case ILL_PRVREG:
      return "privileged register";
    case ILL_COPROC:
      return "coprocessor error";
    case ILL_BADSTK:
      return "internal stack error";
    default:
      return {};
  }
}
}  // namespace

std::string describe_signal_code(int signal, int code) {
  if (signal == SIGFPE) {
    if (const std::string_view detail = fpe_detail(code); !detail.empty()) {
      return std::string("Caught SIGFPE: (").append(detail).append(")");
    }
  }
  if (signal == SIGILL) {
    if (const std::string_view detail = ill_detail(code); !detail.empty()) {
      return std::string("Caught SIGILL: (").append(detail).append(")");
    }
  }
  return describe_signal(signal);
}
}  // namespace crash_report::details
