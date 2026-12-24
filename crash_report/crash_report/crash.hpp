#pragma once

#include <cstdint>

namespace crash_report_app {
enum class CrashKind : std::uint8_t {
  divide_by_zero,
  access_violation,
  stack_overflow,
  uncaught_exception,
  out_of_bounds,
  abort,
};

// Crashes the program. Returns only where the platform lets the faulty
// operation pass, such as an integer division by zero on ARM.
void crash(CrashKind kind);
}  // namespace crash_report_app
