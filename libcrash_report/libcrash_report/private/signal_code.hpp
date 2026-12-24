#pragma once

#include <string>

// Internal to libcrash_report/posix/: the reason with the detail that the
// code of siginfo_t adds. Never installed.
namespace crash_report::details {
// "Caught SIGFPE: (integer divide by zero)" for SIGFPE and FPE_INTDIV; the
// text of describe_signal() for a code that says nothing more.
std::string describe_signal_code(int signal, int code);
}  // namespace crash_report::details
