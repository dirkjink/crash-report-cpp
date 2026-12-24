#include <libcrash_report/private/report.hpp>

#include <libcrash_report/libcrash_report.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <ctime>
#include <format>
#include <string>
#include <string_view>

namespace crash_report::details {
namespace {
std::string format_time(const char* format, const std::tm& time) {
  constexpr std::size_t longest = 64;
  std::array<char, longest> buffer{};
  const std::size_t size =
      std::strftime(buffer.data(), buffer.size(), format, &time);
  return {buffer.data(), size};
}
}  // namespace

std::string format_report(const Application& application, const std::tm& time,
                          const Crash& crash) {
  std::string report =
      std::format("{} v{}\n{}\n\n{}\n\n", application.name, application.version,
                  format_time("%d %b %Y @ %H:%M:%S", time), crash.reason);
  for (const std::string& frame : crash.frames) {
    report.append(frame).append("\n");
  }
  return report;
}

std::string log_file_name(std::string_view application_name,
                          const std::tm& time) {
  return std::format("{} {} Crash.log", format_time("%Y%m%d-%H%M%S", time),
                     file_name_part(application_name));
}

std::string file_name_part(std::string_view text) {
  static constexpr std::string_view reserved = "/\\:*?\"<>|";
  static constexpr unsigned char first_printable = 0x20;
  std::string result(text);
  std::ranges::replace_if(
      result,
      [](char c) {
        return reserved.find(c) != std::string_view::npos ||
               static_cast<unsigned char>(c) < first_printable;
      },
      '_');
  return result;
}
}  // namespace crash_report::details
