#include <libcrash_report/private/stack_trace.hpp>

#include <libcrash_report/private/source_location.hpp>
#include <libcrash_report/private/symbols.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

#include <dlfcn.h>
#include <unwind.h>

namespace crash_report::details {
namespace {
constexpr std::size_t max_frames = 64;

struct Trace {
  std::vector<StackFrame> frames;
  bool found_interrupted = false;
};

_Unwind_Reason_Code add_frame(_Unwind_Context* context, void* argument) {
  Trace& trace = *static_cast<Trace*>(argument);
  // Set for a frame that a signal interrupted. The frames before the first
  // one belong to the signal handler, not to the crash.
  int interrupted = 0;
  const std::uintptr_t address = _Unwind_GetIPInfo(context, &interrupted);
  if (interrupted != 0 && !trace.found_interrupted) {
    trace.frames.clear();
    trace.found_interrupted = true;
  }
  // The outermost frame may have no address: nothing called it.
  if (address == 0 && interrupted == 0) {
    return _URC_END_OF_STACK;
  }
  if (trace.frames.size() == max_frames) {
    return _URC_END_OF_STACK;
  }
  trace.frames.push_back({.address = address, .interrupted = interrupted != 0});
  return _URC_NO_REASON;
}

// What the dynamic linker knows about an address without a source location.
std::string locate_in_module(std::uintptr_t address) {
  // dladdr() asks for a pointer, the unwinder gives a number.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast,performance-no-int-to-ptr)
  const void* const pointer = reinterpret_cast<const void*>(address);
  Dl_info module{};
  if (dladdr(pointer, &module) == 0 || module.dli_fname == nullptr) {
    return "??";
  }
  const std::string file =
      std::filesystem::path(module.dli_fname).filename().string();
  if (module.dli_sname != nullptr) {
    return std::format("{} ({})", demangle(module.dli_sname), file);
  }
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const auto base = reinterpret_cast<std::uintptr_t>(module.dli_fbase);
  return std::format("?? ({}+{:#x})", file, address - base);
}
}  // namespace

std::vector<StackFrame> capture_stack() {
  Trace trace;
  trace.frames.reserve(max_frames);
  _Unwind_Backtrace(add_frame, &trace);
  return trace.frames;
}

std::vector<std::string> describe_stack(const std::vector<StackFrame>& frames) {
  std::vector<std::uintptr_t> instructions;
  instructions.reserve(frames.size());
  for (const StackFrame& frame : frames) {
    // A return address may already belong to the next line, or to the next
    // function after a call that does not return: the call is before it.
    instructions.push_back(frame.interrupted ? frame.address
                                             : frame.address - 1);
  }
  const std::vector<std::string> locations =
      find_source_locations(instructions);
  std::vector<std::string> lines;
  lines.reserve(frames.size());
  for (std::size_t i = 0; i < frames.size(); ++i) {
    lines.push_back(std::format("[{}] {:#018x} {}", i, frames[i].address,
                                locations[i].empty()
                                    ? locate_in_module(instructions[i])
                                    : locations[i]));
  }
  return lines;
}
}  // namespace crash_report::details
