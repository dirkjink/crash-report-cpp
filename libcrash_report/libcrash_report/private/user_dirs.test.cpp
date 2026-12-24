#include <libcrash_report/private/user_dirs.hpp>

int main() {
  // What is tested: the desktop directory read from user-dirs.dirs: below
  //   $HOME, absolute, escaped, assigned twice, commented out, malformed.
  // Success criteria: "$HOME/Schreibtisch" gives /home/ada/Schreibtisch, an
  //   absolute path itself, the last of two assignments counts, and a
  //   comment, a relative path or a missing quote gives nothing.
  // Why it matters: on a desktop in another language, logs would otherwise
  //   go to a new directory "Desktop" that the user never looks at.
  using crash_report::details::parse_desktop_directory;
  const auto* const home = "/home/ada";
  if (parse_desktop_directory("# x\nXDG_DESKTOP_DIR=\"$HOME/Schreibtisch\"\n",
                              home) != "/home/ada/Schreibtisch") {
    return 1;
  }
  if (parse_desktop_directory(R"(XDG_DESKTOP_DIR="/data/a\"b")", home) !=
      R"(/data/a"b)") {
    return 2;
  }
  if (parse_desktop_directory(
          "XDG_DESKTOP_DIR=\"/a\"\nXDG_DESKTOP_DIR=\"$HOME\"\n", home) !=
      home) {
    return 3;
  }
  if (parse_desktop_directory("#XDG_DESKTOP_DIR=\"/a\"\n", home) ||
      parse_desktop_directory("XDG_DESKTOP_DIR=\"a\"\n", home) ||
      parse_desktop_directory("XDG_DESKTOP_DIR=\"/a\n", home) ||
      parse_desktop_directory("XDG_DESKTOP_DIR=/a\n", home) ||
      parse_desktop_directory("", home)) {
    return 4;
  }
  return 0;
}
