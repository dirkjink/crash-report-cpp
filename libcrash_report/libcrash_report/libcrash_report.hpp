#pragma once

/// \file
/// \brief Writes a stack trace to a log file when the program crashes.

#include <libcrash_report/export.hpp>

#include <filesystem>
#include <string>
#include <string_view>

namespace crash_report {
/// \brief The program that the crash report names.
struct Application {
  /// \brief Its name; part of the log's file name.
  std::string name;
  /// \brief Its version, such as `"1.0.0"`.
  std::string version;
};

/// \brief Called after the log was written, before the program ends.
///
/// It runs inside the signal or exception handler of the crashed program;
/// use it to tell the user where the log is. The arguments are the full path
/// of the log file and whether it was written completely.
using LogWrittenCallback = void (*)(const std::filesystem::path& log_file,
                                    bool success);

/// \brief Installs a handler that writes a log file when the program crashes.
///
/// It handles the signals SIGSEGV, SIGFPE, SIGILL, SIGABRT, SIGINT and
/// SIGTERM, on Windows unhandled exceptions. After the log and \p callback,
/// the program ends with exit code 1. Call it early in `main()`; a further
/// call replaces the settings.
/// \param application The program the report names.
/// \param directory Where the log files go; created if missing. Empty for
///        `<Desktop>/<application name> Crash Logs`.
/// \param callback Called after the log was written; may be null.
/// \throws std::system_error if the handler cannot be installed.
/// \throws std::runtime_error if \p directory is empty and there is no
///         home directory.
LIBCRASH_REPORT_EXPORT void set_signal_handler(
    const Application& application, const std::filesystem::path& directory = {},
    LogWrittenCallback callback = nullptr);

/// \brief The platform implementation the library was built with.
/// \return `"posix"`, `"windows"` or `"generic"`, chosen by the CMake cache
///         variable `LIBCRASH_REPORT_PLATFORM`. `"generic"` writes logs
///         without a stack trace.
LIBCRASH_REPORT_EXPORT std::string_view platform();
}  // namespace crash_report
