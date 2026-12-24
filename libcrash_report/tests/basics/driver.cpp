// Black-box test: uses only the public API, exactly as a consumer would.
#include <libcrash_report/libcrash_report.hpp>
#include <libcrash_report/version.hpp>

#include <filesystem>
#include <string>

int main() {
  // What is tested: the public API as a consumer sees it:
  //   set_signal_handler(), platform() and the generated version header,
  //   linked as crash_report::crash_report.
  // Success criteria: the handler installs twice without an exception and
  //   without creating its directory; platform() names one; and
  //   LIBCRASH_REPORT_VERSION_STR is "major.minor.patch" of the three version
  //   macros.
  // Why it matters: it runs against the build tree and, in CI, against the
  //   installation, so it catches what the package forgets to install or
  //   export. A program that never crashes must not leave directories
  //   behind.
  const std::filesystem::path directory = "no-crash-no-logs";
  const crash_report::Application application{.name = "driver",
                                              .version = "1.0.0"};
  crash_report::set_signal_handler(application, directory);
  crash_report::set_signal_handler(application, directory);
  if (std::filesystem::exists(directory)) {
    return 1;
  }
  if (std::to_string(LIBCRASH_REPORT_VERSION_MAJOR) + "." +
          std::to_string(LIBCRASH_REPORT_VERSION_MINOR) + "." +
          std::to_string(LIBCRASH_REPORT_VERSION_PATCH) !=
      LIBCRASH_REPORT_VERSION_STR) {
    return 2;
  }
  return crash_report::platform().empty() ? 3 : 0;
}
