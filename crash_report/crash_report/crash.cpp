#include <crash_report/crash.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

// Every function here is wrong on purpose. The volatile values keep the
// compiler from seeing that, and from removing or rejecting the crash.
namespace crash_report_app {
namespace {
// Between crash() and the crash, for a longer call stack in the log.
void divide(int value) {
  const volatile int divisor = 0;
  // The analyzer is right: this is the crash.
  // NOLINTNEXTLINE(clang-analyzer-core.DivideZero)
  const volatile int result = value / divisor;
  static_cast<void>(result);
}

void divide_by_zero() {
  constexpr int value = 42;
  divide(value);
}

void violate_access() {
  // An address in the first page, which no program can write to.
  const volatile std::uintptr_t address = 8;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast,performance-no-int-to-ptr)
  auto* const target = reinterpret_cast<volatile int*>(address);
  *target = 1;
}

// NOLINTNEXTLINE(misc-no-recursion)
int overflow_stack(int depth) {
  const volatile int local = depth;
  if (local == std::numeric_limits<int>::max()) {
    return 0;
  }
  return overflow_stack(local + 1) + local;
}

void throw_error() { throw std::runtime_error("error"); }

// The exception must not reach the handler in main(): noexcept calls
// std::terminate().
// NOLINTNEXTLINE(bugprone-exception-escape)
void throw_uncaught() noexcept { throw_error(); }

void write_out_of_bounds() {
  std::vector<int> values(1);
  // 2^52 bytes behind the vector: above the addresses of a program, but below
  // the top byte, which ARM processors ignore. An index that changes only that
  // byte writes next to the vector there, without a crash.
  const volatile std::size_t index =
      std::numeric_limits<std::size_t>::max() >> 14U;
  volatile int* const elements = values.data();
  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
  elements[index] = 1;
}
}  // namespace

void crash(CrashKind kind) {
  switch (kind) {
    case CrashKind::divide_by_zero:
      divide_by_zero();
      break;
    case CrashKind::access_violation:
      violate_access();
      break;
    case CrashKind::stack_overflow:
      static_cast<void>(overflow_stack(0));
      break;
    case CrashKind::uncaught_exception:
      throw_uncaught();
      break;
    case CrashKind::out_of_bounds:
      write_out_of_bounds();
      break;
    case CrashKind::abort:
      std::abort();
  }
}
}  // namespace crash_report_app
