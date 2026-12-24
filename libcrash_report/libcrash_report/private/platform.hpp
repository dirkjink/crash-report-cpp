#pragma once

#include <libcrash_report/private/report.hpp>

#include <filesystem>
#include <string_view>

// Internal: implemented once per platform in libcrash_report/posix/,
// libcrash_report/windows/ or libcrash_report/generic/, selected by
// LIBCRASH_REPORT_PLATFORM. Never installed.
namespace crash_report::details {
using CrashHandler = void (*)(const Crash& crash);

// Calls handler when the program crashes, then ends the program with exit
// code 1. Throws std::system_error if that cannot be set up.
void install_crash_handler(CrashHandler handler);

// The user's desktop directory; throws std::runtime_error if there is no
// home directory.
std::filesystem::path desktop_directory();

std::string_view platform_name();
}  // namespace crash_report::details
