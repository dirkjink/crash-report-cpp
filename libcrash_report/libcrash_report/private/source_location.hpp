#pragma once

#include <cstdint>
#include <string>

// Internal to libcrash_report/posix/: from an address to the source code. One
// implementation per operating system. Never installed.
namespace crash_report::details {
// "<function> at <file>:<line>" for the instruction at the address,
// "<function>" without debug information, empty if nothing is known. The file
// is named without its directory.
std::string find_source_location(std::uintptr_t address);
}  // namespace crash_report::details
