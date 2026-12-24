#include <libcrash_report/private/user_dirs.hpp>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace crash_report::details {
namespace {
// The text between the quotes, with the backslash escapes of the shell
// resolved; nothing without a closing quote.
std::optional<std::string> unquote(std::string_view text) {
  if (!text.starts_with('"')) {
    return std::nullopt;
  }
  std::string value;
  bool escaped = false;
  for (const char c : text.substr(1)) {
    if (!escaped && c == '"') {
      return value;
    }
    if (!escaped && c == '\\') {
      escaped = true;
      continue;
    }
    value.push_back(c);
    escaped = false;
  }
  return std::nullopt;
}

std::optional<std::filesystem::path> parse_line(
    std::string_view line, const std::filesystem::path& home) {
  constexpr std::string_view key = "XDG_DESKTOP_DIR=";
  constexpr std::string_view home_variable = "$HOME";
  const std::size_t start = line.find_first_not_of(" \t");
  if (start == std::string_view::npos || !line.substr(start).starts_with(key)) {
    return std::nullopt;
  }
  const auto value = unquote(line.substr(start + key.size()));
  if (!value || value->find('\0') != std::string::npos) {
    return std::nullopt;
  }
  if (value->starts_with('/')) {
    return *value;
  }
  if (*value == home_variable) {
    return home;
  }
  if (value->starts_with("$HOME/")) {
    // += instead of /=: what follows starts with '/', which /= would take
    // for an absolute path that replaces home.
    std::filesystem::path result = home;
    result += value->substr(home_variable.size());
    return result;
  }
  return std::nullopt;
}
}  // namespace

std::optional<std::filesystem::path> parse_desktop_directory(
    std::string_view content, const std::filesystem::path& home) {
  std::optional<std::filesystem::path> result;
  while (!content.empty()) {
    const std::size_t end = content.find('\n');
    // As in a shell script, the last assignment counts.
    if (auto directory = parse_line(content.substr(0, end), home)) {
      result = std::move(directory);
    }
    content.remove_prefix(end == std::string_view::npos ? content.size()
                                                        : end + 1);
  }
  return result;
}
}  // namespace crash_report::details
