#include <libcrash_report/private/signal_text.hpp>

#include <csignal>
#include <string>

namespace crash_report::details {
std::string describe_signal(int signal) {
  switch (signal) {
    case SIGSEGV:
      return "Caught SIGSEGV: Segmentation Fault";
    case SIGINT:
      return "Caught SIGINT: Interactive attention signal, (usually ctrl+c)";
    case SIGFPE:
      return "Caught SIGFPE: Arithmetic Exception";
    case SIGILL:
      return "Caught SIGILL: Illegal Instruction";
    case SIGTERM:
      return "Caught SIGTERM: a termination request was sent to the program";
    case SIGABRT:
      return "Caught SIGABRT: usually caused by an abort() or assert()";
    default:
      return "Unrecognized Signal";
  }
}
}  // namespace crash_report::details
