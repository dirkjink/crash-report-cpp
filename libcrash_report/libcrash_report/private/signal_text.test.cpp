#include <libcrash_report/private/signal_text.hpp>

#include <array>
#include <csignal>
#include <string>
#include <string_view>
#include <utility>

int main() {
  // What is tested: the text for each signal the library handles, and for a
  //   number that is no signal.
  // Success criteria: each text names its signal; 0 gives "Unrecognized
  //   Signal".
  // Why it matters: the reason is the first thing a reader of the log looks
  //   at; a swapped line sends the search for the bug the wrong way.
  using Expected = std::pair<int, std::string_view>;
  constexpr std::array<Expected, 6> signals{{{SIGSEGV, "Caught SIGSEGV: "},
                                             {SIGINT, "Caught SIGINT: "},
                                             {SIGFPE, "Caught SIGFPE: "},
                                             {SIGILL, "Caught SIGILL: "},
                                             {SIGTERM, "Caught SIGTERM: "},
                                             {SIGABRT, "Caught SIGABRT: "}}};
  for (const auto& [signal, prefix] : signals) {
    if (!crash_report::details::describe_signal(signal).starts_with(prefix)) {
      return 1;
    }
  }
  return crash_report::details::describe_signal(0) == "Unrecognized Signal" ? 0
                                                                            : 2;
}
