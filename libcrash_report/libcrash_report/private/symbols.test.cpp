#include <libcrash_report/private/symbols.hpp>

#include <string>
#include <vector>

int main() {
  // What is tested: the steps from a line of addr2line or atos to the text
  //   of a stack frame: finding and demangling a C++ name, dropping what the
  //   tool does not know, and splitting the output for several addresses.
  // Success criteria: "_ZN4demo5crashEi at main.cpp:12" becomes
  //   "demo::crash(int) at main.cpp:12"; a C name and a malformed mangled
  //   name stay; "?? ??:0" and an echoed address become empty; "main at
  //   ??:?" becomes "main". Three lines give three locations, the unknown
  //   one in the middle empty, also without a line break at the end; a missing
  //   or an extra line gives none.
  // Why it matters: these lines are what the reader of a crash log works
  //   with; "??" instead of a fallback would hide the module and offset, and
  //   a line assigned to the wrong address would name the wrong function.
  using crash_report::details::clean_location;
  using crash_report::details::demangle;
  using crash_report::details::read_locations;
  if (demangle("_ZN4demo5crashEi at main.cpp:12") !=
      "demo::crash(int) at main.cpp:12") {
    return 1;
  }
  if (demangle("main at main.cpp:12") != "main at main.cpp:12") {
    return 2;
  }
  if (demangle("x _Z! y") != "x _Z! y") {
    return 3;
  }
  if (!clean_location("?? ??:0\n").empty() ||
      !clean_location("0x0000000100008bd4\n").empty() ||
      !clean_location(" \n").empty()) {
    return 4;
  }
  if (clean_location("main at ??:?\n") != "main") {
    return 5;
  }
  if (clean_location("main at main.cpp:12\r\n") != "main at main.cpp:12") {
    return 6;
  }
  const std::string output =
      "_ZN4demo5crashEi (in demo) (main.cpp:12)\n0x0000000100008bd4\n"
      "main (in demo) (main.cpp:20)\n";
  const std::vector<std::string> expected{
      "demo::crash(int) (in demo) (main.cpp:12)", "",
      "main (in demo) (main.cpp:20)"};
  if (read_locations(output, 3) != expected) {
    return 7;
  }
  if (!read_locations(output, 2).empty() ||
      !read_locations(output, 4).empty() || !read_locations("", 1).empty()) {
    return 8;
  }
  if (read_locations(output.substr(0, output.size() - 1), 3) != expected) {
    return 9;
  }
  return 0;
}
