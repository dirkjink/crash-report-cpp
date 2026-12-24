#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

// Internal: reads the file user-dirs.dirs of the XDG user directories, where
// Linux desktops name the desktop directory in the user's language. Never
// installed.
namespace crash_report::details {
// The value of XDG_DESKTOP_DIR in the content of the file, with home for
// $HOME; nothing if it is missing or neither absolute nor below $HOME.
std::optional<std::filesystem::path> parse_desktop_directory(
    std::string_view content, const std::filesystem::path& home);
}  // namespace crash_report::details
