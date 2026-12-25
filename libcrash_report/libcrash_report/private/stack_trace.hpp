#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Internal to libcrash_report/posix/: the call stack and its description.
// Never installed.
namespace crash_report::details {
struct StackFrame {
  std::uintptr_t address = 0;
  // The address is that of the instruction that was interrupted, not the one
  // a call returns to.
  bool interrupted = false;
};

// The stack of the calling thread. Called from a signal handler, it starts
// with the function the signal interrupted.
std::vector<StackFrame> capture_stack();

// One line for each frame: "[<number>] 0x<address> <function> at
// <file>:<line>". Without debug information (on macOS also without atos), the
// function or the offset in its module.
std::vector<std::string> describe_stack(const std::vector<StackFrame>& frames);
}  // namespace crash_report::details
