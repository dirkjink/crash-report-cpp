#pragma once

#include <libcrash_report/libcrash_report.hpp>

#include <ctime>
#include <string>
#include <string_view>
#include <vector>

// Internal: the content and the name of the log file. Never installed.
namespace crash_report::details {
struct Crash {
  std::string reason;
  // One line per stack frame, the crashed function first.
  std::vector<std::string> frames;
};

// The text of the log file.
std::string format_report(const Application& application, const std::tm& time,
                          const Crash& crash);

// "20170807-094238 <application name> Crash.log"
std::string log_file_name(std::string_view application_name,
                          const std::tm& time);

// The text with every character that a file name cannot hold on some
// platform replaced by '_', so that a name with a '/' stays one file.
std::string file_name_part(std::string_view text);
}  // namespace crash_report::details
