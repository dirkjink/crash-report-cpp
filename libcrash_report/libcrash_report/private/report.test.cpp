#include <libcrash_report/private/report.hpp>

#include <libcrash_report/libcrash_report.hpp>

#include <ctime>

int main() {
  // What is tested: the text and the name of the log file for a fixed time,
  //   with and without stack frames, and a program name with characters a
  //   file name cannot hold, a control character among them.
  // Success criteria: the text is name and version, time, reason and one
  //   line per frame, separated by blank lines; the name starts with the
  //   time as digits; '/', ':' and a line break
  //   become '_'.
  // Why it matters: the log is the library's whole result, and a program
  //   name with a '/' would otherwise name a directory that does not exist,
  //   so that the crash leaves no log.
  std::tm time{};
  time.tm_year = 117;
  time.tm_mon = 7;
  time.tm_mday = 7;
  time.tm_hour = 9;
  time.tm_min = 42;
  time.tm_sec = 38;
  const crash_report::Application application{.name = "demo",
                                              .version = "1.0.0"};

  if (crash_report::details::format_report(
          application, time,
          {.reason = "Caught SIGFPE", .frames = {"[0] a", "[1] b"}}) !=
      "demo v1.0.0\n07 Aug 2017 @ 09:42:38\n\nCaught SIGFPE\n\n"
      "[0] a\n[1] b\n") {
    return 1;
  }
  if (crash_report::details::format_report(
          application, time, {.reason = "Caught SIGFPE", .frames = {}}) !=
      "demo v1.0.0\n07 Aug 2017 @ 09:42:38\n\nCaught SIGFPE\n\n") {
    return 2;
  }
  if (crash_report::details::log_file_name("demo", time) !=
      "20170807-094238 demo Crash.log") {
    return 3;
  }
  if (crash_report::details::log_file_name("a/b: c", time) !=
      "20170807-094238 a_b_ c Crash.log") {
    return 4;
  }
  if (crash_report::details::log_file_name("a\nb", time) !=
      "20170807-094238 a_b Crash.log") {
    return 5;
  }
  return 0;
}
