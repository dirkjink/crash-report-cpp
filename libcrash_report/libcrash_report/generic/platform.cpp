#include <libcrash_report/private/platform.hpp>

#include <libcrash_report/private/report.hpp>
#include <libcrash_report/private/signal_text.hpp>

#include <array>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string_view>
#include <system_error>

// Portable fallback without any platform API: the signals of the C++
// standard library, and no stack trace.
namespace crash_report::details {
namespace {
constexpr std::array handled_signals{SIGSEGV, SIGFPE,  SIGINT,
                                     SIGILL,  SIGTERM, SIGABRT};

// A signal handler gets no argument of ours: what it needs is global.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::atomic<CrashHandler> crash_handler = nullptr;

extern "C" [[noreturn]] void handle_signal(int signal) {
  // A crash inside the handler ends the program.
  for (const int handled : handled_signals) {
    static_cast<void>(std::signal(handled, SIG_DFL));
  }
  try {
    crash_handler.load()(
        {.reason = describe_signal(signal),
         .frames = {"No stack trace: built with the platform \"generic\""}});
  } catch (...) {
    std::_Exit(EXIT_FAILURE);
  }
  std::_Exit(EXIT_FAILURE);
}
}  // namespace

void install_crash_handler(CrashHandler handler) {
  crash_handler = handler;
  for (const int signal : handled_signals) {
    if (std::signal(signal, handle_signal) == SIG_ERR) {
      throw std::system_error(errno, std::generic_category(), "signal");
    }
  }
}

std::filesystem::path desktop_directory() {
  const char* const home = std::getenv("HOME");
  if (home == nullptr || *home == '\0') {
    throw std::runtime_error(
        "crash_report: HOME is not set, name a directory for the logs");
  }
  return std::filesystem::path(home) / "Desktop";
}

std::string_view platform_name() { return "generic"; }
}  // namespace crash_report::details
