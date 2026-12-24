#pragma once

#include <string>

// Internal: the reason of a crash by signal, as the log names it. Shared by
// posix/ and generic/. Never installed.
namespace crash_report::details {
// For the signals of the C standard library, "Unrecognized Signal" for
// every other.
std::string describe_signal(int signal);
}  // namespace crash_report::details
