#include <libcrash_report/private/symbols.hpp>

int main() {
  // What is tested: the steps from a line of addr2line or atos to the text
  //   of a stack frame: finding and demangling a C++ name, and dropping what
  //   the tool does not know.
  // Success criteria: "_ZN4demo5crashEi at main.cpp:12" becomes
  //   "demo::crash(int) at main.cpp:12"; a C name and a malformed mangled
  //   name stay; "?? ??:0" and an echoed address become empty; "main at
  //   ??:?" becomes "main".
  // Why it matters: these lines are what the reader of a crash log works
  //   with; "??" instead of a fallback would hide the module and offset.
  using crash_report::details::clean_location;
  using crash_report::details::demangle;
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
  return 0;
}
