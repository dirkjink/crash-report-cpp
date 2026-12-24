#include <libcrash_report/libcrash_report.hpp>

#include <libcrash_report/private/platform.hpp>
#include <libcrash_report/private/report.hpp>

#include <ctime>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace crash_report {
namespace {
struct Settings {
  Application application;
  std::filesystem::path directory;
  LogWrittenCallback callback = nullptr;
};

// The handler gets no argument of ours, so its settings are global.
Settings& settings() {
  static Settings instance;
  return instance;
}

// Runs in the crashed program, inside the handler. It allocates and uses
// streams, which a signal handler may not do by the letter of POSIX: a crash
// inside malloc() can block here. The platform code limits that time.
void write_log(const details::Crash& crash) {
  const Settings& current = settings();
  std::filesystem::path file;
  bool success = false;
  try {
    const std::time_t now = std::time(nullptr);
    std::tm time{};
    if (const std::tm* const local = std::localtime(&now); local != nullptr) {
      time = *local;
    }
    file = current.directory /
           details::log_file_name(current.application.name, time);
    std::filesystem::create_directories(current.directory);
    std::ofstream log(file);
    log << details::format_report(current.application, time, crash);
    log.close();
    success = !log.fail();
  } catch (...) {
    // Nothing can be reported from here but the failure itself.
    success = false;
  }
  if (current.callback != nullptr) {
    current.callback(file, success);
  }
}
}  // namespace

void set_signal_handler(const Application& application,
                        const std::filesystem::path& directory,
                        LogWrittenCallback callback) {
  std::filesystem::path target = directory;
  if (target.empty()) {
    target = details::desktop_directory() /
             (details::file_name_part(application.name) + " Crash Logs");
  }
  // Absolute now: the program may change its working directory later.
  settings() = Settings{.application = application,
                        .directory = std::filesystem::absolute(target),
                        .callback = callback};
  details::install_crash_handler(write_log);
}

std::string_view platform() { return details::platform_name(); }
}  // namespace crash_report
